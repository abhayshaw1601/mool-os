#ifndef INITRD_H
#define INITRD_H

#include <stdint.h>

int initrd_init(uint32_t mb_magic, uint32_t mb_info_addr);

#endif
