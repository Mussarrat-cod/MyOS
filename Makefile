# Makefile - builds a 32-bit x86 Multiboot kernel
CC      = gcc
AS      = nasm
LD      = ld

CFLAGS  = -m32 -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
          -O2 -Wall -Wextra -std=gnu11
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

OBJS    = boot.o kernel.o

all: kernel.bin

boot.o: boot.asm
	$(AS) -f elf32 $< -o $@

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel.bin: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) $(OBJS) -o $@

# Run with a window; kernel output also goes to this terminal via serial.
run: kernel.bin
	qemu-system-i386 -kernel kernel.bin -serial stdio

# Run with no window (works over plain terminals / WSL without a display).
# Exit QEMU with Ctrl+A then X.
run-nographic: kernel.bin
	qemu-system-i386 -kernel kernel.bin -nographic

# Optional: bootable ISO (needs grub-mkrescue, xorriso, mtools)
iso: kernel.bin
	mkdir -p isodir/boot/grub
	cp kernel.bin isodir/boot/kernel.bin
	printf 'menuentry "MyOS" {\n  multiboot /boot/kernel.bin\n}\n' > isodir/boot/grub/grub.cfg
	grub-mkrescue -o myos.iso isodir

clean:
	rm -rf *.o kernel.bin isodir myos.iso

.PHONY: all run run-nographic iso clean
