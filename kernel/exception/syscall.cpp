#include <stdint.h>
#include <stddef.h>

#include <kernel/syscall.h>

#include <driver/char_driver.h>

#include <kernel/process/scheduler.h>


// 架构无关的系统调用分发
SyscallResult syscall_dispatch(uint64_t nr, uint64_t arg0, uint64_t arg1, uint64_t arg2, ExceptionContext *ctx)
{
    (void)arg2;

    ExceptionContext frame = *ctx;
    (void)frame;

    CharDeviceDriver *out = CharDriver::GetDefault();

    switch (static_cast<SyscallNumber>(nr)) {
        case SyscallNumber::READ:
        {
            // arg0 是缓冲区地址，arg1 是长度
            char *buffer = reinterpret_cast<char *>(arg0);
            size_t length = static_cast<size_t>(arg1);
            // 返回读取的字节数
            return {static_cast<int64_t>(out->read(buffer, length)), false};
        }

        case SyscallNumber::WRITE:
        {
            // arg0 是缓冲区地址，arg1 是长度
            const char *buffer = reinterpret_cast<const char *>(arg0);
            size_t length = static_cast<size_t>(arg1);
            // 返回写入的字节数
            return {static_cast<int64_t>(out->write(buffer, length)), false};
        }

        case SyscallNumber::YIELD:
        {
            // 没有参数，直接让调度器去调度下一个程序
            // GetDefaultScheduler()->schedule(frame);
            // 此时 frame 是新进程的上下文

            return {0,true};
        }

        default:
            out->write("Unknown syscall number!\n");
            return {-1,false};
    }
}
