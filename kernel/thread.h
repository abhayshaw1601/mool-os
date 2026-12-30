#ifndef THREAD_H
#define THREAD_H

#include <stdint.h>

#define THREAD_READY   0
#define THREAD_RUNNING 1
#define THREAD_DEAD    2

#define THREAD_STACK_SIZE 4096

typedef struct thread {
    uint32_t id;
    uint32_t esp;
    void*    stack_base;
    uint8_t  state;
    struct thread* next;
} thread_t;

void thread_init(void);
thread_t* thread_create(void (*entry)(void));
void thread_yield(void);
void thread_exit(void);
void thread_schedule_tick(void);
uint32_t thread_count(void);
thread_t* thread_current(void);

#endif
