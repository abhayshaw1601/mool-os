#include "vga.h"

void kernel_main(void) {
    vga_clear();
    vga_puts("========================================\n");
    vga_puts("  mool - x86 32-bit Protected Mode\n");
    vga_puts("========================================\n\n");
    vga_puts("[OK] Multiboot2 boot successful!\n");
    vga_puts("[OK] VGA 80x25 text driver initialized.\n");
}
