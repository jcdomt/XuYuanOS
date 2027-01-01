#pragma once
#include <board/common.h>

#define BOARD RK356x

#define UART2_BASE 0xFE660000UL

#define UART_RBR  0x00
#define UART_THR  0x00
#define UART_DLL  0x00

#define UART_IER  0x04
#define UART_DLM  0x04

#define UART_IIR  0x08
#define UART_FCR  0x08
#define UART_LCR  0x0C
#define UART_MCR  0x10
#define UART_LSR  0x14
#define UART_MSR  0x18
#define UART_SCR  0x1C

#define UART_LSR_DR   (1 << 0)
#define UART_LSR_THRE (1 << 5)
#define UART_LSR_TEMT (1 << 6)

#define BOARD_DEVICES(ADD_BOARD_DEVICE) \
    ADD_BOARD_MMIO(UART2_BASE, 0x1000UL)

#define DEVICE_WSON R"({
    "rk-ttl": {
        "BASE": 0xFE660000UL,
        "SIZE": 0x1000,
    },
})"
