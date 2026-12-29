#pragma once

#include <utils/types.h>
#include <driver/driver.h>

enum class IRQTrigger {
    EDGE_RISING,
    EDGE_FALLING,
    EDGE_BOTH,
    LEVEL_HIGH,
    LEVEL_LOW
};

class InterruptController {
    public:
        virtual ~InterruptController() = default;

        // 初始化中断控制器
        virtual bool init() = 0;
        // 使能中断
        virtual void enable_irq(U32 irq) = 0;
        // 失能中断
        virtual void disable_irq(U32 irq) = 0;
        // 设置中断优先级
        virtual void set_priority(U32 irq, U8 priority) = 0;
        // 设置触发类型
        virtual void set_trigger(U32 irq, IRQTrigger trigger) = 0;
        // 获取当前待处理的中断
        virtual U32 acknowledge() = 0;
        // 中断处理完成
        virtual void eoi(U32 irq) = 0;
};

namespace Interrupt {
    using Handler = void (*)();

    void SetIRQController(InterruptController *ic);
    InterruptController *GetIRQController();
    
    bool RegisterHandler(U32 irq, Handler handler);
    void Dispatch();
}
