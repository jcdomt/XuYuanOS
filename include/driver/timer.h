#pragma once

#include <utils/types.h>

using TickHandler = void (*)();

class TimerDriver {
    public:
    virtual bool start(U32) = 0;
    virtual void setHandler(TickHandler) = 0;
};

namespace Timer {
    void SetDefault(TimerDriver *);
    TimerDriver *GetDefault();
}