#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "timer.h"
#include "keyboard.h"
#include "shell.h"
#include "pmm.h"
#include "paging.h"
#include "heap.h"
#include "thread.h"
#include "syscall.h"
#include "vfs.h"
#include "initrd.h"

// P3.3 uncomment to test concurrency
// static void thread_a(void) {
//     for (int i = 0; i < 10; i++) {
//         vga_putchar('A');
//         thread_yield();
//     }
// }

// static void thread_b(void) {
//     for (int i = 0; i < 10; i++) {
//         vga_putchar('B');
//         thread_yield();
//     }
// }

void kernel_main(uint32_t mb_magic, uint32_t mb_info_addr) {
    vga_clear();
    vga_puts("========================================\n");
    vga_puts("  mool - x86 32-bit Protected Mode\n");
    vga_puts("========================================\n\n");
    vga_puts("[OK] Multiboot2 boot successful!\n");
    vga_puts("[OK] VGA 80x25 text driver initialized.\n");

    gdt_init();
    vga_puts("[OK] GDT + TSS initialized (Ring 0/3 + TSS).\n");

    idt_init();
    vga_puts("[OK] IDT initialized (256 entries, ISR 0-31, IRQ 0-15).\n");

    pic_remap();
    vga_puts("[OK] PIC remapped (IRQ 0-15 -> INT 32-47).\n");

    timer_init(100);
    vga_puts("[OK] PIT timer initialized (100 Hz).\n");

    keyboard_init();
    vga_puts("[OK] PS/2 keyboard initialized.\n");

    pmm_init(mb_magic, mb_info_addr);
    vga_puts("[OK] PMM initialized (4 KB frame bitmap).\n");

    paging_init();
    vga_puts("[OK] Paging enabled (first 4 MB identity-mapped).\n");

    heap_init();
    vga_puts("[OK] Kernel heap initialized (64 KB @ 0x00400000).\n");

    thread_init();
    vga_puts("[OK] Kernel thread manager initialized.\n");

    syscall_init();
    vga_puts("[OK] Syscall interface initialized (int 0x80).\n");

    vfs_init();
    vga_puts("[OK] VFS initialized (fd 0/1/2 -> console).\n");

    if (initrd_init(mb_magic, mb_info_addr)) {
        vga_puts("[OK] initrd mounted at /.\n\n");
    } else {
        vga_puts("[WARN] initrd module not found.\n\n");
    }
    //p3.3 uncomment for concurrent threads test
    // thread_create(thread_a);
    // thread_create(thread_b);

    /*
     * Phase 2.2 milestone test: uncomment to trigger a Page Fault with CR2 = 0xDEADBEEF
     */
    // volatile uint32_t* bad_ptr = (uint32_t*)0xDEADBEEF;
    // volatile uint32_t val = *bad_ptr;
    // (void)val;
     

    shell_init();

    /* Enable hardware interrupts */
    __asm__ volatile ("sti");

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
