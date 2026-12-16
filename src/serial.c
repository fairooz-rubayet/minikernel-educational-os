#include "minikernel.h"

/* COM1 (0x3F8) polled serial output.  Booting under QEMU with
 * -nographic -serial stdio surfaces these lines on the host console,
 * which is what CI's headless boot test greps for. */
#define COM1 0x3F8

void serial_init(void) {
    outb(COM1 + 1, 0x00); /* disable interrupts */
    outb(COM1 + 3, 0x80); /* set baud divisor latch */
    outb(COM1 + 0, 0x03); /* divisor lo: 38400 baud */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03); /* 8 data bits, no parity, 1 stop */
    outb(COM1 + 2, 0xC7); /* FIFO enable + clear */
    outb(COM1 + 4, 0x0B); /* RTS + DTR + OUT2 */
}

void serial_putc(char c) {
    while ((inb(COM1 + 5) & 0x20) == 0) { /* wait transmit-hold-empty */ }
    outb(COM1, (unsigned char)c);
}

void serial_puts(const char* s) {
    while (*s) {
        if (*s == '\n') serial_putc('\r');
        serial_putc(*s++);
    }
}
