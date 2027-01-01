#pragma once

#include <stdint.h>

#define GLOBAL_HZ 40

namespace kernel_timer {
    bool start(uint32_t hz);
    uint64_t tick_count();
}
