/*
 * serial.c - Driver port série UART 16550
 *
 * Registres du UART à COM1 (0x3F8) :
 *   +0 (DLAB=0) : Data register (lecture/écriture)
 *   +1 (DLAB=0) : Interrupt Enable
 *   +0 (DLAB=1) : Divisor Latch Low (vitesse)
 *   +1 (DLAB=1) : Divisor Latch High
 *   +2 : FIFO Control
 *   +3 : Line Control (bits de données, parité, stop)
 *   +4 : Modem Control
 *   +5 : Line Status (données prêtes ? transmit buffer vide ?)
 */

#include "serial.h"
#include "idt.h"

// ============================================
// I/O ports
// ============================================
static inline void outb(unsigned short port, unsigned char val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline unsigned char inb(unsigned short port) {
    unsigned char ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Fonctions VGA externes
extern void putchar(char c);
extern void print(const char* str);
extern void print_colored(const char* str, unsigned char fg, unsigned char bg);

// ============================================
// Initialiser COM1
// ============================================
void serial_init(void) {
    outb(COM1_PORT + 1, 0x00);   // Désactiver les interrupts
    outb(COM1_PORT + 3, 0x80);   // Activer DLAB (pour configurer la vitesse)
    outb(COM1_PORT + 0, 0x01);   // Divisor low byte : 115200 baud
    outb(COM1_PORT + 1, 0x00);   // Divisor high byte
    outb(COM1_PORT + 3, 0x03);   // 8 bits, pas de parité, 1 stop bit (8N1)
    outb(COM1_PORT + 2, 0xC7);   // Activer FIFO, clear, 14-byte threshold
    outb(COM1_PORT + 4, 0x0B);   // IRQs activées, RTS/DSR set
}

// ============================================
// Vérifier si on peut envoyer
// ============================================
static int serial_transmit_empty(void) {
    return inb(COM1_PORT + 5) & 0x20;  // Bit 5 = Transmit Holding Register Empty
}

// ============================================
// Envoyer un caractère
// ============================================
void serial_putchar(char c) {
    while (!serial_transmit_empty());   // Attendre que le buffer soit libre
    outb(COM1_PORT, c);
}

// ============================================
// Envoyer une chaîne
// ============================================
void serial_puts(const char* str) {
    while (*str) {
        serial_putchar(*str);
        str++;
    }
}

// ============================================
// Vérifier si des données sont disponibles
// ============================================
static int serial_received(void) {
    return inb(COM1_PORT + 5) & 0x01;  // Bit 0 = Data Ready
}

// ============================================
// Lire un caractère (bloquant)
// ============================================
char serial_getchar(void) {
    while (!serial_received());   // Attendre des données
    return inb(COM1_PORT);
}

// ============================================
// Lire la réponse complète du bridge
// Affiche chaque caractère en temps réel (effet streaming)
// Le bridge termine par '\x04' (EOT = End Of Transmission)
// ============================================
void serial_read_response(void) {
    while (1) {
        char c = serial_getchar();

        if (c == '\x04') {
            // EOT = fin de la réponse
            break;
        }

        putchar(c);  // Afficher en temps réel sur VGA
    }
}
