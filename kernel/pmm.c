#include "pmm.h"
#include "sync.h"

static spinlock_t pmm_lock = {0, 0};

#define MULTIBOOT2_MAGIC   0x36D76289
#define MB2_TAG_END        0
#define MB2_TAG_MODULE     3
#define MB2_TAG_MMAP       6
#define MB2_MMAP_AVAILABLE 1

/* Support up to 128 MB of physical RAM (32768 frames of 4 KB) */
#define MAX_FRAMES (128 * 1024 * 1024 / PAGE_SIZE)
#define BITMAP_SIZE (MAX_FRAMES / 8)

/* Linker symbols marking the kernel's physical range */
extern uint8_t kernel_start[];
extern uint8_t kernel_end[];

struct mb2_header {
    uint32_t total_size;
    uint32_t reserved;
} __attribute__((packed));

struct mb2_tag {
    uint32_t type;
    uint32_t size;
} __attribute__((packed));

struct mb2_tag_mmap {
    uint32_t type;
    uint32_t size;
    uint32_t entry_size;
    uint32_t entry_version;
} __attribute__((packed));

struct mb2_tag_module {
    uint32_t type;
    uint32_t size;
    uint32_t mod_start;
    uint32_t mod_end;
} __attribute__((packed));

struct mb2_mmap_entry {
    uint64_t addr;
    uint64_t len;
    uint32_t type;
    uint32_t zero;
} __attribute__((packed));

/* 1 bit per 4 KB frame: 1 = used, 0 = free */
static uint8_t frame_bitmap[BITMAP_SIZE];
static uint32_t total_frames = 0;

static inline void bitmap_set(uint32_t frame) {
    frame_bitmap[frame / 8] |= (uint8_t)(1U << (frame % 8));
}

static inline void bitmap_clear(uint32_t frame) {
    frame_bitmap[frame / 8] &= (uint8_t)~(1U << (frame % 8));
}

static inline int bitmap_test(uint32_t frame) {
    return (frame_bitmap[frame / 8] & (1U << (frame % 8))) != 0;
}

static void mark_region_free(uint32_t base, uint32_t length) {
    uint32_t start = base / PAGE_SIZE;
    uint32_t end   = (base + length) / PAGE_SIZE;
    if (end > MAX_FRAMES) {
        end = MAX_FRAMES;
    }
    for (uint32_t f = start; f < end; f++) {
        bitmap_clear(f);
    }
}

static void mark_region_used(uint32_t base, uint32_t length) {
    uint32_t start = base / PAGE_SIZE;
    uint32_t end   = (base + length + PAGE_SIZE - 1) / PAGE_SIZE;
    if (end > MAX_FRAMES) {
        end = MAX_FRAMES;
    }
    for (uint32_t f = start; f < end; f++) {
        bitmap_set(f);
    }
}

void pmm_init(uint32_t mb_magic, uint32_t mb_info_addr) {
    /* Start with all frames marked used */
    for (uint32_t i = 0; i < BITMAP_SIZE; i++) {
        frame_bitmap[i] = 0xFF;
    }
    total_frames = 0;

    if (mb_magic != MULTIBOOT2_MAGIC || mb_info_addr == 0) {
        return;
    }

    struct mb2_header* mb = (struct mb2_header*)mb_info_addr;
    uint32_t offset = sizeof(struct mb2_header);

    while (offset < mb->total_size) {
        struct mb2_tag* tag = (struct mb2_tag*)(mb_info_addr + offset);
        if (tag->type == MB2_TAG_END) {
            break;
        }

        if (tag->type == MB2_TAG_MMAP) {
            struct mb2_tag_mmap* mmap = (struct mb2_tag_mmap*)tag;
            uint32_t entry_offset = sizeof(struct mb2_tag_mmap);

            while (entry_offset < mmap->size) {
                struct mb2_mmap_entry* entry =
                    (struct mb2_mmap_entry*)((uint32_t)mmap + entry_offset);

                if (entry->type == MB2_MMAP_AVAILABLE && entry->addr < 0x100000000ULL) {
                    uint64_t end64 = entry->addr + entry->len;
                    uint32_t base = (uint32_t)entry->addr;
                    uint32_t len  = (end64 > 0x100000000ULL)
                                        ? (0xFFFFFFFFU - base)
                                        : (uint32_t)entry->len;

                    mark_region_free(base, len);

                    uint32_t end_frame = (base + len) / PAGE_SIZE;
                    if (end_frame > MAX_FRAMES) {
                        end_frame = MAX_FRAMES;
                    }
                    if (end_frame > total_frames) {
                        total_frames = end_frame;
                    }
                }

                entry_offset += mmap->entry_size;
            }
        }

        /* Multiboot2 tags are padded to 8-byte alignment */
        offset += (tag->size + 7) & ~7U;
    }

    /* Reserve first 1 MB (BIOS, IVT, VGA 0xB8000) */
    mark_region_used(0x0, 0x100000);

    /* Reserve the kernel binary itself */
    uint32_t kstart = (uint32_t)kernel_start;
    uint32_t kend   = (uint32_t)kernel_end;
    if (kend > kstart) {
        mark_region_used(kstart, kend - kstart);
    }

    /* Reserve the Multiboot2 info structure */
    mark_region_used(mb_info_addr, mb->total_size);

    /* Reserve any Multiboot2 modules (e.g., initrd.img) so PMM never overwrites them */
    offset = sizeof(struct mb2_header);
    while (offset < mb->total_size) {
        struct mb2_tag* tag = (struct mb2_tag*)(mb_info_addr + offset);
        if (tag->type == MB2_TAG_END) {
            break;
        }
        if (tag->type == MB2_TAG_MODULE) {
            struct mb2_tag_module* mod = (struct mb2_tag_module*)tag;
            if (mod->mod_end > mod->mod_start) {
                mark_region_used(mod->mod_start, mod->mod_end - mod->mod_start);
            }
        }
        offset += (tag->size + 7) & ~7U;
    }
}

uint32_t pmm_alloc_frame(void) {
    spinlock_acquire(&pmm_lock);
    for (uint32_t f = 0; f < total_frames; f++) {
        if (!bitmap_test(f)) {
            bitmap_set(f);
            spinlock_release(&pmm_lock);
            return f * PAGE_SIZE;
        }
    }
    spinlock_release(&pmm_lock);
    return 0; /* Out of memory */
}

void pmm_free_frame(uint32_t addr) {
    spinlock_acquire(&pmm_lock);
    uint32_t frame = addr / PAGE_SIZE;
    if (frame < total_frames) {
        bitmap_clear(frame);
    }
    spinlock_release(&pmm_lock);
}

uint32_t pmm_get_total_frames(void) {
    return total_frames;
}

uint32_t pmm_get_used_frames(void) {
    spinlock_acquire(&pmm_lock);
    uint32_t used = 0;
    for (uint32_t f = 0; f < total_frames; f++) {
        if (bitmap_test(f)) {
            used++;
        }
    }
    spinlock_release(&pmm_lock);
    return used;
}

uint32_t pmm_get_free_frames(void) {
    return total_frames - pmm_get_used_frames();
}

uint32_t pmm_get_total_kb(void) {
    return total_frames * (PAGE_SIZE / 1024);
}
