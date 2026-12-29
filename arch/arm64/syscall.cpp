#include <arch/exception_context.h>
#include <kernel/syscall.h>
#include <kernel/process/scheduler.h>

// AArch64 系统调用 ABI: x8 = 调用号, x0-x2 = 参数, x0 = 返回值
bool arch_syscall_handler(ExceptionContext *context)
{
    SyscallResult ret = syscall_dispatch(context->x[8],
                                   context->x[0],
                                   context->x[1],
                                   context->x[2],
                                   context);

    context->x[0] = static_cast<uint64_t>(ret.value);

    // if (ret.reschedule) {
    //     // 内核要求重新调度
    //     if (auto *scheduler = GetDefaultScheduler()) scheduler->schedule(*context);
    // }
    
    return ret.reschedule;
}
