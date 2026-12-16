#include "minikernel.h"

typedef struct {
    unsigned short base_low;
    unsigned short selector;
    unsigned char zero;
    unsigned char flags;
    unsigned short base_high;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    unsigned short limit;
    unsigned int base;
} __attribute__((packed)) idt_ptr_t;

static idt_entry_t idt[256];
static idt_ptr_t idt_ptr;

/* Stubs defined in isr.asm */
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);
extern void isr3(void);  extern void isr4(void);  extern void isr5(void);
extern void isr6(void);  extern void isr7(void);  extern void isr8(void);
extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void);
extern void isr15(void); extern void isr16(void); extern void isr17(void);
extern void isr18(void); extern void isr19(void); extern void isr20(void);
extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void);
extern void isr27(void); extern void isr28(void); extern void isr29(void);
extern void isr30(void); extern void isr31(void);
extern void irq0(void);  extern void irq1(void);  extern void irq2(void);
extern void irq3(void);  extern void irq4(void);  extern void irq5(void);
extern void irq6(void);  extern void irq7(void);  extern void irq8(void);
extern void irq9(void);  extern void irq10(void); extern void irq11(void);
extern void irq12(void); extern void irq13(void); extern void irq14(void);
extern void irq15(void);
extern void idt_flush(unsigned int addr);

static void idt_set_gate(unsigned int num, unsigned int base, unsigned short selector, unsigned char flags) {
    idt[num].base_low = (unsigned short)(base & 0xFFFF);
    idt[num].base_high = (unsigned short)((base >> 16) & 0xFFFF);
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].flags = flags;
}

static void pic_remap(void) {
    unsigned char mask1 = inb(0x21);
    unsigned char mask2 = inb(0xA1);
    outb(0x20, 0x11); io_wait();
    outb(0xA0, 0x11); io_wait();
    outb(0x21, 0x20); io_wait(); /* master -> int 32 */
    outb(0xA1, 0x28); io_wait(); /* slave  -> int 40 */
    outb(0x21, 0x04); io_wait();
    outb(0xA1, 0x02); io_wait();
    outb(0x21, 0x01); io_wait();
    outb(0xA1, 0x01); io_wait();
    outb(0x21, mask1);
    outb(0xA1, mask2);
}

void idt_init(void) {
    idt_ptr.limit = (unsigned short)(sizeof(idt_entry_t) * 256 - 1);
    idt_ptr.base = (unsigned int)&idt;

    /* CPU exceptions (0x8E = ring0 present, 32-bit interrupt gate) */
    void (*isrs[32])(void) = {
        isr0, isr1, isr2, isr3, isr4, isr5, isr6, isr7,
        isr8, isr9, isr10, isr11, isr12, isr13, isr14, isr15,
        isr16, isr17, isr18, isr19, isr20, isr21, isr22, isr23,
        isr24, isr25, isr26, isr27, isr28, isr29, isr30, isr31
    };
    for (int i = 0; i < 32; i++)
        idt_set_gate((unsigned int)i, (unsigned int)isrs[i], 0x08, 0x8E);

    /* Hardware IRQs */
    void (*irqs[16])(void) = {
        irq0, irq1, irq2, irq3, irq4, irq5, irq6, irq7,
        irq8, irq9, irq10, irq11, irq12, irq13, irq14, irq15
    };
    for (int i = 0; i < 16; i++)
        idt_set_gate(32 + (unsigned int)i, (unsigned int)irqs[i], 0x08, 0x8E);

    pic_remap();
    /* Unmask only IRQ0 (timer) and IRQ1 (keyboard) on the master PIC. */
    outb(0x21, 0xFC);
    outb(0xA1, 0xFF);

    idt_flush((unsigned int)&idt_ptr);
}

static void write_uint(unsigned int v) {
    char buf[16];
    int i = 0;
    if (v == 0) { vga_putc('0'); return; }
    while (v > 0) { buf[i++] = (char)('0' + (v % 10)); v /= 10; }
    while (i > 0) vga_putc(buf[--i]);
}

void isr_handler(registers_t* regs) {
    vga_puts("\nEXCEPTION ");
    write_uint(regs->int_no);
    vga_puts(" (err=");
    write_uint(regs->err_code);
    vga_puts(") halted\n");
    serial_puts("MiniKernel: exception ");
    /* registers are in VGA buffer only; halt deterministically */
    for (;;) { asm volatile ("cli; hlt"); }
}

extern void timer_irq(void);
extern void keyboard_irq(void);

void irq_handler(registers_t* regs) {
    if (regs->int_no == 32) {
        timer_irq();
    } else if (regs->int_no == 33) {
        keyboard_irq();
    }
    if (regs->int_no >= 40) outb(0xA0, 0x20); /* slave EOI */
    outb(0x20, 0x20);                          /* master EOI */
}
