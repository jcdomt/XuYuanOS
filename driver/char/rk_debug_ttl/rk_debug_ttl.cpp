#ifdef XUYUAN_BOARD_RK3566

#include <driver/rk_debug_ttl/rk_debug_ttl.h>
#include <board/rk356x.h>

static inline void rk_debug_ttl_putc(volatile unsigned int *reg, char c)
{
    while (!(reg[UART_LSR / 4] & UART_LSR_THRE)) {
    }
    reg[UART_THR / 4] = static_cast<unsigned char>(c);
}

static inline char rk_debug_ttl_getc(volatile unsigned int *reg)
{
    while (!(reg[UART_LSR / 4] & UART_LSR_DR)) {
    }
    return static_cast<char>(reg[UART_RBR / 4]);
}

int RK356xDebugTTL::init()
{
    this->uart2_base = (volatile unsigned int *)(UART2_BASE  + MEMORY_HIGH_ADDR);
    setName("rk356x_debug_ttl");
    int id = CharDeviceDriver::Class().Register(this);
    CharDeviceDriver::Class().SetDefault(id);
    return 0;
}

size_t RK356xDebugTTL::read(char* buffer, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        char c = rk_debug_ttl_getc(this->uart2_base);
        if (c == '\r') c = '\n';
        buffer[i] = c;
    }
    return size;
}

size_t RK356xDebugTTL::write(const char* buffer, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        // 终端需要 '\r\n' 才能换行
        if (buffer[i] == '\n')
            rk_debug_ttl_putc(this->uart2_base,'\r');
        rk_debug_ttl_putc(this->uart2_base,buffer[i]);
    }

    return size;
}


static RK356xDebugTTL debug_ttl_driver;

static int RK356x_debug_ttl_uart_entry()
{
    return debug_ttl_driver.init();
}

DRIVER_INIT(RK356x_debug_ttl_uart_entry);

#endif
