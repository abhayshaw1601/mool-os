#ifndef USERMODE_H
#define USERMODE_H

#include <stdint.h>

#define USER_STACK_ADDR 0x00800000U

extern void enter_usermode(uint32_t entry_point, uint32_t user_stack);

uint32_t usermode_alloc_stack(void);
void usermode_run(void (*entry)(void));

#endif
