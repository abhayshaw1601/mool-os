#include "paging.h"
#include "pmm.h"
#include "vga.h"

/* 1024 entries each, strictly 4 KB aligned */
static uint32_t page_directory[1024] __attribute__((aligned(4096)));
static uint32_t first_page_table[1024] __attribute__((aligned(4096)));

static inline void invlpg(uint32_t addr) {
    __asm__ volatile ("invlpg (%0)" : : "r"(addr) : "memory");
}

static inline void load_page_directory(uint32_t pd_phys) {
    __asm__ volatile ("mov %0, %%cr3" : : "r"(pd_phys) : "memory");
}

static inline void enable_paging(void) {
    uint32_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000U; /* Set PG (bit 31) */
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");
}

static void print_hex(uint32_t val) {
    const char* hex = "0123456789ABCDEF";
    vga_puts("0x");
    for (int shift = 28; shift >= 0; shift -= 4) {
        vga_putchar(hex[(val >> shift) & 0xF]);
    }
}

void paging_init(void) {
    /* Clear page directory */
    for (int i = 0; i < 1024; i++) {
        page_directory[i] = 0;
    }

    /* Identity-map the first 4 MB (covers BIOS, VGA 0xB8000, and kernel at 1 MB) */
    for (int i = 0; i < 1024; i++) {
        first_page_table[i] = ((uint32_t)i * PAGE_SIZE) | PAGE_PRESENT | PAGE_RW;
    }

    page_directory[0] = ((uint32_t)first_page_table) | PAGE_PRESENT | PAGE_RW;

    load_page_directory((uint32_t)page_directory);
    enable_paging();
}

void map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags) {
    uint32_t pd_idx = virt_addr >> 22;
    uint32_t pt_idx = (virt_addr >> 12) & 0x3FF;

    if ((page_directory[pd_idx] & PAGE_PRESENT) == 0) {
        uint32_t new_pt_phys = pmm_alloc_frame();
        if (new_pt_phys == 0) {
            return; /* Out of physical memory */
        }

        uint32_t* new_pt = (uint32_t*)new_pt_phys;
        for (int i = 0; i < 1024; i++) {
            new_pt[i] = 0;
        }

        page_directory[pd_idx] = (new_pt_phys & ~0xFFFU) | PAGE_PRESENT | PAGE_RW | (flags & PAGE_USER);
    }

    uint32_t* pt = (uint32_t*)(page_directory[pd_idx] & ~0xFFFU);
    pt[pt_idx] = (phys_addr & ~0xFFFU) | (flags & 0xFFFU) | PAGE_PRESENT;
    invlpg(virt_addr);
}

void unmap_page(uint32_t virt_addr) {
    uint32_t pd_idx = virt_addr >> 22;
    uint32_t pt_idx = (virt_addr >> 12) & 0x3FF;

    if ((page_directory[pd_idx] & PAGE_PRESENT) == 0) {
        return;
    }

    uint32_t* pt = (uint32_t*)(page_directory[pd_idx] & ~0xFFFU);
    pt[pt_idx] = 0;
    invlpg(virt_addr);
}

void page_fault_handler(registers_t* regs) {
    uint32_t faulting_addr;
    __asm__ volatile ("mov %%cr2, %0" : "=r"(faulting_addr));

    int present = regs->err_code & 0x1;
    int rw      = regs->err_code & 0x2;
    int user    = regs->err_code & 0x4;

    vga_puts("\n[PAGE FAULT] Faulting address: ");
    print_hex(faulting_addr);
    vga_puts("\nFlags: ");
    vga_puts(present ? "protection-violation " : "not-present ");
    vga_puts(rw ? "write " : "read ");
    vga_puts(user ? "user-mode\n" : "kernel-mode\n");
    vga_puts("System halted.\n");

    __asm__ volatile ("cli; hlt");
    for (;;) { }
}
