; kernel/usermode.asm — Drop privilege from Ring 0 to Ring 3 via iret

bits 32
global enter_usermode

; void enter_usermode(uint32_t entry_point, uint32_t user_stack)
enter_usermode:
    mov ebx, [esp + 4]      ; entry_point (user EIP)
    mov ecx, [esp + 8]      ; user_stack  (user ESP)

    ; Load User Data Segment selector (GDT entry 4, RPL 3 = 0x23)
    mov ax, 0x23
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Build fake interrupt return frame for iret
    push dword 0x23         ; User SS
    push ecx                ; User ESP
    pushfd
    pop eax
    or eax, 0x200           ; Set IF (bit 9) so interrupts stay enabled in Ring 3
    push eax                ; EFLAGS
    push dword 0x1B         ; User CS (GDT entry 3, RPL 3 = 0x1B)
    push ebx                ; User EIP

    iret                    ; Drop to Ring 3
