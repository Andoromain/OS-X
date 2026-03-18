/*
 * idt.c - IDT + PIC remappage + handlers par defaut
 *
 * Apres remappage :
 *   IRQ0 (timer)    -> INT 0x20
 *   IRQ1 (clavier)  -> INT 0x21
 *   IRQ2-7          -> INT 0x22-0x27
 *   IRQ8-15         -> INT 0x28-0x2F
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
    outb(PIC1_CMD, 0x11);
    outb(PIC2_CMD, 0x11);
    outb(PIC1_DATA, 0x20);
    outb(PIC2_DATA, 0x28);
    outb(PIC1_DATA, 0x04);
    outb(PIC2_DATA, 0x02);
    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

// ============================================
// Stubs ASM externes
// ============================================
extern void exception_halt_stub(void);
extern void default_irq_master_stub(void);
extern void default_irq_slave_stub(void);

// ============================================
// Initialisation
// ============================================
void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * IDT_ENTRIES) - 1;
    idtp.base  = (uint32_t)&idt;

    // Mettre a zero toute l'IDT
    for (int i = 0; i < IDT_ENTRIES; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    // Installer handlers par defaut pour les exceptions CPU (INT 0-31)
    // Empeche les triple faults -> halte au lieu de reboot
    for (int i = 0; i < 32; i++) {
        idt_set_gate(i, (uint32_t)exception_halt_stub, 0x08, 0x8E);
    }

    // Installer handlers par defaut pour les IRQs (INT 0x20-0x2F)
    // Envoie EOI et retourne proprement
    for (int i = 0x20; i <= 0x27; i++) {
        idt_set_gate(i, (uint32_t)default_irq_master_stub, 0x08, 0x8E);
    }
    for (int i = 0x28; i <= 0x2F; i++) {
        idt_set_gate(i, (uint32_t)default_irq_slave_stub, 0x08, 0x8E);
    }

    // Remapper le PIC
    pic_remap();

    // Charger l'IDT
    idt_load((uint32_t)&idtp);
}
