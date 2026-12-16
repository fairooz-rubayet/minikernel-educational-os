"""Host-side sanity checks for the kernel sources.

These run anywhere (no toolchain needed); the real compile+boot
verification happens in CI (see .github/workflows/ci.yml, kernel job).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8")


class TestStructure:
    def test_required_files_exist(self):
        for rel in ["boot/boot.asm", "linker.ld", "Makefile", "README.md",
                    "iso/boot/grub/grub.cfg", "src/kernel.c", "src/shell.c",
                    "src/idt.c", "src/isr.asm", "src/keyboard.c",
                    "src/timer.c", "src/vga.c", "src/serial.c", "src/memory.c"]:
            assert (ROOT / rel).exists(), rel

    def test_multiboot_magic(self):
        boot = read("boot/boot.asm")
        assert "0x1BADB002" in boot
        assert "stack_top" in boot

    def test_linker_entry_load_address(self):
        ld = read("linker.ld")
        assert "ENTRY(_start)" in ld
        assert "0x100000" in ld

    def test_boot_banner_string(self):
        kernel = read("src/kernel.c")
        assert "MiniKernel: boot OK" in kernel  # grepped by CI boot test

    def test_no_libc_headers(self):
        banned = ["<stdio.h>", "<stdlib.h>", "<string.h>", "<stdint.h>"]
        for path in SRC.glob("*.c"):
            text = path.read_text(encoding="utf-8")
            for header in banned:
                assert header not in text, (path.name, header)

    def test_makefile_targets(self):
        mk = read("Makefile")
        for target in ["all:", "run:", "boot-test:", "iso:", "clean:"]:
            assert target in mk
        assert "elf_i386" in mk

    def test_isr_stubs_cover_exceptions_and_irqs(self):
        import re
        asm = read("src/isr.asm")
        assert re.search(r"ISR_NOERRCODE\s+0", asm)
        assert re.search(r"ISR_ERRCODE\s+8", asm)
        for token in ["IRQ 0, 32", "IRQ 1, 33", "iret"]:
            assert token in asm

    def test_keyboard_and_timer(self):
        assert "0x60" in read("src/keyboard.c")
        assert "11932" in read("src/timer.c")  # PIT divisor for ~100 Hz

    def test_shell_commands(self):
        shell = read("src/shell.c")
        for cmd in ["help", "echo", "clear", "uptime", "mem", "alloc", "sched"]:
            assert cmd in shell
