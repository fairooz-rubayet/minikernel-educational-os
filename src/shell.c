#include "minikernel.h"

/* Tiny command interpreter over the VGA terminal.
 * Commands: help, echo, clear, about, uptime, mem, alloc, sched,
 * reboot, shutdown.  The sched command runs a cooperative
 * round-robin demonstration (not preemptive scheduling). */

static char line[128];
static unsigned int line_len = 0;

static void print_uint(unsigned int v) {
    char buf[16];
    int i = 0;
    if (v == 0) { vga_putc('0'); return; }
    while (v > 0) { buf[i++] = (char)('0' + (v % 10)); v /= 10; }
    while (i > 0) vga_putc(buf[--i]);
}

static void print_hex32(unsigned int v) {
    const char* digits = "0123456789abcdef";
    vga_puts("0x");
    for (int shift = 28; shift >= 0; shift -= 4)
        vga_putc(digits[(v >> shift) & 0xF]);
}

static unsigned int parse_uint(const char* s) {
    unsigned int v = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (unsigned int)(*s - '0'); s++; }
    return v;
}

static void print_prompt(void) {
    vga_set_color(0x0A); /* bright green */
    vga_puts("mk> ");
    vga_set_color(0x07);
}

/* Cooperative round-robin demo tasks. */
static const char* task_names[3] = {"taskA", "taskB", "taskC"};
static unsigned int task_counters[3] = {0, 0, 0};

static void scheduler_run_rounds(unsigned int rounds) {
    for (unsigned int r = 0; r < rounds; r++) {
        for (int t = 0; t < 3; t++) {
            task_counters[t]++;
            vga_puts(task_names[t]);
            vga_puts(" tick ");
            print_uint(task_counters[t]);
            vga_putc('\n');
        }
    }
}

static void shell_exec(const char* cmd) {
    while (*cmd == ' ') cmd++; /* skip leading spaces */
    if (cmd[0] == '\0') return;

    if (strcmp(cmd, "help") == 0) {
        vga_puts("commands: help echo clear about uptime mem alloc sched reboot shutdown\n");
    } else if (strncmp(cmd, "echo ", 5) == 0) {
        vga_puts(cmd + 5);
        vga_putc('\n');
    } else if (strcmp(cmd, "clear") == 0) {
        vga_clear();
    } else if (strcmp(cmd, "about") == 0) {
        vga_puts("MiniKernel 0.1.0: multiboot x86 kernel\n"
                 "VGA terminal, PS/2 keyboard IRQ, PIT timer @100 Hz,\n"
                 "bump allocator, cooperative scheduler demo.\n");
    } else if (strcmp(cmd, "uptime") == 0) {
        unsigned int ticks = timer_ticks();
        vga_puts("uptime: ");
        print_uint(ticks / 100);
        vga_puts(" s (");
        print_uint(ticks);
        vga_puts(" ticks @100 Hz)\n");
    } else if (strcmp(cmd, "mem") == 0) {
        unsigned int used, total;
        memory_stats(&used, &total);
        vga_puts("allocator: ");
        print_uint(used);
        vga_puts(" / ");
        print_uint(total);
        vga_puts(" bytes used\n");
    } else if (strncmp(cmd, "alloc ", 6) == 0) {
        unsigned int size = parse_uint(cmd + 6);
        void* p = kmalloc(size);
        if (p == NULL) {
            vga_puts("alloc: out of arena memory\n");
        } else {
            vga_puts("alloc: ");
            print_hex32((unsigned int)p);
            vga_puts(" (");
            print_uint(size);
            vga_puts(" bytes, zeroed)\n");
        }
    } else if (strcmp(cmd, "sched") == 0) {
        vga_puts("cooperative scheduler demo (3 rounds):\n");
        scheduler_run_rounds(3);
    } else if (strcmp(cmd, "reboot") == 0) {
        vga_puts("rebooting...\n");
        outb(0x64, 0xFE); /* keyboard-controller reset pulse */
        for (;;) { asm volatile ("cli; hlt"); }
    } else if (strcmp(cmd, "shutdown") == 0) {
        vga_puts("shutting down (QEMU debug-exit if present)\n");
        outw(0x501, 0x10); /* isa-debug-exit port */
        for (;;) { asm volatile ("cli; hlt"); }
    } else {
        vga_puts("unknown command: ");
        vga_puts(cmd);
        vga_puts(" (try 'help')\n");
    }
}

void shell_run(void) {
    print_prompt();
    for (;;) {
        int c = keyboard_getchar();
        if (c < 0) {
            asm volatile ("hlt"); /* sleep until next IRQ */
            continue;
        }
        if (c == '\n') {
            vga_putc('\n');
            line[line_len] = '\0';
            shell_exec(line);
            line_len = 0;
            print_prompt();
        } else if (c == 8) {
            if (line_len > 0) {
                line_len--;
                vga_putc('\b');
            }
        } else if (c >= 32 && c < 127 && line_len < sizeof(line) - 1) {
            line[line_len++] = (char)c;
            vga_putc((char)c);
        }
    }
}
