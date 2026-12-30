#include <arch/arch.h>
#include <board/board.h>

#include <kernel/timer.h>
#include <kernel/mm/mm.h>
#include <kernel/mm/pmm.h>
#include <kernel/mm/vmm.h>
#include <kernel/mm/kheap.h>

#include <driver/driver.h>
#include <driver/char_driver.h>
#include <kernel/process/process.h>
#include <kernel/process/sched_class/round_robin.h>

// 全系统运行频率，不建议超频到太高
constexpr int GLOBAL_HZ = 40;

// 链接脚本导出的 C++ 全局构造函数表
typedef void (*InitFunc)();
extern InitFunc __init_array_start[];
extern InitFunc __init_array_end[];

static void call_static_constructors()
{
    for (InitFunc *f = __init_array_start; f != __init_array_end; ++f)
        (*f)();
}

#define __USE_TEST__
void test();

#define U64 uint64_t

extern "C" void kernel_main()
{
    extern char __kernel_start[];
    extern char __kernel_end[];
    uint64_t mem_start = reinterpret_cast<uint64_t>((uint64_t)MEM_START);
    uint64_t mem_end = mem_start + TOTAL_MEMORY_SIZE;
    // uint64_t kernel_start = reinterpret_cast<uint64_t>(__kernel_start);
    uint64_t kernel_end = reinterpret_cast<uint64_t>(__kernel_end);
    extern char __text_start[];
    extern char __text_end[];
    U64 text_start = reinterpret_cast<U64>(__text_start);
    U64 text_end = reinterpret_cast<U64>(__text_end);
    extern char __rodata_start[];
    extern char __rodata_end[];
    U64 rodata_start = reinterpret_cast<U64>(__rodata_start);
    U64 rodata_end = reinterpret_cast<U64>(__rodata_end);
    extern char __data_start[];
    extern char __data_end[];
    U64 data_start = reinterpret_cast<U64>(__data_start);
    U64 data_end = reinterpret_cast<U64>(__data_end);

    // 先初始化内存管理器
    // pmm 中为物理内存，均为低半区，reserved_end 为 boot+kernel 的末尾，这块区域拒绝分配
    // mm::pmm::init(mem_start, mem_end, kernel_end - MEMORY_HIGH_ADDR);
    mm::pmm::init(kernel_end - MEMORY_HIGH_ADDR, mem_end);

    // 建立内核 VMM 表
    uint64_t kroot = mm::vmm::create_page_table();
    for (uint64_t addr = mem_start; addr < mem_end; addr += mm::PAGE_SIZE) {
        mm::vmm::map_page(kroot, addr + MEMORY_HIGH_ADDR, addr, VM_READ | VM_WRITE | VM_KERNEL);
    }
    auto map_sect = [&](uint64_t s, uint64_t e, uint32_t f) {
        for (uint64_t addr = s; addr < e; addr += mm::PAGE_SIZE) {
            mm::vmm::map_page(kroot, addr, addr - MEMORY_HIGH_ADDR, f);
        }
    };
    map_sect(text_start, text_end, VM_READ | VM_WRITE | VM_KERNEL | VM_EXEC);
    map_sect(rodata_start, rodata_end, VM_READ | VM_KERNEL);
    map_sect(data_start, data_end, VM_READ | VM_WRITE | VM_KERNEL);
    // 切到正式页表后，仍需保留当前板级串口的 MMIO 映射。
    // mm::vmm::map_page(kroot, BOARD_UART_BASE + MEMORY_HIGH_ADDR, BOARD_UART_BASE,
    //                   VM_READ | VM_WRITE | VM_KERNEL | VM_DEVICE);
    constexpr U64 page_mask = ~(mm::PAGE_SIZE - 1);

    auto map_board_mmio = [&](U64 base, U64 size) {
        // 同一份清单已在 boot_setup_mmu() 检查过：
        // size 非零，且 base + (size - 1) 不溢出。
        // 使用掩码去除页内偏移，算出初始页和终止页
        const U64 first = base & page_mask;
        const U64 last  = (base + (size - 1)) & page_mask;

        for (U64 pa = first;; pa += mm::PAGE_SIZE) {
            mm::vmm::map_page(kroot, pa + MEMORY_HIGH_ADDR, pa,
                            VM_READ | VM_WRITE | VM_KERNEL | VM_DEVICE);
            if (pa == last) break;
        }
    };

    #define ADD_BOARD_MMIO(base, size) map_board_mmio((base), (size));
        BOARD_DEVICES(ADD_BOARD_MMIO)
    #undef ADD_BOARD_MMIO

    U64 uroot = mm::vmm::create_page_table();
    arch::switch_page_tables(uroot, kroot);
    mm::vmm::set_global_kroot(kroot);

    // 激活内核堆 kheap
    mm::kheap::init();

    // 初始化各个模块注册在 init_array 的全局构造函数
    call_static_constructors();

    // 统一初始化所有通过 DRIVER_INIT 注册的驱动
    driver_init_all();

    CharDeviceDriver *output_driver = CharDeviceDriver::Default();
    output_driver->write("=============================================\n");
    output_driver->write("              Hello XuYuanOS!\n");
    output_driver->write("                     2026.12, coded by WZJian\n");
    output_driver->write("=============================================\n");

    test();

    extern char __user_image_start[];
    extern char __user_image_end[];
    uint64_t user_image_start = reinterpret_cast<uint64_t>(__user_image_start);
    uint64_t user_image_end = reinterpret_cast<uint64_t>(__user_image_end);
    // 1. 一代直接将CPU跳转到用户态
    // load_and_enter_user(user_image_start, user_image_end);
    /*********************************************************** */
    Process *proc = Process::create_process();
    proc->set_format_type(PROCESS_FORMAT_ELF);
    if (!proc->load(user_image_start, user_image_end)) {
        output_driver->write("Failed to load user process!\n");
    }
    // 2. 二代使用 Process 模型加载进程，并直接交出CPU控制权
    // proc->start();
    /*********************************************************** */
    // 3. 三代使用RR进程调度器
    Process *proc_1 = Process::create_process();
    proc_1->set_format_type(PROCESS_FORMAT_ELF);
    if (!proc_1->load(user_image_start, user_image_end)) {
        output_driver->write("Failed to load user process!\n");
    }
    RoundRobinScheduler rr;
    SetDefaultScheduler(&rr);
    ProcessScheduler *scheduler = GetDefaultScheduler();
    if ((!scheduler->publish(proc)) || (!scheduler->publish(proc_1))) {
        output_driver->write("Failed to publish process~!\n");
    } else {
        arch::mask_local_irq();
        if (kernel_timer::start(GLOBAL_HZ))
            arch::unmask_local_irq();
        scheduler->dispatch_first();
        output_driver->write("Failed to dispatch first process~!\n");
    }


    while (true) {
        arch::wait_for_interrupt();
    }
}

