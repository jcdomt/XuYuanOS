#pragma once

#include <stdint.h>

namespace Timer {
    using TickHandler = void (*)();

    bool StartPeriodic(uint32_t hz, TickHandler on_tick);
}
