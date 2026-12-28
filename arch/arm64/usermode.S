.global arch_jump_with_context
.type arch_jump_with_context, %function

arch_jump_with_context:
    // x0 = ExceptionContext *

    // SP_EL0: offset 248
    ldr x1, [x0, #248]
    msr sp_el0, x1

    // ELR_EL1: offset 256
    ldr x1, [x0, #256]
    msr elr_el1, x1

    // SPSR_EL1: offset 264
    ldr x1, [x0, #264]
    msr spsr_el1, x1

    // x0 保存着参数栈指针，所以要最后修改
    ldp x2,  x3,  [x0, #16 * 1]      // x0,  x1
    ldp x4,  x5,  [x0, #16 * 2]     // x2,  x3
    ldp x6,  x7,  [x0, #16 * 3]     // x4,  x5
    ldp x8,  x9,  [x0, #16 * 4]     // x6,  x7
    ldp x10, x11, [x0, #16 * 5]     // x8,  x9
    ldp x12, x13, [x0, #16 * 6]     // x10, x11
    ldp x14, x15, [x0, #16 * 7]     // x12, x13
    ldp x16, x17, [x0, #16 * 8]    // x14, x15
    ldp x18, x19, [x0, #16 * 9]    // x16, x17
    ldp x20, x21, [x0, #16 * 10]    // x18, x19
    ldp x22, x23, [x0, #16 * 11]    // x20, x21
    ldp x24, x25, [x0, #16 * 12]    // x22, x23
    ldp x26, x27, [x0, #16 * 13]    // x24, x25
    ldp x28, x29, [x0, #16 * 14]    // x26, x27
    ldr x30, [x0, #240]
    ldp x0, x1, [x0, #0]

    // EL1 -> EL0
    eret

.size arch_jump_with_context, . - arch_jump_with_context

.global arch_enter_user_mode
.type arch_enter_user_mode, %function
arch_enter_user_mode:
    // x0 = 用户页表根(TTBR0), x1 = 入口 VA, x2 = 用户栈顶 VA
    msr ttbr0_el1, x0
    tlbi vmalle1
    dsb sy
    isb
    msr elr_el1, x1
    msr spsr_el1, xzr
    msr sp_el0, x2
    eret

.size arch_enter_user_mode, . - arch_enter_user_mode

.global arch_enter_user_context
.type arch_enter_user_context, %function
arch_enter_user_context:
    // x0 = UserContext 指针
    // x1 = TTBR0 uroot
    dsb sy
    msr ttbr0_el1, x1
    isb

    tlbi vmalle1    // 失效当前核心的地址翻译
    dsb sy
    isb

    b arch_jump_with_context

.size arch_enter_user_context, . - arch_enter_user_context

.global arch_save_user_context
.type arch_save_user_context, %function
arch_save_user_context:
    // x0 = UserContext 指针
    // x1 = Frame 快照指针
    // 需要将 Frame 保存到 UserContext
    

.size arch_save_user_context, . - arch_save_user_context