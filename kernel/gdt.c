#include "gdt.h"
#include "tss.h"

/* One 8-byte entry in the Global Descriptor Table */
struct gdt_entry {
    uint16_t limit_low;   /* Lower 16 bits of the limit */
    uint16_t base_low;    /* Lower 16 bits of the base */
    uint8_t  base_mid;    /* Next 8 bits of the base */
    uint8_t  access;      /* Access byte (present, ring, code/data, read/write) */
    uint8_t  granularity; /* Upper 4 bits of limit + flags (4KB granularity, 32-bit) */
    uint8_t  base_high;   /* Upper 8 bits of the base */
} __attribute__((packed));

/* Pointer structure passed to the LGDT instruction */
struct gdt_ptr {
    uint16_t limit;       /* Size of GDT in bytes minus 1 */
    uint32_t base;        /* Linear address of the GDT */
} __attribute__((packed));

static struct gdt_entry gdt[6];
static struct gdt_ptr   gp;

static void gdt_set_gate(int num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    gdt[num].base_low    = (base & 0xFFFF);
    gdt[num].base_mid    = (base >> 16) & 0xFF;
    gdt[num].base_high   = (base >> 24) & 0xFF;

    gdt[num].limit_low   = (limit & 0xFFFF);
    gdt[num].granularity = (limit >> 16) & 0x0F;
    gdt[num].granularity |= (gran & 0xF0);
    gdt[num].access      = access;
}

void gdt_init(void) {
    gp.limit = (sizeof(struct gdt_entry) * 6) - 1;
    gp.base  = (uint32_t)&gdt;

    /* 0: Null descriptor (required by x86 hardware) */
    gdt_set_gate(0, 0, 0, 0, 0);

    /* 1: Kernel Code Segment (selector 0x08): Ring 0 */
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);

    /* 2: Kernel Data Segment (selector 0x10): Ring 0 */
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

    /* 3: User Code Segment (selector 0x18 / 0x1B with RPL 3): Ring 3 */
    gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);

    /* 4: User Data Segment (selector 0x20 / 0x23 with RPL 3): Ring 3 */
    gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);

    /* 5: Task State Segment (selector 0x28) */
    tss_init(0x10, 0);
    gdt_set_gate(5, tss_get_base(), tss_get_limit(), 0x89, 0x00);

    /* Load the GDT and flush all segment registers */
    __asm__ volatile (
        "lgdt (%0)\n\t"
        "mov $0x10, %%ax\n\t"
        "mov %%ax, %%ds\n\t"
        "mov %%ax, %%es\n\t"
        "mov %%ax, %%fs\n\t"
        "mov %%ax, %%gs\n\t"
        "mov %%ax, %%ss\n\t"
        "ljmp $0x08, $1f\n\t"
        "1:\n\t"
        :
        : "r"(&gp)
        : "eax", "memory"
    );

    /* Load the TSS register */
    tss_flush();
}
