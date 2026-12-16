# MiniKernel build.  Uses i686-elf-gcc if present, else host gcc -m32.
CROSS ?= i686-elf-

ifneq ($(shell command -v $(CROSS)gcc 2>/dev/null),)
CC := $(CROSS)gcc
LD := $(CROSS)ld
else
CC := gcc
LD := ld
endif

CFLAGS := -m32 -ffreestanding -fno-builtin -fno-stack-protector -fno-pie \
          -Wall -Wextra -O2 -Isrc
LDFLAGS := -m elf_i386 -T linker.ld -nostdlib

BUILD := build
CSRC := src/string.c src/vga.c src/serial.c src/idt.c src/timer.c \
        src/keyboard.c src/memory.c src/shell.c src/kernel.c
COBJ := $(CSRC:src/%.c=$(BUILD)/%.o)
AOBJ := $(BUILD)/boot.o $(BUILD)/isr.o

.PHONY: all run boot-test iso clean

all: $(BUILD)/minikernel.elf

$(BUILD)/%.o: src/%.c src/minikernel.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/boot.o: boot/boot.asm | $(BUILD)
	nasm -f elf32 $< -o $@

$(BUILD)/isr.o: src/isr.asm | $(BUILD)
	nasm -f elf32 $< -o $@

$(BUILD)/minikernel.elf: $(BUILD)/boot.o $(COBJ) $(AOBJ)
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/boot.o $(COBJ) $(BUILD)/isr.o

$(BUILD):
	mkdir -p $(BUILD)

run: $(BUILD)/minikernel.elf
	qemu-system-i386 -kernel $(BUILD)/minikernel.elf -m 32M

boot-test: $(BUILD)/minikernel.elf
	timeout 10 qemu-system-i386 -kernel $(BUILD)/minikernel.elf -m 32M \
		-nographic -serial stdio -monitor none 2>&1 | tee boot.log || true
	grep -q "MiniKernel: boot OK" boot.log

iso: $(BUILD)/minikernel.elf
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(BUILD)/minikernel.elf $(BUILD)/iso/boot/minikernel.elf
	cp iso/boot/grub/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $(BUILD)/minikernel.iso $(BUILD)/iso

clean:
	rm -rf $(BUILD) boot.log
