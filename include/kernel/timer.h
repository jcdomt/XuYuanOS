#pragma once

#include <stdint.h>

namespace kernel_timer {
    bool start(uint32_t hz);
    uint64_t tick_count();
}