void test() {
#ifndef __USE_TEST__
    return;
#endif //__USE_TEST__
    // 测试 PMM
    uint64_t page1 = mm::pmm::alloc_page();
    uint64_t page2 = mm::pmm::alloc_page();

    CharDeviceDriver *output_driver = CharDeviceDriver::Default();
    output_driver->write("Allocated pages: ");
    output_driver->puthex(page1);
    output_driver->write(", ");
    output_driver->puthex(page2);
    output_driver->write("\n");

    // 测试 VMM
    uint64_t root = mm::vmm::create_page_table();   // 获得一页 4KB
    output_driver->write("page table root: ");
    output_driver->puthex(root);   // 应非 0，且 4KB 对齐（低 12 位为 0）
    output_driver->write("\n");

    uint64_t r = mm::vmm::virt_to_phys(root, 0x12345000);
    output_driver->write("virt_to_phys(0x12345000) = ");
    output_driver->puthex(r);   // 应为 0，尚未映射
    output_driver->write("\n");

    mm::vmm::map_page(root, 0x12345000, 0x400000000, VM_READ | VM_WRITE | VM_KERNEL);

    r = mm::vmm::virt_to_phys(root, 0x12345000);
    output_driver->write("virt_to_phys(0x12345000) = ");
    output_driver->puthex(r);   // 应为 0x400000000
    output_driver->write("\n");

    r = mm::vmm::virt_to_phys(root, 0x12345001);
    output_driver->write("virt_to_phys(0x12345001) = ");
    output_driver->puthex(r);   // 应为 0x400000001
    output_driver->write("\n");

    int a = 1;
    output_driver->write("In kernel, &a = ");
    output_driver->puthex(reinterpret_cast<uint64_t>(&a));
    output_driver->write("\n");

}

#undef U64
