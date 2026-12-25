#pragma once

#include <stdint.h>
#include <arch/exception_context.h>

using UserContext = ExceptionContext;

extern "C" void arch_enter_user_context(UserContext *ctx, uint64_t ttbr0);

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
    static void inline enter_user_context(UserContext ctx, uint64_t ttbr0) {
        arch_enter_user_context(&ctx, ttbr0);
    }
}