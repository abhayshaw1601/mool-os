#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdint.h>
#include "idt.h"

#define SYS_EXIT   1
#define SYS_READ   3
#define SYS_WRITE  4
#define SYS_GETPID 20
#define SYS_MALLOC 45

void syscall_init(void);
void syscall_handler(registers_t* regs);

#endif
