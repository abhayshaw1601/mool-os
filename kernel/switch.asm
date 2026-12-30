; kernel/switch.asm — Cooperative/preemptive stack context switch

bits 32
global context_switch

; void context_switch(uint32_t* old_esp, uint32_t new_esp)
context_switch:
    mov eax, [esp + 4]      ; pointer to current thread's esp field
    mov edx, [esp + 8]      ; next thread's saved esp

    ; Save callee-saved registers (cdecl)
    push ebx
    push esi
    push edi
    push ebp

    mov [eax], esp          ; save current stack pointer
    mov esp, edx            ; switch to next thread's stack

    ; Restore callee-saved registers of the next thread
    pop ebp
    pop edi
    pop esi
    pop ebx

    ret                     ; pop and jump to next thread's saved EIP
