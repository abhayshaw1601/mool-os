#ifndef VGA_H
#define VGA_H

#include <stdint.h>

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((uint16_t*)0xB8000)

/* Default monochrome color: light grey text (7) on black background (0) */
#define VGA_COLOR_DEFAULT 0x07

void vga_clear(void);
void vga_putchar(char c);
void vga_puts(const char* str);

#endif
