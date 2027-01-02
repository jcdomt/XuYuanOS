#include <arch/arch.h>
#include <board/qemu_virt.h>

#include <utils/types.h>
#include <utils/string.h>
#include <utils/object.h>

#include <kernel/process/process.h>
#include <kernel/process/elf.h>
#include <kernel/mm/vmm.h>
#include <kernel/mm/pmm.h>
#include <kernel/mm/mm.h>

constexpr U64 USER_BASE = 0x40000000;   // 用户态程序加载基址
constexpr U64 USER_STACK_TOP = 0x80000000;   // 用户态程序栈顶地址

using namespace mm;

// 气死我了，锁还要自己实现
// @TODO: 以后再实现一个简单的锁
static struct PidGenerator {
    PID_T next_pid;
    PidGenerator() : next_pid(1) {}
    PID_T generate() { 
        // lock.lock();
        next_pid++;
        // lock.unlock();
        return next_pid;
     }
    // std::mutex lock; // 保护 next_pid 的互斥锁
} pid_generator;

Process *Process::create_process(PID_T parent_pid) {
    int pid = pid_generator.generate();
    if (pid == 0) {
        return nullptr;
    }
    Process *process = new Process(pid, parent_pid);
    process->set_state(PROCESS_STATE_NEW);
    return process;
}

bool Process::load(U64 user_image_start, U64 user_image_end) {
    // 加载用户态程序
    U64 uroot = this->read(user_image_start, user_image_end);
    if (!uroot) {
        return false;
    }
    this->set_uroot(uroot);

    U64 spa = 0;
    if (this->get_format_type() == PROCESS_FORMAT_ELF) {
        Elf64_Ehdr elf_header = elf::parse_header(this->pobj);
        if (elf_header.e_entry == 0) {
            goto LOAD_FAILED;
            return false;
        }
        if (!elf::load(elf_header, this->pobj)) {
            goto LOAD_FAILED;
            return false;
        }
        this->set_entry_point(elf_header.e_entry);
    } else if (this->get_format_type() == PROCESS_FORMAT_BIN) {
        // 二进制格式，入口点为 USER_BASE
        this->set_entry_point(USER_BASE);
    } else {
        goto LOAD_FAILED;
        return false; // 不支持的格式
    }

    spa = this->alloc_stack(uroot);
    if (!spa) {
        goto LOAD_FAILED;
        return false;
    }

    // 初始化 用户态进程上下文
    arch::init_user_context(this->context, this->get_entry_point(), this->stack_pointer);

    this->context.x[16] = this->pid;    // 临时测试，将PID注入当前进程

    this->loaded_ = true;
    return true;

LOAD_FAILED:
    this->clean();
    return false;
}

U64 Process::read(U64 user_image_start, U64 user_image_end) {
    // 读取用户态程序实体
    Object *program_obj = new Object(USER_BASE);
    program_obj->set_image(user_image_start, user_image_end);
    if (this->get_format_type() == PROCESS_FORMAT_BIN) {
        if (!program_obj->read_from_kernel_image(user_image_start, user_image_end) ||
            !program_obj->map_page(VM_READ | VM_WRITE | VM_USER | VM_EXEC)) {
            delete program_obj;
            return 0;
        }
    } else if (!program_obj->init_page_table()) {
        delete program_obj;
        return 0;
    }
    this->pobj = program_obj;
    return program_obj->get_page_root();
}

U64 Process::alloc_stack(U64 uroot) {
    // 分配用户态栈空间
    U64 spa = pmm::alloc_page();
    if (!spa) {
        return 0;
    }
    memset((void *)(spa + MEMORY_HIGH_ADDR), 0, 0x1000);
    vmm::map_page(uroot, USER_STACK_TOP - 0x1000, spa, VM_READ | VM_WRITE | VM_USER);
    this->stack_phys = spa;
    this->stack_base = USER_STACK_TOP - 0x1000;
    this->stack_size = 0x1000;
    this->stack_pointer = USER_STACK_TOP;
    return spa;
}

// void Process::start() {
//     this->set_state(PROCESS_STATE_RUNNING);
//     // 切换到用户态执行程序
//     arch::enter_user_mode(this->pobj->get_page_root(), this->get_entry_point(), USER_STACK_TOP);
// }

void Process::exit() {
    this->set_state(PROCESS_STATE_STOPPED);
    this->clean();
}

void Process::clean() {
    // 清理进程资源
    if (this->pobj) {
        this->pobj->cleanup();
        delete this->pobj;
        this->pobj = nullptr;
    }

    if (this->get_uroot()) {
        // vmm::free_page_table(this->get_uroot());
        this->set_uroot(0);
    }

    if (this->stack_base) {
        pmm::free_page(stack_phys);
        this->stack_phys = 0;
        this->stack_base = 0;
        this->stack_size = 0;
        this->stack_pointer = 0;
    }

    this->loaded_ = false;

    this->set_state(PROCESS_STATE_STOPPED);
}