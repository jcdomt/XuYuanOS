#pragma once

#include <arch/exception_context.h>

extern "C" void arch_jump_with_context(ExceptionContext *ctx);
extern "C" void arch_switch_page_tables(uint64_t ttbr0, uint64_t ttbr1);
extern "C" void arch_enter_user_mode(uint64_t ttbr0, uint64_t entry, uint64_t sp);

namespace arch {

    static inline void mask_local_irq()
    {
        asm volatile("msr daifset, #2\n\tisb" ::: "memory");
    }

    static inline void unmask_local_irq()
    {
        asm volatile("msr daifclr, #2\n\tisb" ::: "memory");
    }

    // 触发一个断点异常，通常用于调试
    static inline void breakpoint(void)
    {
        asm volatile("brk #0");
    }

    // 同步设置
    static inline void sync(void)
    {
        asm volatile("dsb sy" ::: "memory");
    }

    // 等待中断，进入低功耗状态，直到有中断发生
    static inline void wait_for_interrupt(void)
    {
        asm volatile("wfe");
    }

    // 跳转到用户态执行，entry_point 是用户程序入口地址，user_stack 是用户栈顶地址
    static inline void jump_to_user_mode(uint64_t entry_point, uint64_t user_stack)
    {
        ExceptionContext ctx{};
        ctx.elr = entry_point;
        ctx.sp = user_stack;
        ctx.spsr = 0x0; // M[3:0]=0b0000 -> EL0t，DAIF 全部不屏蔽
        arch_jump_with_context(&ctx);
    }

    // 切换页表，ttbr0 和 ttbr1 分别是低地址和高地址的页表基址寄存器
    static inline int switch_page_tables(uint64_t ttbr0, uint64_t ttbr1)
    {
        arch_switch_page_tables(ttbr0, ttbr1);
        return 0;
    }

    // 切换到用户态，使用指定的页表和入口点
    static inline void enter_user_mode(uint64_t ttbr0, uint64_t entry, uint64_t sp)
    {
        arch_enter_user_mode(ttbr0, entry, sp);
    }
}
