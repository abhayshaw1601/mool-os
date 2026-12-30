#include "heap.h"
#include "pmm.h"
#include "paging.h"
#include "sync.h"

static spinlock_t heap_lock = {0, 0};

/* Place kernel heap right after the 4 MB identity-mapped region */
#define HEAP_START      0x00400000U
#define HEAP_INIT_PAGES 16 /* 64 KB initial heap */

typedef struct block_header {
    uint32_t size;              /* Usable payload size in bytes */
    uint8_t  is_free;           /* 1 = free, 0 = allocated */
    struct block_header* next;
} block_header_t;

static block_header_t* heap_head = 0;
static uint32_t heap_end = HEAP_START;

static uint32_t align8(uint32_t n) {
    return (n + 7U) & ~7U;
}

static int heap_expand(uint32_t min_bytes) {
    uint32_t pages = (min_bytes + PAGE_SIZE - 1) / PAGE_SIZE;
    if (pages == 0) {
        pages = 1;
    }

    uint32_t expand_start = heap_end;

    for (uint32_t i = 0; i < pages; i++) {
        uint32_t frame = pmm_alloc_frame();
        if (frame == 0) {
            return 0; /* Out of physical memory */
        }
        map_page(heap_end, frame, PAGE_PRESENT | PAGE_RW);
        heap_end += PAGE_SIZE;
    }

    uint32_t added = pages * PAGE_SIZE;
    block_header_t* new_block = (block_header_t*)expand_start;
    new_block->size = added - sizeof(block_header_t);
    new_block->is_free = 1;
    new_block->next = 0;

    if (heap_head == 0) {
        heap_head = new_block;
    } else {
        block_header_t* curr = heap_head;
        while (curr->next != 0) {
            curr = curr->next;
        }
        curr->next = new_block;

        /* Coalesce with the previous block if it is free */
        if (curr->is_free) {
            curr->size += sizeof(block_header_t) + new_block->size;
            curr->next = 0;
        }
    }

    return 1;
}

void heap_init(void) {
    heap_head = 0;
    heap_end = HEAP_START;
    heap_expand(HEAP_INIT_PAGES * PAGE_SIZE);
}

void* kmalloc(uint32_t size) {
    if (size == 0) {
        return 0;
    }

    size = align8(size);
    spinlock_acquire(&heap_lock);

    for (;;) {
        block_header_t* curr = heap_head;
        while (curr != 0) {
            if (curr->is_free && curr->size >= size) {
                /* Split block if there is enough room for another header + payload */
                if (curr->size >= size + sizeof(block_header_t) + 8) {
                    block_header_t* split =
                        (block_header_t*)((uint8_t*)(curr + 1) + size);
                    split->size = curr->size - size - sizeof(block_header_t);
                    split->is_free = 1;
                    split->next = curr->next;

                    curr->size = size;
                    curr->next = split;
                }

                curr->is_free = 0;
                spinlock_release(&heap_lock);
                return (void*)(curr + 1);
            }
            curr = curr->next;
        }

        /* No free block fit — expand heap and retry */
        if (!heap_expand(size + sizeof(block_header_t))) {
            spinlock_release(&heap_lock);
            return 0;
        }
    }
}

void kfree(void* ptr) {
    if (ptr == 0) {
        return;
    }

    spinlock_acquire(&heap_lock);
    block_header_t* block = ((block_header_t*)ptr) - 1;
    block->is_free = 1;

    /* Coalesce adjacent free blocks */
    block_header_t* curr = heap_head;
    while (curr != 0 && curr->next != 0) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(block_header_t) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
    spinlock_release(&heap_lock);
}
