.section .boot.entry, "ax"
.global _start
.type _start, %function

_start:
    // QEMU 可从 EL1 启动；板载 U-Boot 也可能从 EL2 交接。
    msr daifset, #0xf
    mrs x0, CurrentEL
    cmp x0, #0x4
    b.eq .Lboot_el1
    cmp x0, #0x8
    b.ne .Lboot_halt

    mov x0, #(1 << 31)           // HCR_EL2.RW: EL1 使用 AArch64
    msr hcr_el2, x0
    movz x0, #0x0800
    movk x0, #0x30d0, lsl #16  // SCTLR_EL1 RES1；MMU/cache 先关闭
    msr sctlr_el1, x0
    adr x0, .Lboot_el1
    msr elr_el2, x0
    mov x0, #0x3c5              // DAIF 全屏蔽，返回到 EL1h
    msr spsr_el2, x0
    isb
    eret

.Lboot_el1:
    msr spsel, #1
    // boot stack 向低地址增长，所以从 top 开始
    ldr x0, =__boot_stack_top
    mov sp, x0

    // 建立页表并开启 MMU
    bl boot_setup_mmu

.Lboot_halt:
    wfe
    b .Lboot_halt

.size _start, . - _start


// 高半区继续执行
// MMU 已开启
.section .text
.global high_entry
.type high_entry, %function

high_entry:
    // 切换到正式内核栈
    ldr x0, =stack_top
    mov sp, x0

    // 清零 BSS
    ldr x0, =__bss_start
    ldr x1, =__bss_end

1:
    cmp x0, x1
    b.hs 2f

    str xzr, [x0], #8
    b 1b

2:
    // 设置异常向量表
    ldr x0, =exception_vector
    msr vbar_el1, x0
    isb

    // 进入 C/C++ 内核
    bl kernel_main

1:
    wfe
    b 1b
