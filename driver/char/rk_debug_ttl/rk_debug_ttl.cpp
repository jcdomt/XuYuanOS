#include <driver/char_driver.h>
#include <board/rk356x.h>
#include <utils/types.h>
#include <utils/wson.h>

class RK356xDebugTTL : public CharDeviceDriver {
public:
    RK356xDebugTTL(volatile U32 *base) { this->uart2_base = base; }
    int init() override;
    size_t read(char* buffer, size_t size) override;
    size_t write(const char* buffer, size_t size) override;
private:
    volatile U32 *uart2_base;
};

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

static int RK356x_debug_ttl_uart_entry(wson::WsonObject device_node)
{
    U64 base = device_node.getU64("BASE");
    if (!base) return -1;
    auto debug_ttl_driver = new RK356xDebugTTL(reinterpret_cast<volatile U32 *>(base));
    if( debug_ttl_driver->init() != 0 ) return -1;
    CharDriver::SetDefault(debug_ttl_driver);
    return 0;
}

DRIVER_INIT("rk-ttl", RK356x_debug_ttl_uart_entry);
