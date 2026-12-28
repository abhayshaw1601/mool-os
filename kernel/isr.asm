; kernel/isr.asm — Interrupt Service Routine (ISR) stubs for CPU exceptions 0–31

bits 32
extern exception_handler

; Macro for exceptions that do NOT push an error code onto the stack
%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    push dword 0            ; Dummy error code so stack layout is always identical
    push dword %1           ; Interrupt number
    jmp isr_common_stub
%endmacro

; Macro for exceptions where the CPU ALREADY pushes an error code
%macro ISR_ERRCODE 1
global isr%1
isr%1:
    push dword %1           ; Interrupt number
    jmp isr_common_stub
%endmacro

; CPU Exceptions 0–31
ISR_NOERRCODE 0             ; Divide By Zero
ISR_NOERRCODE 1             ; Debug
ISR_NOERRCODE 2             ; Non-Maskable Interrupt
ISR_NOERRCODE 3             ; Breakpoint
ISR_NOERRCODE 4             ; Overflow
ISR_NOERRCODE 5             ; Bound Range Exceeded
ISR_NOERRCODE 6             ; Invalid Opcode
ISR_NOERRCODE 7             ; Device Not Available
ISR_ERRCODE   8             ; Double Fault
ISR_NOERRCODE 9             ; Coprocessor Segment Overrun
ISR_ERRCODE   10            ; Invalid TSS
ISR_ERRCODE   11            ; Segment Not Present
ISR_ERRCODE   12            ; Stack-Segment Fault
ISR_ERRCODE   13            ; General Protection Fault
ISR_ERRCODE   14            ; Page Fault
ISR_NOERRCODE 15            ; Reserved
ISR_NOERRCODE 16            ; x87 FPU Floating-Point Error
ISR_ERRCODE   17            ; Alignment Check
ISR_NOERRCODE 18            ; Machine Check
ISR_NOERRCODE 19            ; SIMD Floating-Point Exception
ISR_NOERRCODE 20            ; Virtualization Exception
ISR_ERRCODE   21            ; Control Protection Exception
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_ERRCODE   30            ; Security Exception
ISR_NOERRCODE 31

; Common stub: save registers, call C handler, restore registers, return
isr_common_stub:
    pusha                   ; Save edi, esi, ebp, esp, ebx, edx, ecx, eax
    push ds                 ; Save data segment selector

    mov ax, 0x10            ; Load Kernel Data Segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp                ; Pass pointer to registers_t struct as argument
    call exception_handler
    add esp, 4              ; Pop argument

    pop ds                  ; Restore original data segment
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa                    ; Restore general-purpose registers
    add esp, 8              ; Clean up pushed interrupt number and error code
    iret                    ; Return from interrupt
