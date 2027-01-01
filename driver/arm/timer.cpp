#include <driver/timer.h>
#include <kernel/timer.h>
#include <driver/interrupt.h>
#include <arch/arch.h>

// 以下是 arm 定时器专用汇编代码，请确认是 ARM 架构才能调用
namespace arm_timer_arch {
    constexpr uint32_t max_delay = 0x7fffffffu;

    static inline uint64_t frequency()
    {
        uint64_t value;
        asm volatile("mrs %0, cntfrq_el0" : "=r"(value));
        return value;
    }

    // static inline uint64_t counter()
    // {
    //     uint64_t value;
    //     asm volatile("isb\n\tmrs %0, cntvct_el0" : "=r"(value) :: "memory");
    //     return value;
    // }

    static inline void start(uint32_t ticks)
    {
        const uint64_t delay = ticks;
        const uint64_t enable = 1;
        asm volatile("msr cntv_tval_el0, %0\n\t"
                     "msr cntv_ctl_el0, %1\n\tisb"
                     :: "r"(delay), "r"(enable) : "memory");
    }

    static inline void stop()
    {
        asm volatile("msr cntv_ctl_el0, xzr\n\tisb" ::: "memory");
    }
}


class ArmTimerDriver : public TimerDriver {
public:
    ArmTimerDriver(int irq_id) { IRQ_ID = irq_id; }
    bool start(U32) override;
    void setHandler(TickHandler) override;
    void on_tick() { return this->tick(); }

    U32 getInterval() {return interval; }
private:
    int IRQ_ID = -1;
    U32 interval = 0;
    TickHandler tick = nullptr;
};
static ArmTimerDriver *g_arm_timer_driver;


void on_timer_irq()
{
    // 开始下一次计时
    arm_timer_arch::start(g_arm_timer_driver->getInterval());
    g_arm_timer_driver->on_tick();
}


bool ArmTimerDriver::start(uint32_t hz) {
    InterruptController *ic = Interrupt::GetIRQController();
    if ((!ic) || (this->IRQ_ID == -1) || (!hz) || (!this->tick)) return false;

    uint64_t interval = arm_timer_arch::frequency() / hz;
    if ((!interval) || (interval > arm_timer_arch::max_delay)) return false;

    const auto id = static_cast<uint32_t>(this->IRQ_ID);
    if (!Interrupt::RegisterHandler(id, on_timer_irq)) return false;

    arm_timer_arch::stop();
    this->interval = static_cast<uint32_t>(interval);
    ic->set_priority(id, 0x80);
    ic->enable_irq(id);
    arch::sync();
    arm_timer_arch::start(interval);
    return true;
}

void ArmTimerDriver::setHandler(TickHandler on_tick) {
    this->tick = on_tick;
}


// ARM timer 组件的驱动
int arm_timer_entry(wson::WsonObject device_node) {
    int irq_id = device_node.getU64("IRQ_ID");
    if (!irq_id) return -1;
    // 因为这里仍为是 ARM 专属组件才能进入的位置，所以我们可以直接写 ARM 汇编
    ArmTimerDriver *timer_driver = new ArmTimerDriver(irq_id);
    // 这里只管注册，具体启动由内核开启
    // if (!timer_driver->start(GLOBAL_HZ)) return false;
    g_arm_timer_driver = timer_driver;

    // 将自己注册成系统内核定时器
    Timer::SetDefault(timer_driver);
    return 0;
}

DRIVER_INIT("arm_timer", arm_timer_entry);