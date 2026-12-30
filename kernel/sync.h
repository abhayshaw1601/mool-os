#ifndef SYNC_H
#define SYNC_H

#include <stdint.h>

typedef struct {
    volatile uint32_t locked;
    uint32_t saved_eflags;
} spinlock_t;

typedef struct {
    volatile uint32_t locked;
} mutex_t;

void spinlock_init(spinlock_t* lock);
void spinlock_acquire(spinlock_t* lock);
void spinlock_release(spinlock_t* lock);

void mutex_init(mutex_t* m);
void mutex_lock(mutex_t* m);
void mutex_unlock(mutex_t* m);

#endif
