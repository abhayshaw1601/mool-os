# Toolchain
ASM = nasm
CC  = gcc
LD  = ld

# Flags
ASMFLAGS = -f elf32
CFLAGS   = -m32 -ffreestanding -nostdlib -fno-pie -fno-stack-protector -Wall -Wextra -Ikernel
LDFLAGS  = -m elf_i386 -T kernel/linker.ld

# Sources and objects
ASM_SRCS = boot/boot.asm kernel/isr.asm kernel/switch.asm kernel/usermode_asm.asm
C_SRCS   = kernel/kernel.c kernel/vga.c kernel/gdt.c kernel/tss.c kernel/idt.c kernel/pic.c kernel/timer.c kernel/keyboard.c kernel/string.c kernel/shell.c kernel/pmm.c kernel/paging.c kernel/heap.c kernel/thread.c kernel/sync.c kernel/usermode.c kernel/syscall.c kernel/vfs.c kernel/initrd.c kernel/elf.c
OBJS     = $(ASM_SRCS:.asm=.o) $(C_SRCS:.c=.o)

# Output targets
KERNEL = kernel.bin
INITRD = initrd.img
ISO    = mool.iso
MKINITRD = tools/mkinitrd

.PHONY: all run debug clean

all: $(ISO)

%.o: %.asm
	$(ASM) $(ASMFLAGS) $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJS) kernel/linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(MKINITRD): tools/mkinitrd.c
	$(CC) -Wall -Wextra -o $@ $<

user/crt0.o: user/crt0.asm
	$(ASM) $(ASMFLAGS) $< -o $@

user/ulib.o: user/ulib.c user/ulib.h
	$(CC) -m32 -ffreestanding -nostdlib -fno-pie -fno-stack-protector -Wall -Wextra -Iuser -c $< -o $@

user/hello.o: user/hello.c user/ulib.h
	$(CC) -m32 -ffreestanding -nostdlib -fno-pie -fno-stack-protector -Wall -Wextra -Iuser -c $< -o $@

user/hello: user/crt0.o user/ulib.o user/hello.o user/user.ld
	$(LD) -m elf_i386 -T user/user.ld -o $@ user/crt0.o user/ulib.o user/hello.o

$(INITRD): $(MKINITRD) initrd_root/hello.txt user/hello
	./$(MKINITRD) $(INITRD) initrd_root/hello.txt user/hello

$(ISO): $(KERNEL) $(INITRD) boot/grub.cfg
	mkdir -p isodir/boot/grub
	cp $(KERNEL) isodir/boot/$(KERNEL)
	cp $(INITRD) isodir/boot/$(INITRD)
	cp boot/grub.cfg isodir/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) isodir

run: $(ISO)
	qemu-system-i386 -cdrom $(ISO)

debug: $(ISO)
	qemu-system-i386 -cdrom $(ISO) -d int,cpu_reset -no-reboot

clean:
	rm -rf $(OBJS) user/crt0.o user/ulib.o user/hello.o user/hello $(KERNEL) $(INITRD) $(MKINITRD) $(ISO) isodir
