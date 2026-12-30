#include "tss.h"

static tss_entry_t tss;

void tss_init(uint32_t kernel_ss, uint32_t kernel_esp) {
    uint8_t* p = (uint8_t*)&tss;
    for (uint32_t i = 0; i < sizeof(tss_entry_t); i++) {
        p[i] = 0;
    }

    tss.ss0 = kernel_ss;
    tss.esp0 = kernel_esp;
    tss.iomap_base = sizeof(tss_entry_t);
}

void tss_set_kernel_stack(uint32_t esp0) {
    tss.esp0 = esp0;
}

void tss_flush(void) {
    /* Load TSS descriptor at GDT index 5 (selector 0x28) */
    __asm__ volatile ("ltr %%ax" : : "a"(0x28));
}

uint32_t tss_get_base(void) {
    return (uint32_t)&tss;
}

uint32_t tss_get_limit(void) {
    return sizeof(tss_entry_t) - 1;
}
