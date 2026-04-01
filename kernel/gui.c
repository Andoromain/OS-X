/*
 * gui.c - Desktop GUI rendering
 *
 * Draws desktop background, window frame, terminal content,
 * taskbar, and mouse cursor onto the backbuffer, then flips.
 */

#include "gui.h"
#include "vga_gfx.h"
#include "mouse.h"
#include "font8x8.h"
#include "sysmon.h"
#include "fileexp.h"

/* ============================================
 * External: terminal buffer (owned by kernel.c)
 * ============================================ */
extern char     term_chars[TERM_ROWS][TERM_COLS];
extern uint8_t  term_colors[TERM_ROWS][TERM_COLS];
extern int      term_cx;
extern int      term_cy;

/* ============================================
 * Mouse cursor bitmap (0=transparent, 1=black, 2=white)
 * ============================================ */
static const uint8_t cursor_bmp[CURSOR_H][CURSOR_W] = {
    {2,1,0,0,0,0,0,0},
    {2,2,1,0,0,0,0,0},
    {2,2,2,1,0,0,0,0},
    {2,2,2,2,1,0,0,0},
    {2,2,2,2,2,1,0,0},
    {2,2,2,2,2,2,1,0},
    {2,2,2,2,2,2,2,1},
    {2,2,2,2,2,1,1,1},
    {2,2,1,2,2,1,0,0},
    {2,1,0,1,2,2,1,0},
    {1,0,0,0,1,2,1,0},
    {0,0,0,0,0,1,1,0},
};

/* ============================================
 * Draw desktop background
 * ============================================ */
static void draw_desktop(void) {
    gfx_clear(COL_DESKTOP);
}

/* ============================================
 * Draw window frame with title bar
 * ============================================ */
static void draw_window(void) {
    /* Shadow */
    gfx_rect(WIN_X + 2, WIN_Y + 2, WIN_W, WIN_H, COL_SHADOW);

    /* Window background */
    gfx_rect(WIN_X, WIN_Y, WIN_W, WIN_H, COL_WINBG);

    /* Window border */
    gfx_rect_outline(WIN_X, WIN_Y, WIN_W, WIN_H, COL_DGRAY);

    /* Title bar */
    gfx_rect(WIN_X + 1, WIN_Y + 1, WIN_W - 2, TITLEBAR_H, COL_TITLEBAR);

    /* Title text */
    gfx_print(WIN_X + 4, WIN_Y + 2, "MyOS Terminal", COL_WHITE, COL_TITLEBAR);

    /* Close button */
    int bx = WIN_X + WIN_W - 12;
    int by = WIN_Y + 2;
    gfx_rect(bx, by, 9, 9, COL_RED);
    gfx_putchar(bx + 1, by + 1, 'x', COL_WHITE, COL_RED);

    /* Terminal background (content area) */
    gfx_rect(TERM_X, TERM_Y, TERM_PX_W, TERM_PX_H, COL_TERMBG);
}

/* ============================================
 * Draw terminal content from the virtual terminal buffer
 * ============================================ */
static void draw_terminal(void) {
    for (int row = 0; row < TERM_ROWS; row++) {
        for (int col = 0; col < TERM_COLS; col++) {
            int px = TERM_X + col * FONT_CHAR_W;
            int py = TERM_Y + row * FONT_CHAR_H;

            char c = term_chars[row][col];
            uint8_t color = term_colors[row][col];
            uint8_t fg = color & 0x0F;
            uint8_t bg = (color >> 4) & 0x0F;

            /* Map VGA text colors to our palette */
            if (bg == COL_BLACK) bg = COL_TERMBG;

            if (c == 0) c = ' ';
            gfx_putchar(px, py, c, fg, bg);
        }
    }

    /* Draw text cursor (blinking block) */
    if (term_cx < TERM_COLS && term_cy < TERM_ROWS) {
        int cx_px = TERM_X + term_cx * FONT_CHAR_W;
        int cy_px = TERM_Y + term_cy * FONT_CHAR_H;
        gfx_rect(cx_px, cy_px, FONT_CHAR_W, FONT_CHAR_H, COL_LGRAY);
    }
}

/* ============================================
 * Draw taskbar
 * ============================================ */
static void draw_taskbar(void) {
    /* Taskbar background */
    gfx_rect(0, TASKBAR_Y, SCREEN_W, TASKBAR_H, COL_TASKBAR);
    gfx_hline(0, TASKBAR_Y, SCREEN_W, COL_HIGHLIGHT);

    /* Start button (System Monitor) */
    gfx_rect(2, TASKBAR_Y + 2, 40, TASKBAR_H - 4, COL_TITLEBAR);
    gfx_print(5, TASKBAR_Y + 3, "MyOS", COL_WHITE, COL_TITLEBAR);

    /* Files button (Explorateur) */
    gfx_rect(FILES_BTN_X, TASKBAR_Y + 2, FILES_BTN_W, TASKBAR_H - 4, COL_TITLEBAR);
    gfx_print(FILES_BTN_X + 3, TASKBAR_Y + 3, "Files", COL_WHITE, COL_TITLEBAR);

    /* Status text */
    gfx_print(SCREEN_W - 56, TASKBAR_Y + 3, "v0.4", COL_WHITE, COL_TASKBAR);
}

/* ============================================
 * Draw mouse cursor
 * ============================================ */
static void draw_mouse(void) {
    int mx = mouse_get_x();
    int my = mouse_get_y();

    for (int row = 0; row < CURSOR_H; row++) {
        for (int col = 0; col < CURSOR_W; col++) {
            uint8_t val = cursor_bmp[row][col];
            if (val == 0) continue;  /* Transparent */
            uint8_t color = (val == 1) ? COL_BLACK : COL_WHITE;
            gfx_pixel(mx + col, my + row, color);
        }
    }
}

/* ============================================
 * Public functions
 * ============================================ */
void gui_init(void) {
    gfx_init();
}

void gui_refresh(void) {
    draw_desktop();
    draw_window();
    draw_terminal();
    draw_taskbar();
    sysmon_draw_if_visible();
    fileexp_draw_if_visible();
    draw_mouse();
    gfx_flip();
}

int gui_get_term_cols(void) { return TERM_COLS; }
int gui_get_term_rows(void) { return TERM_ROWS; }
