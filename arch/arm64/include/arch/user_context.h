#pragma once

#include <stdint.h>
#include <arch/exception_context.h>

using UserContext = ExceptionContext;

namespace arch {
    // 初始化用户态上下文
    static void init_user_context(UserContext &ctx, uint64_t entry, uint64_t stack_pointer) {
        ctx = {};
        ctx.elr = entry;
        ctx.sp = stack_pointer;
        ctx.spsr = 0;
        return;
    }
}