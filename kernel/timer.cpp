#include <kernel/timer.h>
#include <driver/timer.h>
#include <kernel/process/scheduler.h>

namespace {
    volatile uint64_t g_tick_count = 0;


    void on_tick()
    {
        g_tick_count = g_tick_count + 1;
        if (auto *scheduler = GetDefaultScheduler()) scheduler->on_tick();
    }
}

bool kernel_timer::start(uint32_t hz)
{
    auto timer = Timer::GetDefault();
    if (!timer) return false;
    timer->setHandler(on_tick);
    return timer->start(hz);
}

uint64_t kernel_timer::tick_count()
{
    return g_tick_count;
}

static TimerDriver *g_kernel_timer = nullptr;
void Timer::SetDefault(TimerDriver *timer) { g_kernel_timer = timer; }
TimerDriver *Timer::GetDefault() { return g_kernel_timer; }