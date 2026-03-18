/*
 * vga_gfx.c - VGA Mode 13h graphics primitives
 *
 * Draws to a backbuffer, then copies to 0xA0000 on flip.
 * Mode 13h: 320x200 pixels, 256 colors, linear framebuffer.
 */

#include "vga_gfx.h"
#include "font8x8.h"

/* VGA framebuffer in video memory */
static uint8_t * const vga_fb = (uint8_t *)0xA0000;

/* Double buffer in RAM */
static uint8_t backbuf[FB_SIZE];

/* ============================================
 * I/O ports
 * ============================================ */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* ============================================
 * VGA palette programming (DAC uses 6-bit values 0-63)
 * ============================================ */
static void set_palette(uint8_t index, uint8_t r, uint8_t g, uint8_t b) {
    outb(0x3C8, index);
    outb(0x3C9, r);
    outb(0x3C9, g);
    outb(0x3C9, b);
}

static void setup_custom_palette(void) {
    set_palette(COL_DESKTOP,   8, 16, 42);  /* Deep blue desktop  */
    set_palette(COL_TITLEBAR,  6, 12, 36);  /* Darker title bar   */
    set_palette(COL_WINBG,    58, 58, 58);  /* Off-white window   */
    set_palette(COL_TASKBAR,  48, 48, 50);  /* Medium gray bar    */
    set_palette(COL_SHADOW,   24, 24, 26);  /* Dark shadow        */
    set_palette(COL_HIGHLIGHT,56, 56, 58);  /* Light highlight    */
    set_palette(COL_ACCENT,   16, 44, 16);  /* Green accent       */
    set_palette(COL_TERMBG,    2,  2,  4);  /* Near-black term bg */
}

/* ============================================
 * Initialization
 * ============================================ */
void gfx_init(void) {
    setup_custom_palette();
    gfx_clear(COL_DESKTOP);
    gfx_flip();
}

/* ============================================
 * Drawing primitives
 * ============================================ */
void gfx_clear(uint8_t color) {
    for (int i = 0; i < FB_SIZE; i++) {
        backbuf[i] = color;
    }
}

void gfx_pixel(int x, int y, uint8_t color) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        backbuf[y * SCREEN_W + x] = color;
    }
}

void gfx_rect(int x, int y, int w, int h, uint8_t color) {
    for (int row = y; row < y + h; row++) {
        if (row < 0 || row >= SCREEN_H) continue;
        for (int col = x; col < x + w; col++) {
            if (col >= 0 && col < SCREEN_W) {
                backbuf[row * SCREEN_W + col] = color;
            }
        }
    }
}

void gfx_hline(int x, int y, int w, uint8_t color) {
    if (y < 0 || y >= SCREEN_H) return;
    for (int i = x; i < x + w; i++) {
        if (i >= 0 && i < SCREEN_W) {
            backbuf[y * SCREEN_W + i] = color;
        }
    }
}

void gfx_vline(int x, int y, int h, uint8_t color) {
    if (x < 0 || x >= SCREEN_W) return;
    for (int i = y; i < y + h; i++) {
        if (i >= 0 && i < SCREEN_H) {
            backbuf[i * SCREEN_W + x] = color;
        }
    }
}

void gfx_rect_outline(int x, int y, int w, int h, uint8_t color) {
    gfx_hline(x, y, w, color);
    gfx_hline(x, y + h - 1, w, color);
    gfx_vline(x, y, h, color);
    gfx_vline(x + w - 1, y, h, color);
}

/* ============================================
 * Text rendering with bitmap font
 * ============================================ */
void gfx_putchar(int x, int y, char c, uint8_t fg, uint8_t bg) {
    uint8_t ch = (uint8_t)c;

    if (ch < FONT_FIRST_CHAR || ch > FONT_LAST_CHAR) {
        ch = ' ';
    }

    const uint8_t *glyph = font8x8_basic[ch - FONT_FIRST_CHAR];

    for (int row = 0; row < FONT_CHAR_H; row++) {
        int py = y + row;
        if (py < 0 || py >= SCREEN_H) continue;

        uint8_t bits = glyph[row];
        for (int col = 0; col < FONT_CHAR_W; col++) {
            int px = x + col;
            if (px < 0 || px >= SCREEN_W) continue;

            uint8_t color = (bits & (1 << (FONT_CHAR_W - 1 - col))) ? fg : bg;
            backbuf[py * SCREEN_W + px] = color;
        }
    }
}

void gfx_print(int x, int y, const char *str, uint8_t fg, uint8_t bg) {
    while (*str) {
        gfx_putchar(x, y, *str, fg, bg);
        x += FONT_CHAR_W;
        str++;
    }
}

/* ============================================
 * Flip backbuffer to VGA framebuffer
 * Uses rep movsl for fast 32-bit copy.
 * ============================================ */
void gfx_flip(void) {
    const void *src = backbuf;
    void *dst = vga_fb;
    int count = FB_SIZE / 4;

    __asm__ __volatile__(
        "rep movsl"
        : "+D"(dst), "+S"(src), "+c"(count)
        :
        : "memory"
    );
}
