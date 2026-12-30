#ifndef ULIB_H
#define ULIB_H

#include <stdint.h>

void exit(int code);
int read(int fd, void* buf, uint32_t len);
int write(int fd, const void* buf, uint32_t len);
uint32_t getpid(void);
void* malloc(uint32_t size);

#endif
