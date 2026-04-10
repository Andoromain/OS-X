/*
 * timer.c - PIT timer driver (IRQ0 -> INT 0x20)
 *
 * Compte les ticks à ~18.2 Hz pour mesurer l'uptime.
 */

#include "timer.h"

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* ============================================
 * Timer state
 * ============================================ */
static volatile uint32_t tick_count = 0;

/* ============================================
 * IRQ0 handler - appelé depuis isr.asm
 * ============================================ */
void timer_handler(void) {
    tick_count++;
    /* EOI au master PIC */
    outb(0x20, 0x20);
}

/* ============================================
 * Accesseurs
 * ============================================ */
uint32_t timer_get_ticks(void) {
    return tick_count;
}

uint32_t timer_get_seconds(void) {
    /* PIT défaut ≈ 18.2 Hz → on divise par 18 */
    return tick_count / 18;
}

/* ============================================
 * Initialisation
 * ============================================ */
extern void irq0_stub(void);

void timer_init(void) {
    /* Enregistrer le handler IRQ0 (INT 0x20) */
    idt_set_gate(0x20, (uint32_t)irq0_stub, 0x08, 0x8E);

    /* Démasquer IRQ0 sur le master PIC */
    uint8_t mask = inb(0x21);
    mask &= ~(1 << 0);
    outb(0x21, mask);
}
