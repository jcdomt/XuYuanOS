#ifndef XUYUAN_BOARD_RK3566

#include <driver/uart/uart.h>
#include <board/qemu_virt.h>
#include <utils/wson.h>

// volatile unsigned int *uart = (volatile unsigned int *)(PL011_BASE + MEMORY_HIGH_ADDR);

static inline void uart_raw_putc(volatile U32 *uart, char c)
{
    *uart = c;
}

static inline char uart_raw_getc(volatile U32 *uart)
{
    // FR(0x18) bit4 = RXFE，为 1 表示接收 FIFO 为空，轮询等待输入
    while (uart[0x18 / 4] & (1u << 4)) {
    }

    return (char)(*uart);
}

// 对 UartDriver
int UartDriver::init()
{
    // 这里暂时不实现硬件初始化功能
    setName("uart");
    CharDeviceDriver::Class().Register(this);
    return 0;
}

size_t UartDriver::read(char* buffer, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        char c = uart_raw_getc(this->base);
        // 终端回车发的是 '\r'，统一转换为 '\n'
        if (c == '\r')
            c = '\n';
        buffer[i] = c;
    }
    return size;
}

size_t UartDriver::write(const char* buffer, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        // 终端需要 '\r\n' 才能换行
        if (buffer[i] == '\n')
            uart_raw_putc(this->base, '\r');
        uart_raw_putc(this->base, buffer[i]);
    }

    return size;
}

void UartDriver::setBase(volatile U32 *b) {
    this->base = b;
}

// 驱动实例：静态存储期，生命周期与内核相同
static UartDriver uart_driver;

static int uart_driver_entry(wson::WsonObject device_node)
{
    U64 pl011_base = device_node.getU64("BASE");
    if (!pl011_base) return -1;
    uart_driver.setBase(reinterpret_cast<volatile U32 *>(pl011_base + MEMORY_HIGH_ADDR));
    return uart_driver.init();
}

// 注册到 .driver_init 段，由 driver_init_all() 统一初始化
DRIVER_INIT("PL011", uart_driver_entry);

#endif
