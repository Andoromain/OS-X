/*
 * gui.h - Desktop GUI rendering
 *
 * Renders a complete desktop: blue background, window with terminal,
 * taskbar, and mouse cursor.
 */

#ifndef GUI_H
#define GUI_H

#include "idt.h"

/* Window layout */
#define WIN_X         4
#define WIN_Y         2
#define WIN_W       312
#define WIN_H       180

/* Title bar */
#define TITLEBAR_H   12

/* Terminal content area (inside window, below title bar) */
#define TERM_X       (WIN_X + 2)
#define TERM_Y       (WIN_Y + TITLEBAR_H + 2)
#define TERM_PX_W    (WIN_W - 4)
#define TERM_PX_H    (WIN_H - TITLEBAR_H - 4)
#define TERM_COLS    (TERM_PX_W / 8)
#define TERM_ROWS    (TERM_PX_H / 8)

/* Taskbar */
#define TASKBAR_Y    186
#define TASKBAR_H    14

/* Mouse cursor size */
#define CURSOR_W     8
#define CURSOR_H    12

/* Close button hit region */
#define CLOSE_BTN_X  (WIN_X + WIN_W - 12)
#define CLOSE_BTN_Y  (WIN_Y + 2)
#define CLOSE_BTN_W  9
#define CLOSE_BTN_H  9

/* Start button hit region */
#define START_BTN_X  2
#define START_BTN_Y  (TASKBAR_Y + 2)
#define START_BTN_W  40
#define START_BTN_H  (TASKBAR_H - 4)

/* Files button hit region (à droite du bouton Start) */
#define FILES_BTN_X  46
#define FILES_BTN_Y  (TASKBAR_Y + 2)
#define FILES_BTN_W  38
#define FILES_BTN_H  (TASKBAR_H - 4)

void gui_init(void);
void gui_refresh(void);

/* Called by kernel to get terminal dimensions */
int gui_get_term_cols(void);
int gui_get_term_rows(void);

#endif
