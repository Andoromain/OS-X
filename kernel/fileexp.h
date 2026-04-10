/*
 * fileexp.h - Explorateur de fichiers (virtual filesystem browser)
 *
 * Affiche une fenêtre popup avec l'arborescence statique de l'OS.
 * Le système de fichiers est virtuel (pas de driver disque) :
 * il représente les fichiers sources réels de MyOS v0.4.
 *
 * Interactions :
 *   - Clic gauche sur une entrée  → sélectionne l'élément
 *   - Bouton X de la fenêtre      → ferme l'explorateur
 *   - Bouton "Files" de taskbar   → ouvre/ferme l'explorateur
 */

#ifndef FILEEXP_H
#define FILEEXP_H

#include "idt.h"

/* Dimensions et position de la fenêtre explorateur */
#define FILEEXP_X        8
#define FILEEXP_Y       18
#define FILEEXP_W      304
#define FILEEXP_HEIGHT 162

/* Bouton fermer */
#define FILEEXP_CLOSE_X  (FILEEXP_X + FILEEXP_W - 12)
#define FILEEXP_CLOSE_Y  (FILEEXP_Y + 2)
#define FILEEXP_CLOSE_W  9
#define FILEEXP_CLOSE_H  9

/* Zone de contenu cliquable */
#define FILEEXP_CONTENT_X  (FILEEXP_X + 4)
#define FILEEXP_CONTENT_Y  (FILEEXP_Y + 14)
#define FILEEXP_LINE_H     9

void fileexp_toggle(void);
void fileexp_hide(void);
int  fileexp_is_visible(void);
void fileexp_draw_if_visible(void);
void fileexp_on_click(int mx, int my);

#endif
