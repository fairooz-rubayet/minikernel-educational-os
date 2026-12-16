; MiniKernel boot entry (NASM, Multiboot 1).
; The bootloader (GRUB/QEMU -kernel) enters protected mode at _start
; with a valid stack not guaranteed, so we set up our own first.
section .multiboot
align 4
dd 0x1BADB002          ; Multiboot magic
dd 0                   ; flags: no address fields follow
dd -0x1BADB002         ; checksum: magic + flags + checksum == 0 (mod 2^32)

section .text
global _start
extern kernel_main

_start:
    mov esp, stack_top ; set up a 16 KiB stack (in .bss)
    call kernel_main   ; C entry point; does not return on success paths
.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:
