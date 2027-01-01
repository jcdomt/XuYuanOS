// #include <driver/interrupt/gic/v2.h>
#include <driver/driver.h>
#include <driver/interrupt/interrupt.h>
#include <board/board.h>
#include <arch/arch.h>
#include <utils/wson.h>

namespace {
constexpr U32 GICD_CTLR       = 0x000;
constexpr U32 GICD_TYPER      = 0x004;
constexpr U32 GICD_ISENABLER  = 0x100;
constexpr U32 GICD_ICENABLER  = 0x180;
constexpr U32 GICD_IPRIORITYR = 0x400;
constexpr U32 GICD_ICFGR      = 0xc00;

constexpr U32 GICC_CTLR = 0x000;
constexpr U32 GICC_PMR  = 0x004;
constexpr U32 GICC_IAR  = 0x00c;
constexpr U32 GICC_EOIR = 0x010;

constexpr U32 SPECIAL_INTID = 1020;
constexpr U32 INTID_MASK = 0x3ff;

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

U32 bank_count(U64 base)
{
    return (mmio32(base, GICD_TYPER) & 0x1fu) + 1;
}

bool valid_irq(U64 base, U32 irq)
{
    return base && irq < SPECIAL_INTID && irq < bank_count(base) * 32;
}
}

bool GICv2::init()
{
    if (!GICC || !GICD)
        return false;

    mmio32(GICC, GICC_CTLR) = 0;
    mmio32(GICD, GICD_CTLR) = 0;

    const U32 banks = bank_count(GICD);
    
    mmio32(GICD, GICD_ICENABLER) = 0xffff0000u;
    for (U32 bank = 1; bank < banks; ++bank) {
        const U32 mask = (bank == 31) ? 0x0fffffffu : 0xffffffffu;
        mmio32(GICD, GICD_ICENABLER + bank * 4) = mask;
    }

    mmio32(GICC, GICC_PMR) = 0xff;
    arch::sync();

    mmio32(GICD, GICD_CTLR) = 1;
    mmio32(GICC, GICC_CTLR) = 1;
    arch::sync();

    return true;
}

void GICv2::enable_irq(U32 irq)
{
    if (irq >= 16 && valid_irq(GICD, irq))
        mmio32(GICD, GICD_ISENABLER + (irq / 32) * 4) = 1u << (irq % 32);
}

void GICv2::disable_irq(U32 irq)
{
    if (irq >= 16 && valid_irq(GICD, irq))
        mmio32(GICD, GICD_ICENABLER + (irq / 32) * 4) = 1u << (irq % 32);
}

void GICv2::set_priority(U32 irq, U8 priority)
{
    if (!valid_irq(GICD, irq))
        return;

    
    auto reg = reinterpret_cast<volatile U8*>(GICD + GICD_IPRIORITYR + irq);
    *reg = priority;
}

void GICv2::set_trigger(U32 irq, IRQTrigger trigger)
{
    if (irq < 32 || !valid_irq(GICD, irq))
        return;
    if (trigger != IRQTrigger::EDGE_RISING && trigger != IRQTrigger::LEVEL_HIGH)
        return;

    const U32 edge_bit = 1u << ((irq % 16) * 2 + 1);
    auto& reg = mmio32(GICD, GICD_ICFGR + (irq / 16) * 4);
    const U32 value = reg;
    reg = (trigger == IRQTrigger::EDGE_RISING) ? value | edge_bit
                                               : value & ~edge_bit;
}

U32 GICv2::acknowledge()
{
    return GICC ? mmio32(GICC, GICC_IAR) : INTID_MASK;
}

void GICv2::eoi(U32 raw)
{
    if (GICC && (raw & INTID_MASK) < SPECIAL_INTID) {
        arch::sync();
        mmio32(GICC, GICC_EOIR) = raw;
    }
}

static GICv2 *g_gic;

int gicv2_entry(wson::WsonObject device_node) {
    U64 gicc_base = device_node.getU64("GICC_BASE");
    U64 gicd_base = device_node.getU64("GICD_BASE");
    if ( (gicd_base == 0) || (gicd_base == 0) ) return -1;
    auto *gic = new GICv2(gicc_base + MEMORY_HIGH_ADDR,
                            gicd_base + MEMORY_HIGH_ADDR);
    if (!gic->init()) {
        delete gic;
        return -1;
    }
    g_gic = gic;
    Interrupt::SetIRQController(g_gic);
    return 0;
}

DRIVER_INIT("GICv2", gicv2_entry);