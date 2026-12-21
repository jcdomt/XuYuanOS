#pragma once

#include <stdint.h>

namespace mm {
    constexpr uint64_t PAGE_SIZE = 4096; // 4KB
    constexpr uint64_t KERNEL_OFFSET_BASE = 0xFFFF000000000000; // 内核虚拟内存偏移
}