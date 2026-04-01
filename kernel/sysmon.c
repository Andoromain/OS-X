/*
 * sysmon.c - System Monitor popup window
 *
 * Affiche une fenêtre flottante avec les informations système :
 *   - Nom et version de l'OS
 *   - Architecture CPU
 *   - Mode vidéo VGA
 *   - Layout mémoire
 *   - Uptime en secondes (via timer IRQ0)
 *   - État des drivers
 */

#include "sysmon.h"
#include "vga_gfx.h"
#include "timer.h"

#define SYSMON_TITLEBAR_H  12
#define SYSMON_CONTENT_X   (SYSMON_X + 6)
#define SYSMON_CONTENT_Y   (SYSMON_Y + SYSMON_TITLEBAR_H + 4)
#define LINE_H             9

/* ============================================
 * État interne
 * ============================================ */
static int visible = 0;

/* ============================================
 * Utilitaires string/nombre (pas de stdlib)
 * ============================================ */
static void uint_to_str(uint32_t n, char *buf) {
    if (n == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    char tmp[12];
    int i = 0;
    while (n > 0) {
        tmp[i++] = '0' + (n % 10);
        n /= 10;
    }
    int j;
    for (j = 0; j < i; j++) {
        buf[j] = tmp[i - 1 - j];
    }
    buf[j] = '\0';
}

static void str_cat(char *dst, const char *src) {
    while (*dst) dst++;
    while (*src) *dst++ = *src++;
    *dst = '\0';
}

/* ============================================
 * Rendu de la fenêtre sysmon
 * ============================================ */
static void sysmon_draw(void) {
    /* Ombre */
    gfx_rect(SYSMON_X + 2, SYSMON_Y + 2, SYSMON_W, SYSMON_HEIGHT, COL_SHADOW);

    /* Fond fenêtre */
    gfx_rect(SYSMON_X, SYSMON_Y, SYSMON_W, SYSMON_HEIGHT, COL_WINBG);

    /* Bordure */
    gfx_rect_outline(SYSMON_X, SYSMON_Y, SYSMON_W, SYSMON_HEIGHT, COL_DGRAY);

    /* Barre de titre (couleur accent distincte) */
    gfx_rect(SYSMON_X + 1, SYSMON_Y + 1, SYSMON_W - 2, SYSMON_TITLEBAR_H, COL_ACCENT);
    gfx_print(SYSMON_X + 4, SYSMON_Y + 2, "System Monitor", COL_WHITE, COL_ACCENT);

    /* Bouton fermer */
    int bx = SYSMON_CLOSE_X;
    int by = SYSMON_CLOSE_Y;
    gfx_rect(bx, by, 9, 9, COL_RED);
    gfx_putchar(bx + 1, by + 1, 'x', COL_WHITE, COL_RED);

    /* === Contenu === */
    int cx = SYSMON_CONTENT_X;
    int cy = SYSMON_CONTENT_Y;

    /* Ligne OS */
    gfx_print(cx, cy, "OS:  MyOS v0.4", COL_YELLOW, COL_WINBG);
    cy += LINE_H;

    /* Ligne CPU */
    gfx_print(cx, cy, "CPU: x86 32-bit Protected Mode", COL_WHITE, COL_WINBG);
    cy += LINE_H;

    /* Ligne VGA */
    gfx_print(cx, cy, "VGA: 320x200 Mode 13h, 256 colors", COL_WHITE, COL_WINBG);
    cy += LINE_H;

    /* Ligne mémoire */
    gfx_print(cx, cy, "MEM: Kernel@0x1000  Stack@0x90000", COL_WHITE, COL_WINBG);
    cy += LINE_H;

    /* Séparateur */
    gfx_hline(cx, cy + 3, SYSMON_W - 12, COL_DGRAY);
    cy += LINE_H;

    /* Ligne uptime (dynamique) */
    char line[40] = "UP:  ";
    char num[12];
    uint_to_str(timer_get_seconds(), num);
    str_cat(line, num);
    str_cat(line, "s  (");
    uint_to_str(timer_get_ticks(), num);
    str_cat(line, num);
    str_cat(line, " ticks)");
    gfx_print(cx, cy, line, COL_LGREEN, COL_WINBG);
    cy += LINE_H;

    /* Séparateur */
    gfx_hline(cx, cy + 3, SYSMON_W - 12, COL_DGRAY);
    cy += LINE_H;

    /* Ligne drivers */
    gfx_print(cx, cy, "KBD [OK]  MSE [OK]  SER [OK]", COL_LGREEN, COL_WINBG);
    cy += LINE_H;

    gfx_print(cx, cy, "TMR [OK]  AI  [serial bridge]", COL_LGREEN, COL_WINBG);
}

/* ============================================
 * API publique
 * ============================================ */
void sysmon_toggle(void) {
    visible = !visible;
}

void sysmon_hide(void) {
    visible = 0;
}

int sysmon_is_visible(void) {
    return visible;
}

void sysmon_draw_if_visible(void) {
    if (visible) {
        sysmon_draw();
    }
}
