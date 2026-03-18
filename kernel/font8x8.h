/*
 * font8x8.h - 8x8 bitmap font for graphical mode
 *
 * Covers printable ASCII (32-126).
 * Each character is 8 bytes (one per row).
 * Bit 0 = leftmost pixel, bit 7 = rightmost pixel.
 */

#ifndef FONT8X8_H
#define FONT8X8_H

#include "idt.h"

#define FONT_FIRST_CHAR 32
#define FONT_LAST_CHAR  126
#define FONT_CHAR_COUNT (FONT_LAST_CHAR - FONT_FIRST_CHAR + 1)
#define FONT_CHAR_W     8
#define FONT_CHAR_H     8

extern const uint8_t font8x8_basic[FONT_CHAR_COUNT][8];

#endif
