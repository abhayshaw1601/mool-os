#include "usermode.h"
#include "pmm.h"
#include "paging.h"
#include "tss.h"

uint32_t usermode_alloc_stack(void) {
    uint32_t frame = pmm_alloc_frame();
    if (frame == 0) {
        return 0;
    }

    /* Map 4 KB stack with USER bit so Ring 3 can access only its own stack */
    map_page(USER_STACK_ADDR, frame, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    return USER_STACK_ADDR + PAGE_SIZE;
}

void usermode_run(void (*entry)(void)) {
    uint32_t user_stack = usermode_alloc_stack();
    if (user_stack == 0) {
        return;
    }

    /* Ensure TSS esp0 points to a valid kernel stack before dropping to Ring 3 */
    uint32_t esp;
    __asm__ volatile ("mov %%esp, %0" : "=r"(esp));
    tss_set_kernel_stack(esp);

    enter_usermode((uint32_t)entry, user_stack);
}
