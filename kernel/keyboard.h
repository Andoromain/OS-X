/*
 * keyboard.h - Driver clavier PS/2
 *
 * Le clavier PS/2 communique via :
 *   - Port 0x60 : data (scancode de la touche)
 *   - Port 0x64 : status/commandes
 *   - IRQ1 → INT 0x21 (après remappage PIC)
 *
 * Quand une touche est pressée, le contrôleur clavier envoie
 * un "scancode" (pas un caractère ASCII !). On doit le traduire.
 */

#ifndef KEYBOARD_H
#define KEYBOARD_H

#define KEYBOARD_DATA_PORT   0x60
#define KEYBOARD_STATUS_PORT 0x64

// Initialiser le driver clavier (enregistre le handler dans l'IDT)
void keyboard_init(void);

// Handler appelé à chaque interruption clavier
void keyboard_handler(void);

// Lire un caractère du buffer clavier (bloquant)
char keyboard_getchar(void);

// Lire une ligne complète (jusqu'à Enter)
void keyboard_readline(char* buffer, int max_len);

// Lire un caractère sans bloquer (retourne 0 si rien)
char keyboard_trygetchar(void);

#endif
