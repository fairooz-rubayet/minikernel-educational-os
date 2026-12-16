#include "minikernel.h"

/* PS/2 keyboard (set 1 scancodes) -> ASCII ring buffer.
 * IRQ1 handler reads port 0x60, tracks Shift make/break codes,
 * maps the rest through a small table, and queues characters for
 * the shell to consume with keyboard_getchar(). */

#define RING_SIZE 256u

static char ring[RING_SIZE];
static volatile unsigned int ring_head = 0; /* next write */
static volatile unsigned int ring_tail = 0; /* next read  */
static int shift_down = FALSE;

static const char scancode_map[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 8, '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static const char scancode_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 8, '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static void ring_push(char c) {
    unsigned int next = (ring_head + 1) % RING_SIZE;
    if (next == ring_tail) return; /* full: drop, never block in IRQ */
    ring[ring_head] = c;
    ring_head = next;
}

void keyboard_init(void) {
    ring_head = 0;
    ring_tail = 0;
    shift_down = FALSE;
}

void keyboard_irq(void) {
    unsigned char scancode = inb(0x60);
    if (scancode == 0x2A || scancode == 0x36) { shift_down = TRUE; return; }
    if (scancode == 0xAA || scancode == 0xB6) { shift_down = FALSE; return; }
    if (scancode & 0x80) return; /* key release */
    char c = shift_down ? scancode_shift[scancode] : scancode_map[scancode];
    if (c != 0) ring_push(c);
}

int keyboard_getchar(void) {
    if (ring_head == ring_tail) return -1;
    char c = ring[ring_tail];
    ring_tail = (ring_tail + 1) % RING_SIZE;
    return (unsigned char)c;
}
