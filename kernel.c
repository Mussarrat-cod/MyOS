/* kernel.c - Day 1: boot, console output (VGA + serial), kprintf, panic */
#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>

/* ---------- port I/O (talking to hardware) ---------- */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* ---------- serial port (COM1) ---------- */
#define COM1 0x3F8

static void serial_init(void) {
    outb(COM1 + 1, 0x00);   /* disable serial interrupts */
    outb(COM1 + 3, 0x80);   /* enable DLAB to set baud rate */
    outb(COM1 + 0, 0x03);   /* divisor low byte: 38400 baud */
    outb(COM1 + 1, 0x00);   /* divisor high byte */
    outb(COM1 + 3, 0x03);   /* 8 bits, no parity, one stop bit */
    outb(COM1 + 2, 0xC7);   /* enable FIFO */
    outb(COM1 + 4, 0x0B);   /* RTS/DSR set */
}

static void serial_putc(char c) {
    while ((inb(COM1 + 5) & 0x20) == 0) { }   /* wait until transmit buffer is empty */
    outb(COM1, (uint8_t)c);
}

/* ---------- VGA text mode (80x25) ---------- */
#define VGA_MEM    ((volatile uint16_t *)0xB8000)
#define VGA_COLS   80
#define VGA_ROWS   25
#define VGA_COLOR  0x0F          /* white on black */

static size_t vga_row = 0, vga_col = 0;

static void vga_clear(void) {
    for (size_t i = 0; i < VGA_COLS * VGA_ROWS; i++)
        VGA_MEM[i] = (uint16_t)(VGA_COLOR << 8) | ' ';
    vga_row = vga_col = 0;
}

static void vga_scroll(void) {
    for (size_t r = 1; r < VGA_ROWS; r++)
        for (size_t c = 0; c < VGA_COLS; c++)
            VGA_MEM[(r - 1) * VGA_COLS + c] = VGA_MEM[r * VGA_COLS + c];
    for (size_t c = 0; c < VGA_COLS; c++)
        VGA_MEM[(VGA_ROWS - 1) * VGA_COLS + c] = (uint16_t)(VGA_COLOR << 8) | ' ';
    vga_row = VGA_ROWS - 1;
}

static void vga_putc(char c) {
    if (c == '\n') {
        vga_col = 0;
        if (++vga_row == VGA_ROWS) vga_scroll();
        return;
    }
    VGA_MEM[vga_row * VGA_COLS + vga_col] = (uint16_t)(VGA_COLOR << 8) | (uint8_t)c;
    if (++vga_col == VGA_COLS) {
        vga_col = 0;
        if (++vga_row == VGA_ROWS) vga_scroll();
    }
}

/* ---------- console: every character goes to both screen and serial ---------- */
static void kputc(char c) {
    vga_putc(c);
    if (c == '\n') serial_putc('\r');
    serial_putc(c);
}

static void kputs(const char *s) {
    while (*s) kputc(*s++);
}

static void print_uint(uint32_t v, uint32_t base) {
    static const char digits[] = "0123456789abcdef";
    char buf[32];
    int i = 0;
    if (v == 0) { kputc('0'); return; }
    while (v) { buf[i++] = digits[v % base]; v /= base; }
    while (i--) kputc(buf[i]);
}

/* Minimal printf: supports %s %c %d %u %x %% */
void kprintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    for (; *fmt; fmt++) {
        if (*fmt != '%') { kputc(*fmt); continue; }
        switch (*++fmt) {
        case 's': { const char *s = va_arg(ap, const char *); kputs(s ? s : "(null)"); break; }
        case 'c': kputc((char)va_arg(ap, int)); break;
        case 'd': {
            int v = va_arg(ap, int);
            if (v < 0) { kputc('-'); print_uint((uint32_t)(-v), 10); }
            else print_uint((uint32_t)v, 10);
            break;
        }
        case 'u': print_uint(va_arg(ap, uint32_t), 10); break;
        case 'x': kputs("0x"); print_uint(va_arg(ap, uint32_t), 16); break;
        case '%': kputc('%'); break;
        default:  kputc('%'); kputc(*fmt); break;
        }
    }
    va_end(ap);
}

/* ---------- kernel panic ---------- */
__attribute__((noreturn))
void kpanic(const char *msg) {
    kprintf("\n*** KERNEL PANIC: %s ***\nSystem halted.\n", msg);
    for (;;) __asm__ volatile ("cli; hlt");
}

/* ---------- Multiboot info (only the fields we use) ---------- */
struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;   /* KiB of memory below 1 MiB */
    uint32_t mem_upper;   /* KiB of memory above 1 MiB */
};

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

/* ---------- kernel entry (called from boot.asm) ---------- */
void kmain(uint32_t magic, struct multiboot_info *mbi) {
    serial_init();
    vga_clear();

    kprintf("Hello from my OS!\n");
    kprintf("Day 1: boot, console output, panic.\n\n");

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
        kpanic("not booted by a Multiboot-compliant loader");

    if (mbi->flags & 1)
        kprintf("Memory: %u KiB lower, %u KiB upper\n", mbi->mem_lower, mbi->mem_upper);

    kprintf("printf test: %d %u %x %c %s\n", -42, 42u, 0xBEEFu, 'k', "ok");

    /* Uncomment to test the panic path: */
    /* kpanic("test panic"); */

    kprintf("\nBoot complete. Halting.\n");
    for (;;) __asm__ volatile ("hlt");
}
