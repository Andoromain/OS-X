/*
 * mouse.h - PS/2 mouse driver
 *
 * The PS/2 mouse communicates via the same controller as the keyboard:
 *   - Port 0x60: data
 *   - Port 0x64: status/commands
 *   - IRQ12 -> INT 0x2C (after PIC remap)
 *
 * Mouse sends 3-byte packets:
 *   Byte 0: flags (buttons, sign bits, overflow)
 *   Byte 1: X movement (signed)
 *   Byte 2: Y movement (signed)
 */

#ifndef MOUSE_H
#define MOUSE_H

#include "idt.h"

void mouse_init(void);
void mouse_handler(void);

int mouse_get_x(void);
int mouse_get_y(void);
int mouse_get_buttons(void);
int mouse_has_moved(void);

#endif
