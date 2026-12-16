#include "minikernel.h"

#define VGA_ADDR 0xB8000
#define VGA_W 80
#define VGA_H 25
#define DEFAULT_ATTR 0x07 /* light grey on black */

static volatile unsigned short* const vga = (volatile unsigned short*)VGA_ADDR;
static unsigned int cursor_x = 0;
static unsigned int cursor_y = 0;
static unsigned char attr = DEFAULT_ATTR;

static void vga_update_cursor(void) {
    unsigned int pos = cursor_y * VGA_W + cursor_x;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (unsigned char)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

void vga_set_color(unsigned char color) { attr = color; }

void vga_clear(void) {
    for (unsigned int i = 0; i < VGA_W * VGA_H; i++)
        vga[i] = (unsigned short)attr << 8 | ' ';
    cursor_x = 0;
    cursor_y = 0;
    vga_update_cursor();
}

static void vga_scroll(void) {
    for (unsigned int y = 1; y < VGA_H; y++)
        for (unsigned int x = 0; x < VGA_W; x++)
            vga[(y - 1) * VGA_W + x] = vga[y * VGA_W + x];
    for (unsigned int x = 0; x < VGA_W; x++)
        vga[(VGA_H - 1) * VGA_W + x] = (unsigned short)attr << 8 | ' ';
    cursor_y = VGA_H - 1;
}

void vga_putc(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            vga[cursor_y * VGA_W + cursor_x] = (unsigned short)attr << 8 | ' ';
        }
    } else if (c >= ' ' && c <= '~') {
        vga[cursor_y * VGA_W + cursor_x] = (unsigned short)attr << 8 | (unsigned char)c;
        cursor_x++;
        if (cursor_x >= VGA_W) {
            cursor_x = 0;
            cursor_y++;
        }
    }
    if (cursor_y >= VGA_H) vga_scroll();
    vga_update_cursor();
}

void vga_puts(const char* s) {
    while (*s) vga_putc(*s++);
}
