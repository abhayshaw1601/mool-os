; boot/boot.asm — Multiboot2 header, 16 KB stack, jump to kernel_main

bits 32

section .multiboot_header
align 8
header_start:
    dd 0xe85250d6                               ; Multiboot2 magic number
    dd 0                                        ; Architecture 0 = i386 protected mode
    dd header_end - header_start                ; Header length in bytes
    dd 0x100000000 - (0xe85250d6 + 0 + (header_end - header_start)) ; Checksum

    ; End tag (required to terminate Multiboot2 header tags)
    dw 0                                        ; type = 0 (end)
    dw 0                                        ; flags = 0
    dd 8                                        ; size = 8 bytes
header_end:

section .bss
align 16
stack_bottom:
    resb 16384                                  ; Reserve 16 KB for the kernel stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    mov esp, stack_top                          ; Set up the stack pointer (grows downward)
    push ebx                                    ; 2nd arg: Multiboot2 info struct address
    push eax                                    ; 1st arg: Multiboot2 magic (0x36D76289)
    call kernel_main                            ; Call our C kernel entry point

    cli                                         ; Disable interrupts
.hang:
    hlt                                         ; Halt CPU until next interrupt
    jmp .hang                                   ; Loop forever if woken up
