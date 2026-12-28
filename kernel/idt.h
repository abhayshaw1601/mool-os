#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* Saved CPU state passed to exception/interrupt handlers */
typedef struct {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax; /* from pusha */
    uint32_t int_no, err_code;                       /* from ISR stub */
    uint32_t eip, cs, eflags, useresp, ss;           /* pushed by CPU */
} registers_t;

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);
void idt_init(void);

#endif
