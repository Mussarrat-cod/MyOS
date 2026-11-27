; boot.asm - Multiboot entry point (x86, 32-bit)
; QEMU's -kernel option (or GRUB) loads us and jumps to _start.

MBALIGN  equ 1 << 0              ; align modules on page boundaries
MEMINFO  equ 1 << 1              ; ask the bootloader for a memory map
FLAGS    equ MBALIGN | MEMINFO
MAGIC    equ 0x1BADB002          ; Multiboot v1 magic number
CHECKSUM equ -(MAGIC + FLAGS)    ; magic + flags + checksum must equal 0

section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

section .bss
align 16
stack_bottom:
    resb 16384                   ; 16 KiB kernel stack
stack_top:

section .text
global _start
extern kmain

_start:
    mov esp, stack_top           ; C needs a valid stack
    push ebx                     ; arg 2: pointer to Multiboot info struct
    push eax                     ; arg 1: Multiboot magic (0x2BADB002 if OK)
    call kmain
.hang:
    cli                          ; kmain should never return; halt if it does
    hlt
    jmp .hang

section .note.GNU-stack noalloc noexec nowrite progbits
