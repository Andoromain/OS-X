/*
 * sysmon.h - System Monitor popup window
 *
 * Fenêtre popup affichant l'état du système :
 * version OS, CPU, VGA, mémoire, uptime, drivers.
 * Activée/désactivée par le bouton "MyOS" de la taskbar.
 */

#ifndef SYSMON_H
#define SYSMON_H

#include "idt.h"

/* Dimensions et position de la fenêtre */
#define SYSMON_X       20
#define SYSMON_Y       35
#define SYSMON_W      280
#define SYSMON_HEIGHT 120

/* Bouton fermer du sysmon */
#define SYSMON_CLOSE_X  (SYSMON_X + SYSMON_W - 12)
#define SYSMON_CLOSE_Y  (SYSMON_Y + 2)
#define SYSMON_CLOSE_W  9
#define SYSMON_CLOSE_H  9

void sysmon_toggle(void);
void sysmon_hide(void);
int  sysmon_is_visible(void);
void sysmon_draw_if_visible(void);

#endif
