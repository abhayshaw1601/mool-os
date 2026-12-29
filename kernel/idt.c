#include "idt.h"
#include "pic.h"
#include "paging.h"
#include "vga.h"

/* One 8-byte entry in the Interrupt Descriptor Table */
struct idt_entry {
    uint16_t base_low;    /* Lower 16 bits of handler address */
    uint16_t sel;         /* Kernel code segment selector (0x08) */
    uint8_t  always0;     /* Always 0 */
    uint8_t  flags;       /* Type & attributes (0x8E = 32-bit interrupt gate, Ring 0) */
    uint16_t base_high;   /* Upper 16 bits of handler address */
} __attribute__((packed));

/* Pointer structure passed to the LIDT instruction */
struct idt_ptr {
    uint16_t limit;       /* Size of IDT in bytes minus 1 */
    uint32_t base;        /* Linear address of the IDT */
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr   idtp;
static irq_callback_t   irq_handlers[16];

/* External ISR stubs defined in kernel/isr.asm */
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);
extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);
extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);
extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);
extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);

extern void irq0(void);  extern void irq1(void);  extern void irq2(void);  extern void irq3(void);
extern void irq4(void);  extern void irq5(void);  extern void irq6(void);  extern void irq7(void);
extern void irq8(void);  extern void irq9(void);  extern void irq10(void); extern void irq11(void);
extern void irq12(void); extern void irq13(void); extern void irq14(void); extern void irq15(void);

static const char* exception_messages[32] = {
    "Division By Zero",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 FPU Floating-Point Error",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Security Exception",
    "Reserved"
};

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_low  = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].sel       = sel;
    idt[num].always0   = 0;
    idt[num].flags     = flags;
}

void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base  = (uint32_t)&idt;

    /* Clear all 256 entries first */
    for (int i = 0; i < 256; i++) {
        idt_set_gate((uint8_t)i, 0, 0, 0);
    }

    /* Install CPU exception handlers (INT 0–31) */
    uint32_t stubs[32] = {
        (uint32_t)isr0,  (uint32_t)isr1,  (uint32_t)isr2,  (uint32_t)isr3,
        (uint32_t)isr4,  (uint32_t)isr5,  (uint32_t)isr6,  (uint32_t)isr7,
        (uint32_t)isr8,  (uint32_t)isr9,  (uint32_t)isr10, (uint32_t)isr11,
        (uint32_t)isr12, (uint32_t)isr13, (uint32_t)isr14, (uint32_t)isr15,
        (uint32_t)isr16, (uint32_t)isr17, (uint32_t)isr18, (uint32_t)isr19,
        (uint32_t)isr20, (uint32_t)isr21, (uint32_t)isr22, (uint32_t)isr23,
        (uint32_t)isr24, (uint32_t)isr25, (uint32_t)isr26, (uint32_t)isr27,
        (uint32_t)isr28, (uint32_t)isr29, (uint32_t)isr30, (uint32_t)isr31
    };

    for (int i = 0; i < 32; i++) {
        idt_set_gate((uint8_t)i, stubs[i], 0x08, 0x8E);
    }

    /* Install hardware IRQ handlers (INT 32-47) */
    uint32_t irq_stubs[16] = {
        (uint32_t)irq0,  (uint32_t)irq1,  (uint32_t)irq2,  (uint32_t)irq3,
        (uint32_t)irq4,  (uint32_t)irq5,  (uint32_t)irq6,  (uint32_t)irq7,
        (uint32_t)irq8,  (uint32_t)irq9,  (uint32_t)irq10, (uint32_t)irq11,
        (uint32_t)irq12, (uint32_t)irq13, (uint32_t)irq14, (uint32_t)irq15
    };

    for (int i = 0; i < 16; i++) {
        irq_handlers[i] = 0;
        idt_set_gate((uint8_t)(32 + i), irq_stubs[i], 0x08, 0x8E);
    }

    /* Load the IDT into the CPU */
    __asm__ volatile ("lidt (%0)" : : "r"(&idtp) : "memory");
}

void idt_register_irq(uint8_t irq, irq_callback_t handler) {
    if (irq < 16) {
        irq_handlers[irq] = handler;
    }
}

void irq_handler(registers_t* regs) {
    uint8_t irq = (uint8_t)(regs->int_no - 32);
    if (irq < 16 && irq_handlers[irq] != 0) {
        irq_handlers[irq](regs);
    }
    pic_send_eoi(irq);
}

void exception_handler(registers_t* regs) {
    if (regs->int_no == 14) {
        page_fault_handler(regs);
        return;
    }

    vga_puts("\n[KERNEL PANIC] CPU Exception: ");
    if (regs->int_no < 32) {
        vga_puts(exception_messages[regs->int_no]);
    } else {
        vga_puts("Unknown");
    }
    vga_puts("\nSystem halted.\n");

    __asm__ volatile ("cli; hlt");
    for (;;) { }
}
