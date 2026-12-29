#include <driver/timer.h>
#include <driver/interrupt/interrupt.h>
#include <arch/arch.h>
#include <arch/timer.h>

namespace {
uint32_t g_interval;
Timer::TickHandler g_on_tick;

void on_timer_irq()
{
    // 开始下一次计时
    arch::timer::start(g_interval);
    g_on_tick();
}
}

bool Timer::StartPeriodic(uint32_t hz, TickHandler on_tick)
{
    auto *controller = Interrupt::GetIRQController();
    const int irq = arch::timer::irq_number();
    if (!controller || irq < 0 || !hz || !on_tick)
        return false;

    const uint64_t interval = arch::timer::frequency() / hz;
    if (!interval || interval > arch::timer::max_delay)
        return false;

    const auto id = static_cast<uint32_t>(irq);
    if (!Interrupt::RegisterHandler(id, on_timer_irq))
        return false;

    arch::timer::stop();
    g_interval = static_cast<uint32_t>(interval);
    g_on_tick = on_tick;
    controller->set_priority(id, 0x80);
    controller->enable_irq(id);
    arch::sync();
    arch::timer::start(g_interval);
    return true;
}
