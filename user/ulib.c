#include "ulib.h"

#define SYS_EXIT   1
#define SYS_READ   3
#define SYS_WRITE  4
#define SYS_GETPID 20
#define SYS_MALLOC 45

static inline int syscall3(uint32_t num, uint32_t a1, uint32_t a2, uint32_t a3) {
    int ret;
    __asm__ volatile (
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(a1), "c"(a2), "d"(a3)
        : "memory"
    );
    return ret;
}

void exit(int code) {
    syscall3(SYS_EXIT, (uint32_t)code, 0, 0);
    for (;;) { }
}

int read(int fd, void* buf, uint32_t len) {
    return syscall3(SYS_READ, (uint32_t)fd, (uint32_t)buf, len);
}

int write(int fd, const void* buf, uint32_t len) {
    return syscall3(SYS_WRITE, (uint32_t)fd, (uint32_t)buf, len);
}

uint32_t getpid(void) {
    return (uint32_t)syscall3(SYS_GETPID, 0, 0, 0);
}

void* malloc(uint32_t size) {
    return (void*)syscall3(SYS_MALLOC, size, 0, 0);
}
