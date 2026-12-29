#include <arch/exception_context.h>
#include <kernel/exception.h>

#include <driver/char_driver.h>
#include <kernel/process/scheduler.h>

bool arch_syscall_handler(ExceptionContext *context);

extern "C" void exception_dispatch(ExceptionType type, ExceptionContext *context);

static void sync_handler(ExceptionContext *context);

static inline uint64_t read_far_el1() {
    uint64_t v; asm volatile("mrs %0, far_el1" : "=r"(v)); return v;
}

namespace {
    bool g_reschedule;
    bool g_reschedule_in_need;
}

extern "C" void exception_dispatch(ExceptionType type, ExceptionContext *context)
{
    g_reschedule = g_reschedule_in_need = false;
    switch (type) {
    case ExceptionType::SYNC:
        sync_handler(context);
        break;
    case ExceptionType::IRQ:
        exception_irq_handler(context);
        if ((context->spsr & 0x1fu) == 0) {  // 返回 AArch64 EL0t
            g_reschedule = true;
            g_reschedule_in_need = true;
        }
        // context->elr += 4;
        break;
    case ExceptionType::FIQ:
        exception_fiq_handler();
        context->elr += 4;
        break;
    case ExceptionType::SERROR:
        exception_serror_handler();
        context->elr += 4;
        break;
    default:
        ((CharDeviceDriver*)CharDeviceDriver::Class().GetDefault())->write("Unknown exception type!\n");
        context->elr += 4;
    }
    if (g_reschedule) {
        auto s = GetDefaultScheduler();
        s->schedule(*context, g_reschedule_in_need);
    }
}

static void sync_handler(ExceptionContext *context)
{
    exception_sync_handler(context);

    uint64_t ec = context->esr >> 26;
    switch (ec) {
        case 0x15: // SVC (AArch64): ELR 已指向 svc 的下一条指令，无需跳过
            g_reschedule = arch_syscall_handler(context);
            break;
        case 0x3C: // BRK (AArch64): ELR 指向 brk 指令本身，需跳过
            context->elr += 4;
            break;
        default: {
            uint64_t far = read_far_el1();
            CharDeviceDriver::Default()->write("Unknown sync exception! EC=");
            CharDeviceDriver::Default()->puthex(ec);
            CharDeviceDriver::Default()->write(" ESR=");
            CharDeviceDriver::Default()->puthex(context->esr);
            CharDeviceDriver::Default()->write(" ELR=");
            CharDeviceDriver::Default()->puthex(context->elr);
            CharDeviceDriver::Default()->write(" FAR=");
            CharDeviceDriver::Default()->puthex(far);
            CharDeviceDriver::Default()->write("\n");
            context->elr += 4;
        }
    }
}
