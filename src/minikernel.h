#ifndef MINIKERNEL_H
#define MINIKERNEL_H

/* Freestanding kernel headers: no libc headers are used anywhere. */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define NULL ((void*)0)
#define TRUE 1
#define FALSE 0

/* inline port I/O (GCC asm) */
static inline void outb(u16 port, u8 value) {
    asm volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline void outw(u16 port, u16 value) {
    asm volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}
static inline u8 inb(u16 port) {
    u8 ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void io_wait(void) {
    outb(0x80, 0);
}

/* string.c */
void* memset(void* dst, int value, unsigned int n);
void* memcpy(void* dst, const void* src, unsigned int n);
unsigned int strlen(const char* s);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, unsigned int n);

/* vga.c — 80x25 text terminal */
void vga_clear(void);
void vga_putc(char c);
void vga_puts(const char* s);
void vga_set_color(u8 attr);

/* serial.c — COM1 debug output (used by the headless boot test) */
void serial_init(void);
void serial_putc(char c);
void serial_puts(const char* s);

/* idt.c — interrupt descriptor table + PIC remapping */
typedef struct {
    u32 edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax;
    u32 int_no, err_code;
} registers_t;
void idt_init(void);
void irq_handler(registers_t* regs);
void isr_handler(registers_t* regs);

/* timer.c — PIT at 100 Hz */
void timer_init(void);
unsigned int timer_ticks(void);

/* keyboard.c — PS/2 IRQ1 scancode -> ring buffer of ASCII chars */
void keyboard_init(void);
int keyboard_getchar(void); /* -1 when empty, else ASCII (or 8/10) */

/* memory.c — bump allocator demo */
void kmalloc_init(u32 arena_bytes);
void* kmalloc(unsigned int size);
void memory_stats(unsigned int* used, unsigned int* total);

/* shell.c */
void shell_run(void);

#endif
