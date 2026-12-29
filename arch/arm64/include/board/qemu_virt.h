#pragma once

#include <board/common.h>

// QEMU virt 机器 (cortex-a53) 板级定义
#define QEMU_VIRT

#define PL011_BASE 0x09000000
#define GICD_BASE 0x08000000
#define GICC_BASE 0x08010000
#define BOARD_VIRTUAL_TIMER_IRQ 27

#define BOARD_DEVICES(ADD_BOARD_DEVICE)     \
    ADD_BOARD_MMIO(PL011_BASE, 0x1000UL)    \
    ADD_BOARD_MMIO(GICD_BASE, 0x10000)      \
    ADD_BOARD_MMIO(GICC_BASE, 0x10000)
