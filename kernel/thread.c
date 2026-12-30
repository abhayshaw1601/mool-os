#include "thread.h"
#include "heap.h"
#include "sync.h"
#include "tss.h"

static spinlock_t sched_lock = {0, 0};

extern void context_switch(uint32_t* old_esp, uint32_t new_esp);

static thread_t* current_thread = 0;
static uint32_t  next_thread_id = 1;

void thread_init(void) {
    thread_t* main_t = (thread_t*)kmalloc(sizeof(thread_t));
    if (main_t == 0) {
        return;
    }

    main_t->id         = 0;
    main_t->esp        = 0;
    main_t->stack_base = 0; /* uses the boot stack */
    main_t->state      = THREAD_RUNNING;
    main_t->next       = main_t; /* circular list of 1 */

    current_thread = main_t;
}

thread_t* thread_create(void (*entry)(void)) {
    if (current_thread == 0 || entry == 0) {
        return 0;
    }

    thread_t* t = (thread_t*)kmalloc(sizeof(thread_t));
    if (t == 0) {
        return 0;
    }

    void* stack = kmalloc(THREAD_STACK_SIZE);
    if (stack == 0) {
        kfree(t);
        return 0;
    }

    /* Set up initial stack frame matching context_switch's pop order */
    uint32_t* sp = (uint32_t*)((uint8_t*)stack + THREAD_STACK_SIZE);

    *(--sp) = (uint32_t)thread_exit; /* return address if entry() returns */
    *(--sp) = (uint32_t)entry;       /* EIP popped by `ret` in context_switch */
    *(--sp) = 0;                     /* ebx */
    *(--sp) = 0;                     /* esi */
    *(--sp) = 0;                     /* edi */
    *(--sp) = 0;                     /* ebp */

    t->id         = next_thread_id++;
    t->esp        = (uint32_t)sp;
    t->stack_base = stack;
    t->state      = THREAD_READY;

    /* Insert into circular ready list right after current_thread */
    spinlock_acquire(&sched_lock);
    t->next = current_thread->next;
    current_thread->next = t;
    spinlock_release(&sched_lock);

    return t;
}

void thread_yield(void) {
    if (current_thread == 0 || current_thread->next == current_thread) {
        return;
    }

    spinlock_acquire(&sched_lock);
    thread_t* prev = current_thread;
    thread_t* next = prev->next;

    /* Find the next runnable thread */
    while (next != prev && next->state == THREAD_DEAD) {
        next = next->next;
    }

    if (next == prev) {
        spinlock_release(&sched_lock);
        return;
    }

    if (prev->state == THREAD_RUNNING) {
        prev->state = THREAD_READY;
    }
    next->state = THREAD_RUNNING;
    current_thread = next;
    if (next->stack_base != 0) {
        tss_set_kernel_stack((uint32_t)((uint8_t*)next->stack_base + THREAD_STACK_SIZE));
    }
    spinlock_release(&sched_lock);

    context_switch(&prev->esp, next->esp);
}

void thread_exit(void) {
    if (current_thread == 0) {
        return;
    }
    current_thread->state = THREAD_DEAD;
    thread_yield();
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

thread_t* thread_current(void) {
    return current_thread;
}

void thread_schedule_tick(void) {
    static uint32_t slice = 0;
    slice++;
    /* Preempt every 5 timer ticks (50 ms at 100 Hz) */
    if (slice >= 5) {
        slice = 0;
        thread_yield();
    }
}

uint32_t thread_count(void) {
    if (current_thread == 0) {
        return 0;
    }
    spinlock_acquire(&sched_lock);
    uint32_t count = 0;
    thread_t* t = current_thread;
    do {
        if (t->state != THREAD_DEAD) {
            count++;
        }
        t = t->next;
    } while (t != current_thread);
    spinlock_release(&sched_lock);
    return count;
}
