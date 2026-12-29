#include <driver/interrupt/interrupt.h>

namespace {
    static InterruptController *g_irq_controller;
    constexpr U32 IRQ_LIMIT = 1020;
    Interrupt::Handler g_handlers[IRQ_LIMIT];
}

void Interrupt::SetIRQController(InterruptController *ic) {
    g_irq_controller = ic;
}

InterruptController *Interrupt::GetIRQController() {
    return g_irq_controller;
}

bool Interrupt::RegisterHandler(U32 irq, Handler handler)
{
    if (irq >= IRQ_LIMIT || !handler || g_handlers[irq])
        return false;

    g_handlers[irq] = handler;
    return true;
}

void Interrupt::Dispatch()
{
    auto *controller = GetIRQController();
    if (!controller) return;

    const U32 raw = controller->acknowledge();
    const U32 id = raw & 0x3ffu;
    if (id >= IRQ_LIMIT) return;

    if (auto handler = g_handlers[id])
        handler();
    else
        controller->disable_irq(id);

    controller->eoi(raw);
}
