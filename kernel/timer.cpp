#include <kernel/timer.h>
#include <driver/timer.h>

namespace {
    volatile uint64_t g_tick_count = 0;

    void on_tick()
    {
        g_tick_count = g_tick_count + 1;
    }
}

bool kernel_timer::start(uint32_t hz)
{
    return Timer::StartPeriodic(hz, on_tick);
}

uint64_t kernel_timer::tick_count()
{
    return g_tick_count;
}
