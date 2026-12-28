/* kernel/linker.ld — Memory layout for mool (placed at 1 MB) */

ENTRY(_start)

SECTIONS
{
    /* Load the kernel starting at physical address 1 MB (0x100000) */
    . = 1M;
    kernel_start = .;

    /* Code section: .multiboot_header MUST come first so GRUB finds it */
    .text ALIGN(4K) :
    {
        *(.multiboot_header)
        *(.text*)
    }

    /* Read-only data (string literals, constants) */
    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    /* Initialized read-write data */
    .data ALIGN(4K) :
    {
        *(.data*)
    }

    /* Uninitialized read-write data (stack, static arrays) */
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss*)
    }

    kernel_end = .;
}
