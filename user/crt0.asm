; user/crt0.asm — Minimal C runtime entry point for user-space ELF binaries

bits 32
global _start
extern main
extern exit

_start:
    call main
    push eax            ; pass main() return value to exit()
    call exit
    jmp $
