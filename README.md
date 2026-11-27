# MyOS - Day 1 starter

A minimal 32-bit x86 kernel that boots under QEMU, prints to the screen (VGA)
and serial port, and has `kprintf` and a kernel panic path.

## Build and run (Ubuntu / WSL)

    make
    make run-nographic      # no window needed; exit with Ctrl+A then X
    make run                # with a window (needs WSLg or a display)

Expected output (memory numbers will vary):

    Hello from my OS!
    Day 1: boot, console output, panic.

    Memory: 639 KiB lower, 129920 KiB upper
    printf test: -42 42 0xbeef k ok

    Boot complete. Halting.

## Files

| File | Purpose |
|---|---|
| `boot.asm` | Multiboot header, stack setup, jumps into C |
| `linker.ld` | Places the kernel at 1 MiB |
| `kernel.c` | Serial and VGA drivers, `kprintf`, `kpanic`, `kmain` |
| `Makefile` | Build and run targets |

## Next steps (Day 2)

Exception handlers (IDT), interrupt controller setup, and a timer tick.

## Research journal

Keep dated notes in `JOURNAL.md`: what you tried, what broke, how you fixed it.
