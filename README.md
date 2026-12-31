# mool

A minimal 32-bit x86 operating system written in freestanding C and NASM assembly. Booted with GRUB (Multiboot2) and tested in QEMU.

## Requirements

On Ubuntu / WSL2:

```bash
sudo apt install build-essential nasm grub-pc-bin grub-common xorriso mtools qemu-system-x86
```

## Build and Run

```bash
make        # build kernel.bin and mool.iso
make run    # build and boot in QEMU
make debug  # boot in QEMU with interrupt and reset logging
make clean  # remove build artifacts
```

## Layout

```text
boot/
  boot.asm        Multiboot2 header, 16 KB stack, calls kernel_main
  grub.cfg        GRUB menu entry
kernel/
  linker.ld       Places the kernel at physical address 0x100000 (1 MB)
  kernel.c        Kernel entry point
  vga.c / vga.h   80x25 monochrome VGA text-mode driver (0xB8000)
  io.h            Inline assembly port I/O (inb, outb, io_wait)
  gdt.c / gdt.h   Global Descriptor Table (Ring 0/3 segments + TSS)
  tss.c / tss.h   Task State Segment (esp0 updated on context switch)
  idt.c / idt.h   Interrupt Descriptor Table and exception handler
  isr.asm         ISR stubs for CPU exceptions 0-31 and IRQs 0-15
  pic.c / pic.h   8259 PIC remapping (IRQ 0-15 -> INT 32-47)
  timer.c / .h    PIT (IRQ0) system tick and uptime counter
  keyboard.c / .h PS/2 (IRQ1) keyboard scancode driver
  string.c / .h   Freestanding string helpers (strlen, strcmp, strncmp)
  shell.c / .h    Minimal built-in command shell
  pmm.c / pmm.h   Physical memory manager (4 KB frame bitmap)
  paging.c / .h   32-bit 2-level paging and page fault handler
  heap.c / heap.h Kernel heap allocator (kmalloc / kfree)
  thread.c / .h   Kernel threads and round-robin yielding
  switch.asm      Assembly stack context_switch routine
  sync.c / sync.h Spinlock and mutex primitives (xchg)
  usermode.c / .h User stack mapping and Ring 3 transition helper
  usermode_asm.asm enter_usermode iret stub (Ring 0 -> Ring 3)
  syscall.c / .h  int 0x80 syscall dispatcher
  vfs.c / vfs.h   Virtual File System layer and fd 0/1/2 console table
  initrd.c / .h   Multiboot2 initrd reader mounted at /
  elf.c / elf.h   ELF32 binary loader (PT_LOAD + USER paging)
tools/
  mkinitrd.c      Host tool to pack files into initrd.img
user/
  ulib.c / ulib.h User-space syscall wrappers
  crt0.asm        User program entry stub (_start -> main -> exit)
  user.ld         User program linker script (0x00804000)
  hello.c         Sample Ring 3 ELF32 program
Makefile          Build and QEMU targets
plan.md           Development roadmap
```

## Status

- Phase 1.1: Multiboot2 boot, linker script, VGA text output
- Phase 1.2: Port I/O, GDT, IDT, exception stubs, PIC remapping
- Phase 1.3: PIT timer (100 Hz) and PS/2 keyboard driver
- Phase 1.4: Minimal command shell (`help`, `clear`, `echo`, `uptime`)
- Phase 2.1: Multiboot2 memory detection and PMM bitmap allocator (`mem`)
- Phase 2.2: 32-bit paging (identity-mapped 4 MB) and page fault handler
- Phase 2.3: Kernel heap allocator (`kmalloc` / `kfree` with splitting and coalescing)
- Phase 3.1: Kernel threads and `context_switch`
- Phase 3.2: Preemptive round-robin scheduling on PIT ticks (`threads`)
- Phase 3.3: Spinlock and mutex primitives (`sync.c`)
- Phase 4.1: GDT Ring 3 segments and TSS (`ltr`)
- Phase 4.2: User stack mapping and `enter_usermode` (`iret` to Ring 3)
- Phase 4.3: `int 0x80` system call interface and `user/ulib.c`
- Phase 5.1: VFS layer (`vfs_node_t`, `fd 0/1/2`, routed syscalls)
- Phase 5.2: Initial ramdisk (`mkinitrd`, Multiboot2 module, `ls` and `cat`)
- Phase 5.3: ELF32 loader, user programs (`user/hello`), `ps` and `exec`
