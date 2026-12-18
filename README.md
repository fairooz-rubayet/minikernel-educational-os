# MiniKernel

[![CI](https://github.com/fairooz-rubayet/minikernel-educational-os/actions/workflows/ci.yml/badge.svg)](https://github.com/fairooz-rubayet/minikernel-educational-os/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

**MiniKernel: a minimal educational x86 operating-system kernel.** A
Multiboot-1 boot entry in NASM assembly, freestanding C subsystems, a VGA
text-mode terminal, PS/2 keyboard input via IRQ1, a 100 Hz PIT timer on
IRQ0, an IDT with exception/IRQ stubs, a bump-allocator memory demo, and a
small command interpreter with a cooperative scheduler demonstration.

> **Verification status (honest):** the kernel is built and **boot-tested in
> CI** — every push builds it with a real toolchain on Ubuntu and boots it
> headless in QEMU, grepping the serial console for `MiniKernel: boot OK`
> (see the `kernel` job in `.github/workflows/ci.yml` and the run history).
> It was **not** boot-tested on the original Windows development machine
> (no WSL distribution/toolchain there); `make boot-test` reproduces the CI
> check locally on Linux/WSL2.

## Build and run

Prerequisites (Debian/Ubuntu): `gcc-multilib` (or an `i686-elf-gcc`
cross-compiler), `binutils`, `nasm`, `qemu-system-x86`. On Fedora/RHEL use
the equivalents (`gcc`, `glibc-devel.i686`, `nasm`, `qemu-system-x86`).

```bash
make                    # build/minikernel.elf  (gcc -m32 freestanding + ld)
make run                # QEMU with VGA window: qemu-system-i386 -kernel ...
make boot-test          # headless: serial banner must contain "MiniKernel: boot OK"
make iso                # optional GRUB ISO (needs grub-mkrescue + xorriso)
qemu-system-i386 -cdrom build/minikernel.iso   # boot the ISO under GRUB
```

The Makefile auto-selects `i686-elf-gcc` when present, otherwise host
`gcc -m32`. All C is freestanding (`-ffreestanding -nostdlib`, no libc
headers); assembly is NASM (`nasm -f elf32`).

### In the shell

```text
MiniKernel 0.1.0
multiboot x86 kernel - type 'help' for commands
interrupts enabled (timer IRQ0 @100 Hz, keyboard IRQ1)
mk> help
commands: help echo clear about uptime mem alloc sched reboot shutdown
mk> uptime
uptime: 12 s (1234 ticks @100 Hz)
mk> alloc 64
alloc: 0x0011a000 (64 bytes, zeroed)
mk> sched
cooperative scheduler demo (3 rounds):
taskA tick 1
taskB tick 1
taskC tick 1
...
```

On 'Ctrl' keys: typing is line-buffered with backspace support; the shell
sleeps in `hlt` until the timer/keyboard IRQ wakes it.

## How it works

```mermaid
flowchart TB
    BOOT[boot/boot.asm<br/>Multiboot header + stack] --> KM[kernel_main]
    KM --> SER[serial.c<br/>COM1 banner]
    KM --> VGA[vga.c<br/>80x25 terminal]
    KM --> IDT[idt.c + isr.asm<br/>IDT, PIC remap, stubs]
    IDT --> T[timer.c<br/>PIT IRQ0 @100 Hz]
    IDT --> KBD[keyboard.c<br/>PS/2 IRQ1 -> ring buffer]
    KM --> MEM[memory.c<br/>bump allocator]
    KM --> SHELL[shell.c<br/>commands + cooperative tasks]
    KBD --> SHELL
    T --> SHELL
```

Boot flow: GRUB/QEMU Multiboot loads the ELF at 1 MiB in protected mode →
`_start` installs a 16 KiB stack → `kernel_main` announces itself on COM1
and VGA, initialises the allocator, builds the IDT (32 exception gates,
16 IRQ gates, PIC remapped to vectors 32–47, only IRQ0/IRQ1 unmasked),
starts the PIT and keyboard, enables interrupts, and enters the shell.

## Project layout

```text
boot/boot.asm          Multiboot header + _start + stack
linker.ld              load address 0x100000, ENTRY(_start)
src/minikernel.h       freestanding types, port I/O, module APIs
src/kernel.c           kernel_main: banners, init order, sti, shell
src/vga.c              80x25 text terminal (scroll, cursor, backspace)
src/serial.c           COM1 polled output (boot-test evidence)
src/isr.asm            ISR/IRQ stubs + common handler + lidt
src/idt.c              IDT setup, PIC remap, C dispatch + EOI
src/timer.c            PIT channel 0 @100 Hz, tick counter
src/keyboard.c         PS/2 set-1 scancodes (Shift-aware) -> ring buffer
src/memory.c           bump allocator over a 64 KiB arena
src/shell.c            command interpreter + cooperative task demo
src/string.c           freestanding memset/memcpy/strlen/strcmp/strncmp
iso/boot/grub/grub.cfg GRUB menuentry for `make iso`
Makefile               build / run / boot-test / iso / clean
tests/test_static.py   host-side source sanity checks (no toolchain needed)
```

## Testing

```bash
make                    # compile everything (-Wall -Wextra clean target)
make boot-test          # QEMU headless boot + serial banner grep
pytest                  # host-side checks: files, multiboot magic, no libc
                        # headers, Makefile targets, ISR coverage, commands
```

CI (`.github/workflows/ci.yml`) runs both: the `kernel` job installs the
toolchain, builds, and boot-tests on every push; the `static-tests` job
runs the checks above. Local pre-CI verification during development was
limited to C syntax checks (`gcc -m32 -fsyntax-only`, clean) because the
development host had no NASM/QEMU/WSL toolchain — the authoritative
build+boot evidence is the CI run history linked from the badge.

## Limitations and future work

- **No paging/virtual memory yet.** The bump allocator "demonstration"
  allocates from a static 64 KiB arena and never frees; identity paging
  is the natural next step.
- **Scheduler is cooperative and demonstrative**, not preemptive: tasks
  run in fixed round-robin slices invoked by the `sched` command rather
  than by timer-driven context switches.
- No filesystem, processes from disk, users, networking, or ELF loader.
- Keyboard is PS/2 set-1 only (no PS/2 mouse, no USB HID); VGA is text
  mode only (no graphics mode/fbcon).
- Single CPU, 32-bit x86 only; `reboot` uses the keyboard-controller
  reset pulse and `shutdown` relies on QEMU's isa-debug-exit port.
- Exception handlers halt with a VGA/serial diagnostic instead of
  dumping registers (register frame is preserved in the handler).

## License

[MIT](LICENSE)
