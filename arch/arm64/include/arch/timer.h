#pragma once

#include <stdint.h>

namespace arch::timer {
    constexpr uint32_t max_delay = 0x7fffffffu;
    int irq_number();  // -1 if the board has no configured virtual timer IRQ.

    static inline uint64_t frequency()
    {
        uint64_t value;
        asm volatile("mrs %0, cntfrq_el0" : "=r"(value));
        return value;
    }

    static inline uint64_t counter()
    {
        uint64_t value;
        asm volatile("isb\n\tmrs %0, cntvct_el0" : "=r"(value) :: "memory");
        return value;
    }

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
