#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"

void kernel_main(void) {
    vga_clear();
    vga_puts("========================================\n");
    vga_puts("  mool - x86 32-bit Protected Mode\n");
    vga_puts("========================================\n\n");
    vga_puts("[OK] Multiboot2 boot successful!\n");
    vga_puts("[OK] VGA 80x25 text driver initialized.\n");

    gdt_init();
    vga_puts("[OK] GDT initialized (Null, Code, Data).\n");

    idt_init();
    vga_puts("[OK] IDT initialized (256 entries, ISR 0-31).\n");

    pic_remap();
    vga_puts("[OK] PIC remapped (IRQ 0-15 -> INT 32-47).\n");

    /*
     * Phase 1.2 milestone test: uncomment the lines below to trigger a
     * Divide By Zero exception and verify the panic handler runs.
     */
    // volatile int x = 1;
    // volatile int y = 0;
    // volatile int z = x / y;
    // (void)z;
    
}
