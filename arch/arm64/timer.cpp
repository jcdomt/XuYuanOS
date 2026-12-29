#include <arch/timer.h>
#include <board/board.h>

int arch::timer::irq_number()
{
#ifdef BOARD_VIRTUAL_TIMER_IRQ
    return BOARD_VIRTUAL_TIMER_IRQ;
#else
    return -1;
#endif
}
