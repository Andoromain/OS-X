/*
 * idt.h - Interrupt Descriptor Table
 *
 * L'IDT est le mécanisme par lequel le CPU sait
 * quelle fonction appeler quand une interruption arrive.
 * Le clavier envoie IRQ1 → le PIC la mappe sur INT 0x21 → l'IDT pointe vers notre handler.
 */

#ifndef IDT_H
#define IDT_H

// ============================================
// Types
// ============================================
typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;

// Entrée dans l'IDT (8 octets chacune)
struct idt_entry {
    uint16_t base_low;      // Bits 0-15 de l'adresse du handler
    uint16_t selector;      // Sélecteur de segment code (0x08 = notre segment code GDT)
    uint8_t  always0;       // Toujours 0
    uint8_t  flags;         // Type + attributs (0x8E = interrupt gate, ring 0, present)
    uint16_t base_high;     // Bits 16-31 de l'adresse du handler
} __attribute__((packed));

// Pointeur vers l'IDT (chargé avec lidt)
struct idt_ptr {
    uint16_t limit;         // Taille de l'IDT - 1
    uint32_t base;          // Adresse de la première entrée
} __attribute__((packed));

// ============================================
// Constantes
// ============================================
#define IDT_ENTRIES 256

// ============================================
// Fonctions
// ============================================
void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);

#endif
