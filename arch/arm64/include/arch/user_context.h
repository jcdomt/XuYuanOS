#pragma once

#include <stdint.h>
#include <arch/exception_context.h>

using UserContext = ExceptionContext;

extern "C" void arch_enter_user_context(UserContext *ctx, uint64_t ttbr0);
// extern "C" void arch_save_user_context(UserContext *ctx, UserContext *frame);

namespace arch {
    // 初始化用户态上下文
    static void inline init_user_context(UserContext &ctx, uint64_t entry, uint64_t stack_pointer) {
        ctx = {};
        ctx.elr = entry;
        ctx.sp = stack_pointer;
        ctx.spsr = 0;
        return;
    }

    // ctx: UserContext 上下文，需要恢复的上下文
    // ttbr0: 用户态页面，EL0页表
    static void inline enter_user_context(UserContext &ctx, uint64_t ttbr0) {
        arch_enter_user_context(&ctx, ttbr0);
    }

    static void inline save_user_context(UserContext &ctx, UserContext &frame) {
        // arch_save_user_context(ctx, frame);
        ctx = frame;
    }

    static void inline restore_user_context(UserContext &frame, UserContext &ctx) {
        const auto esr = frame.esr;
        frame = ctx;
        frame.esr = esr;
    }

    static inline void switch_user_address_space(uint64_t uroot) {
        asm volatile(
            "dsb sy\n\t"
            "msr ttbr0_el1, %0\n\t"
            "isb\n\t"
            "tlbi vmalle1\n\t"
            "dsb sy\n\t"
            "isb"
            :
            : "r"(uroot)
            : "memory");
    }

}