/*
 * timer.h - PIT timer driver (IRQ0 -> INT 0x20)
 *
 * La fréquence par défaut du PIT est ~18.2 Hz (diviseur 65536).
 * Chaque tick ≈ 55 ms. uptime_secondes = ticks / 18.
 */

#ifndef TIMER_H
#define TIMER_H

#include "idt.h"

void     timer_init(void);
void     timer_handler(void);
uint32_t timer_get_ticks(void);
uint32_t timer_get_seconds(void);

#endif
