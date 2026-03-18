/*
 * keyboard.c - Driver clavier PS/2
 *
 * Fonctionnement :
 * 1. Une touche est pressée → le contrôleur clavier met un scancode sur le port 0x60
 * 2. Le PIC envoie IRQ1 → CPU reçoit INT 0x21
 * 3. Notre handler lit le scancode, le traduit en ASCII
 * 4. Le caractère est stocké dans un buffer circulaire
 * 5. keyboard_getchar() lit depuis ce buffer
 */

#include "keyboard.h"
#include "idt.h"

// ============================================
// I/O ports (même fonctions que dans idt.c)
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
// Déclarations externes
// ============================================
extern void putchar(char c);
extern void print(const char* str);

// ============================================
// Table de traduction scancode → ASCII
// Scancode Set 1 (le standard pour PS/2)
// Index = scancode, valeur = caractère ASCII
// ============================================
static const char scancode_to_ascii[128] = {
    0,   27,  '1', '2', '3', '4', '5', '6',  // 0x00-0x07
    '7', '8', '9', '0', '-', '=', '\b', '\t', // 0x08-0x0F
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',  // 0x10-0x17
    'o', 'p', '[', ']', '\n', 0,   'a', 's',  // 0x18-0x1F  (0x1C = Enter, 0x1D = LCtrl)
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',  // 0x20-0x27
    '\'', '`', 0,  '\\', 'z', 'x', 'c', 'v', // 0x28-0x2F  (0x2A = LShift)
    'b', 'n', 'm', ',', '.', '/', 0,   '*',   // 0x30-0x37  (0x36 = RShift)
    0,   ' ', 0,   0,   0,   0,   0,   0,     // 0x38-0x3F  (0x38 = LAlt, 0x39 = Space)
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x40-0x47  (F1-F8, pas utilisées)
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x48-0x4F
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x50-0x57
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x58-0x5F
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x60-0x67
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x68-0x6F
    0,   0,   0,   0,   0,   0,   0,   0,     // 0x70-0x77
    0,   0,   0,   0,   0,   0,   0,   0      // 0x78-0x7F
};

// Table Shift (majuscules + symboles)
static const char scancode_to_ascii_shift[128] = {
    0,   27,  '!', '@', '#', '$', '%', '^',
    '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
    'O', 'P', '{', '}', '\n', 0,   'A', 'S',
    'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',
    '"', '~', 0,   '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M', '<', '>', '?', 0,   '*',
    0,   ' ', 0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0
};

// ============================================
// Buffer circulaire pour stocker les caractères
// ============================================
#define KEY_BUFFER_SIZE 256

static char key_buffer[KEY_BUFFER_SIZE];
static int  buffer_head = 0;   // Position d'écriture
static int  buffer_tail = 0;   // Position de lecture

// État des touches modificatrices
static int shift_pressed = 0;

// ============================================
// Écrire un caractère dans le buffer
// ============================================
static void buffer_put(char c) {
    int next = (buffer_head + 1) % KEY_BUFFER_SIZE;
    if (next != buffer_tail) {   // Buffer pas plein
        key_buffer[buffer_head] = c;
        buffer_head = next;
    }
}

// ============================================
// Lire un caractère depuis le buffer (non-bloquant)
// Retourne 0 si vide
// ============================================
static char buffer_get(void) {
    if (buffer_head == buffer_tail) return 0;  // Buffer vide
    char c = key_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % KEY_BUFFER_SIZE;
    return c;
}

// ============================================
// Handler d'interruption clavier
// Appelé par irq1_stub (isr.asm) à chaque appui/relâchement
// ============================================
void keyboard_handler(void) {
    uint8_t scancode = inb(KEYBOARD_DATA_PORT);

    // Bit 7 = 1 → touche relâchée (key up)
    if (scancode & 0x80) {
        // Key release
        uint8_t released = scancode & 0x7F;
        if (released == 0x2A || released == 0x36) {  // LShift ou RShift
            shift_pressed = 0;
        }
    } else {
        // Key press
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = 1;
            goto done;
        }

        char c;
        if (shift_pressed) {
            c = scancode_to_ascii_shift[scancode];
        } else {
            c = scancode_to_ascii[scancode];
        }

        if (c != 0) {
            buffer_put(c);
        }
    }

done:
    // Envoyer EOI (End Of Interrupt) au PIC
    // Sans ça, le PIC ne nous enverra plus d'interruptions !
    outb(0x20, 0x20);
}

// ============================================
// Lire un caractère (bloquant - attend qu'une touche soit pressée)
// ============================================
char keyboard_getchar(void) {
    char c = 0;
    while (c == 0) {
        c = buffer_get();
        if (c == 0) {
            __asm__ __volatile__("hlt");
        }
    }
    return c;
}

// ============================================
// Lire un caractère (non-bloquant - retourne 0 si rien)
// ============================================
char keyboard_trygetchar(void) {
    return buffer_get();
}

// ============================================
// Lire une ligne (avec echo et backspace)
// ============================================
void keyboard_readline(char* buffer, int max_len) {
    int pos = 0;

    while (pos < max_len - 1) {
        char c = keyboard_getchar();

        if (c == '\n') {
            // Enter : terminer la ligne
            buffer[pos] = '\0';
            putchar('\n');
            return;
        } else if (c == '\b') {
            // Backspace : effacer le dernier caractère
            if (pos > 0) {
                pos--;
                // Effacer visuellement : reculer, espace, reculer
                putchar('\b');
                putchar(' ');
                putchar('\b');
            }
        } else {
            // Caractère normal : stocker + afficher
            buffer[pos++] = c;
            putchar(c);  // Echo
        }
    }

    buffer[pos] = '\0';
}

// ============================================
// Initialisation du driver clavier
// ============================================
extern void irq1_stub(void);

void keyboard_init(void) {
    // Enregistrer notre handler pour INT 0x21 (IRQ1 après remappage)
    idt_set_gate(0x21, (uint32_t)irq1_stub, 0x08, 0x8E);

    // Démasquer IRQ1 dans le PIC (activer le clavier)
    uint8_t mask = inb(0x21);
    mask &= ~(1 << 1);    // Clear bit 1 = activer IRQ1
    outb(0x21, mask);
}
