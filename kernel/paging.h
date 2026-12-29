#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>
#include "idt.h"

#define PAGE_PRESENT 0x1
#define PAGE_RW      0x2
#define PAGE_USER    0x4

void paging_init(void);
void map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);
void unmap_page(uint32_t virt_addr);
void page_fault_handler(registers_t* regs);

#endif
