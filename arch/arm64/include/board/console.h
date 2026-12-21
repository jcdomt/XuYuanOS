#pragma once

#ifdef XUYUAN_BOARD_RK3566
#include <board/rk356x.h>
#define BOARD_UART_BASE UART2_BASE
#else
#include <board/qemu_virt.h>
#define BOARD_UART_BASE PL011_BASE
#endif
