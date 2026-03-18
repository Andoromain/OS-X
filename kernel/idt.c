/*
 * idt.c - Implémentation de l'IDT + remappage du PIC
 *
 * Le PIC (Programmable Interrupt Controller) est le chip qui
 * reçoit les signaux hardware (clavier, timer, etc.) et les
 * convertit en interruptions pour le CPU.
 *
 * Par défaut, le PIC mappe IRQ0-7 sur INT 0x08-0x0F.
 * Problème : INT 0x08-0x0F sont déjà utilisées par les exceptions CPU !
 * Solution : on remappe les IRQs sur INT 0x20-0x2F.
 *
 * Après remappage :
 *   IRQ0 (timer)   → INT 0x20
 *   IRQ1 (clavier)  → INT 0x21  ← c'est celui qu'on veut !
 *   IRQ2-7          → INT 0x22-0x27
 *   IRQ8-15         → INT 0x28-0x2F
 */

#include "idt.h"

// ============================================
// I/O ports
// ============================================
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// ============================================
// IDT
// ============================================
static struct idt_entry idt[IDT_ENTRIES];
static struct idt_ptr   idtp;

// Définie en ASM - charge l'IDT dans le CPU
extern void idt_load(uint32_t);

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_low  = (base & 0xFFFF);
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].selector  = sel;
    idt[num].always0   = 0;
    idt[num].flags     = flags;
}

// ============================================
// PIC - Remappage
// ============================================
#define PIC1_CMD    0x20
#define PIC1_DATA   0x21
#define PIC2_CMD    0xA0
#define PIC2_DATA   0xA1

static void pic_remap(void) {
    // ICW1 : initialisation (cascade + ICW4 needed)
    outb(PIC1_CMD, 0x11);
    outb(PIC2_CMD, 0x11);

    // ICW2 : vecteur de base
    outb(PIC1_DATA, 0x20);   // IRQ 0-7  → INT 0x20-0x27
    outb(PIC2_DATA, 0x28);   // IRQ 8-15 → INT 0x28-0x2F

    // ICW3 : câblage maître/esclave
    outb(PIC1_DATA, 0x04);   // IRQ2 = esclave
    outb(PIC2_DATA, 0x02);   // Esclave ID = 2

    // ICW4 : mode 8086
    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);

    // Masquer TOUTES les IRQs par défaut
    // On les démasquera une par une quand on aura un handler
    // (sinon une IRQ sans handler = CPU fault = clignotement/crash)
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

// ============================================
// Initialisation
// ============================================
void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * IDT_ENTRIES) - 1;
    idtp.base  = (uint32_t)&idt;

    // Mettre à zéro toute l'IDT
    for (int i = 0; i < IDT_ENTRIES; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    // Remapper le PIC
    pic_remap();

    // Charger l'IDT
    idt_load((uint32_t)&idtp);
}
