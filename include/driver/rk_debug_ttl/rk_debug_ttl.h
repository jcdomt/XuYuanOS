#pragma once

#include <driver/char_driver.h>

class RK356xDebugTTL : public CharDeviceDriver {
public:
    int init() override;
    size_t read(char* buffer, size_t size) override;
    size_t write(const char* buffer, size_t size) override;
private:
    volatile unsigned int *uart2_base;
};