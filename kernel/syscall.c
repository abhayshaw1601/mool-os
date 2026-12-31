#include "syscall.h"
#include "idt.h"
#include "vfs.h"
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

        case SYS_READ: {
            vfs_node_t* node = vfs_get_fd((int)regs->ebx);
            uint8_t* buf = (uint8_t*)regs->ecx;
            uint32_t len = regs->edx;
            regs->eax = (node != 0) ? vfs_read(node, 0, len, buf) : 0;
            break;
        }

        case SYS_WRITE: {
            vfs_node_t* node = vfs_get_fd((int)regs->ebx);
            const uint8_t* buf = (const uint8_t*)regs->ecx;
            uint32_t len = regs->edx;
            regs->eax = (node != 0) ? vfs_write(node, 0, len, buf) : 0;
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
