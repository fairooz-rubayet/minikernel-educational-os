#include "minikernel.h"

void kernel_main(void) {
    serial_init();
    serial_puts("MiniKernel: boot OK\n");

    vga_clear();
    vga_set_color(0x0F);
    vga_puts("MiniKernel 0.1.0\n");
    vga_set_color(0x07);
    vga_puts("multiboot x86 kernel - type 'help' for commands\n");

    kmalloc_init(64u * 1024u);
    idt_init();
    timer_init();
    keyboard_init();

    asm volatile ("sti");

    vga_puts("interrupts enabled (timer IRQ0 @100 Hz, keyboard IRQ1)\n");
    shell_run();

    for (;;) {
        asm volatile ("cli; hlt");
    }
}
