#pragma once
#include <stdint.h>
#include <arch/exception_context.h>

enum class SyscallNumber : uint64_t {
    READ = 0,
    WRITE = 1,

    YIELD = 16,     // 让出 CPU 供其他程序运行
};

struct SyscallResult {
    int64_t value;
    bool reschedule;
};


// 架构无关的系统调用分发；寄存器读写由 arch 层完成
SyscallResult syscall_dispatch(uint64_t nr, uint64_t arg0, uint64_t arg1, uint64_t arg2, ExceptionContext *ctx);

