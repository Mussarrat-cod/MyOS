/* linker.ld - places the kernel at 1 MiB, the conventional load address */
ENTRY(_start)

SECTIONS
{
    . = 1M;

    /* The Multiboot header must be within the first 8 KiB, so it goes first. */
    .text : ALIGN(4K)
    {
        *(.multiboot)
        *(.text)
    }

    .rodata : ALIGN(4K)
    {
        *(.rodata*)
    }

    .data : ALIGN(4K)
    {
        *(.data)
    }

    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }
}
