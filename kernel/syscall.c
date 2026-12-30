#include "syscall.h"
#include "idt.h"
#include "vga.h"
#include "thread.h"
#include "heap.h"

extern void isr128(void);

void syscall_init(void) {
    /* 0xEE = present (1), DPL=3 (11), 32-bit interrupt gate (01110) */
    idt_set_gate(0x80, (uint32_t)isr128, 0x08, 0xEE);
}

void syscall_handler(registers_t* regs) {
    switch (regs->eax) {
        case SYS_EXIT:
            thread_exit();
            regs->eax = 0;
            break;

        case SYS_READ:
            /* Stdin/VFS read will be wired in Phase 5.1 */
            regs->eax = 0;
            break;

        case SYS_WRITE: {
            const char* buf = (const char*)regs->ecx;
            uint32_t len = regs->edx;
            for (uint32_t i = 0; i < len; i++) {
                vga_putchar(buf[i]);
            }
            regs->eax = len;
            break;
        }

        case SYS_GETPID: {
            thread_t* t = thread_current();
            regs->eax = (t != 0) ? t->id : 0;
            break;
        }

        case SYS_MALLOC:
            regs->eax = (uint32_t)kmalloc(regs->ebx);
            break;

        default:
            regs->eax = (uint32_t)-1;
            break;
    }
}
