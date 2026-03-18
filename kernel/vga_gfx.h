/*
 * vga_gfx.h - VGA Mode 13h graphics (320x200, 256 colors)
 *
 * Uses a backbuffer in RAM, flipped to VGA framebuffer at 0xA0000.
 */

#ifndef VGA_GFX_H
#define VGA_GFX_H

#include "idt.h"

#define SCREEN_W 320
#define SCREEN_H 200
#define FB_SIZE  (SCREEN_W * SCREEN_H)

/* Default VGA palette indices */
#define COL_BLACK       0
#define COL_BLUE        1
#define COL_GREEN       2
#define COL_CYAN        3
#define COL_RED         4
#define COL_MAGENTA     5
#define COL_BROWN       6
#define COL_LGRAY       7
#define COL_DGRAY       8
#define COL_LBLUE       9
#define COL_LGREEN     10
#define COL_LCYAN      11
#define COL_LRED       12
#define COL_LMAGENTA   13
#define COL_YELLOW     14
#define COL_WHITE      15

/* Custom palette slots (set during init) */
#define COL_DESKTOP    40
#define COL_TITLEBAR   41
#define COL_WINBG      42
#define COL_TASKBAR    43
#define COL_SHADOW     44
#define COL_HIGHLIGHT  45
#define COL_ACCENT     46
#define COL_TERMBG     47

void gfx_init(void);
void gfx_clear(uint8_t color);
void gfx_pixel(int x, int y, uint8_t color);
void gfx_rect(int x, int y, int w, int h, uint8_t color);
void gfx_hline(int x, int y, int w, uint8_t color);
void gfx_vline(int x, int y, int h, uint8_t color);
void gfx_rect_outline(int x, int y, int w, int h, uint8_t color);
void gfx_putchar(int x, int y, char c, uint8_t fg, uint8_t bg);
void gfx_print(int x, int y, const char *str, uint8_t fg, uint8_t bg);
void gfx_flip(void);

#endif
