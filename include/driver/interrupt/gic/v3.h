#pragma once

#include <driver/driver.h>
#include <driver/interrupt/interrupt.h>

class GICv3 : public InterruptController {
public:
    bool init() override;

    void enable_irq(U32 irq) override;
    void disable_irq(U32 irq) override;

    void set_priority(U32 irq, U8 priority) override;
    void set_trigger(U32 irq, IRQTrigger trigger) override;

    U32 acknowledge() override;
    void eoi(U32 irq) override;
};