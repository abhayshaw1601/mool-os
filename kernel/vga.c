#include "vga.h"
#include "sync.h"

static spinlock_t vga_lock = {0, 0};

static uint16_t* const vga_buffer = VGA_MEMORY;
static uint8_t cursor_row = 0;
static uint8_t cursor_col = 0;
static uint8_t text_color = VGA_COLOR_DEFAULT;

/* Pack an ASCII character and attribute byte into a 16-bit VGA entry */
static uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)(unsigned char)c | ((uint16_t)color << 8);
}

/* Scroll the screen up by one line when we pass the bottom row */
static void vga_scroll(void) {
    /* Shift rows 1..24 up to rows 0..23 */
    for (int row = 1; row < VGA_HEIGHT; row++) {
        for (int col = 0; col < VGA_WIDTH; col++) {
            vga_buffer[(row - 1) * VGA_WIDTH + col] = vga_buffer[row * VGA_WIDTH + col];
        }
    }

    /* Clear the last row */
    uint16_t blank = vga_entry(' ', text_color);
    for (int col = 0; col < VGA_WIDTH; col++) {
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = blank;
    }

    cursor_row = VGA_HEIGHT - 1;
}

void vga_clear(void) {
    spinlock_acquire(&vga_lock);
    uint16_t blank = vga_entry(' ', text_color);
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = blank;
    }
    cursor_row = 0;
    cursor_col = 0;
    spinlock_release(&vga_lock);
}

void vga_putchar(char c) {
    spinlock_acquire(&vga_lock);
    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
    } else if (c == '\r') {
        cursor_col = 0;
    } else if (c == '\b') {
        if (cursor_col > 0) {
            cursor_col--;
        } else if (cursor_row > 0) {
            cursor_row--;
            cursor_col = VGA_WIDTH - 1;
        }
        vga_buffer[cursor_row * VGA_WIDTH + cursor_col] = vga_entry(' ', text_color);
    } else {
        vga_buffer[cursor_row * VGA_WIDTH + cursor_col] = vga_entry(c, text_color);
        cursor_col++;
        if (cursor_col >= VGA_WIDTH) {
            cursor_col = 0;
            cursor_row++;
        }
    }

    if (cursor_row >= VGA_HEIGHT) {
        vga_scroll();
    }
    spinlock_release(&vga_lock);
}

void vga_puts(const char* str) {
    for (int i = 0; str[i] != '\0'; i++) {
        vga_putchar(str[i]);
    }
}
