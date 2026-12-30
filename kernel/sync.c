#include "sync.h"
#include "thread.h"

static inline uint32_t save_and_cli(void) {
    uint32_t eflags;
    __asm__ volatile (
        "pushfl\n\t"
        "popl %0\n\t"
        "cli\n\t"
        : "=r"(eflags)
        :
        : "memory"
    );
    return eflags;
}

static inline void restore_eflags(uint32_t eflags) {
    __asm__ volatile (
        "pushl %0\n\t"
        "popfl\n\t"
        :
        : "r"(eflags)
        : "memory", "cc"
    );
}

static inline uint32_t atomic_xchg(volatile uint32_t* addr, uint32_t val) {
    uint32_t result;
    __asm__ volatile (
        "xchgl %0, %1"
        : "=r"(result), "+m"(*addr)
        : "0"(val)
        : "memory"
    );
    return result;
}

void spinlock_init(spinlock_t* lock) {
    lock->locked = 0;
    lock->saved_eflags = 0;
}

void spinlock_acquire(spinlock_t* lock) {
    uint32_t eflags = save_and_cli();
    while (atomic_xchg(&lock->locked, 1) != 0) {
        /* spin */
    }
    lock->saved_eflags = eflags;
}

void spinlock_release(spinlock_t* lock) {
    uint32_t eflags = lock->saved_eflags;
    atomic_xchg(&lock->locked, 0);
    restore_eflags(eflags);
}

void mutex_init(mutex_t* m) {
    m->locked = 0;
}

void mutex_lock(mutex_t* m) {
    while (atomic_xchg(&m->locked, 1) != 0) {
        thread_yield();
    }
}

void mutex_unlock(mutex_t* m) {
    atomic_xchg(&m->locked, 0);
}
