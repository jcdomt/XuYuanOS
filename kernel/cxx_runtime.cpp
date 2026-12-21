#include <arch/arch.h>
#include <driver/char_driver.h>

// 裸机内核不链接 libsupc++ / libc++abi。
extern "C" [[noreturn]] void __cxa_pure_virtual()
{
    if (auto *console = CharDeviceDriver::Default())
        console->write("Kernel panic: pure virtual call\n");
    for (;;)
        arch::wait_for_interrupt();
}
