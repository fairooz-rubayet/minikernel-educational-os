#include "minikernel.h"

/* PIT channel 0 at 100 Hz: divisor = 1193182 / 100 ≈ 11932. */
#define PIT_DIVISOR 11932u

static volatile unsigned int ticks = 0;

void timer_init(void) {
    outb(0x43, 0x36); /* channel 0, lobyte/hibyte, square wave */
    outb(0x40, (unsigned char)(PIT_DIVISOR & 0xFF));
    outb(0x40, (unsigned char)((PIT_DIVISOR >> 8) & 0xFF));
}

void timer_irq(void) { ticks++; }

unsigned int timer_ticks(void) { return ticks; }
