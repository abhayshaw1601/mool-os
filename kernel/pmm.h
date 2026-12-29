#ifndef PMM_H
#define PMM_H

#include <stdint.h>

#define PAGE_SIZE 4096

void pmm_init(uint32_t mb_magic, uint32_t mb_info_addr);
uint32_t pmm_alloc_frame(void);
void pmm_free_frame(uint32_t addr);

uint32_t pmm_get_total_frames(void);
uint32_t pmm_get_used_frames(void);
uint32_t pmm_get_free_frames(void);
uint32_t pmm_get_total_kb(void);

#endif
