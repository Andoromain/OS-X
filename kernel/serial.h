/*
 * serial.h - Driver port série (UART 16550)
 *
 * Le port série COM1 (0x3F8) est le canal de communication
 * entre notre OS et le monde extérieur (le bridge Python sur l'hôte).
 *
 * QEMU peut connecter le port série virtuel à un PTY Linux,
 * un fichier, ou un socket. On utilise ça pour parler à Ollama.
 *
 * Protocole avec le bridge :
 *   OS  → bridge : envoie la question terminée par '\n'
 *   bridge → OS  : envoie la réponse, terminée par '\x04' (EOT)
 */

#ifndef SERIAL_H
#define SERIAL_H

#define COM1_PORT 0x3F8

// Initialiser le port série COM1
void serial_init(void);

// Envoyer un caractère sur le port série
void serial_putchar(char c);

// Envoyer une chaîne sur le port série
void serial_puts(const char* str);

// Lire un caractère depuis le port série (bloquant)
char serial_getchar(void);

// Lire la réponse complète du bridge (jusqu'à EOT \x04)
// Affiche en temps réel sur l'écran VGA (streaming)
void serial_read_response(void);

#endif
