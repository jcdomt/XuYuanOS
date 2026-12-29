#pragma once

#include <driver/driver.h>
#include <driver/interrupt/interrupt.h>

class GICv2 : public InterruptController {
public:
    GICv2(U64 gicc = 0, U64 gicd = 0) {GICC = gicc; GICD = gicd;}

    bool init() override;

    void enable_irq(U32 irq) override;
    void disable_irq(U32 irq) override;

    void set_priority(U32 irq, U8 priority) override;
    void set_trigger(U32 irq, IRQTrigger trigger) override;

    U32 acknowledge() override;
    void eoi(U32 irq) override;
private:
    U64 GICC = 0;
    U64 GICD = 0;
};