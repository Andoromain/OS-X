/*
 * fileexp.c - Explorateur de fichiers (virtual filesystem browser)
 *
 * Système de fichiers virtuel statique reflétant la structure réelle
 * de MyOS v0.4. Chaque entrée est hardcodée avec nom, type, taille.
 *
 * Rendu :
 *   Depth 0 → racine, pas d'indentation
 *   Depth 1 → répertoire fils (2 espaces d'indent)
 *   Depth 2 → fichier       (4 espaces d'indent)
 *
 * La barre de statut (12px en bas) affiche le fichier sélectionné.
 */

#include "fileexp.h"
#include "vga_gfx.h"

/* ============================================
 * Constantes internes de rendu
 * ============================================ */
#define TITLEBAR_H    12
#define STATUS_H      12
#define CONTENT_Y     (FILEEXP_Y + TITLEBAR_H + 2)
#define STATUS_Y      (FILEEXP_Y + FILEEXP_HEIGHT - STATUS_H)
/* Nombre de lignes visibles dans la zone contenu */
#define LINES_VISIBLE  ((STATUS_Y - CONTENT_Y) / FILEEXP_LINE_H)
/* Colonne de droite pour l'affichage des tailles (px depuis FILEEXP_CONTENT_X) */
#define SIZE_COL_X    (FILEEXP_CONTENT_X + 248)

/* ============================================
 * Définition du système de fichiers virtuel
 * ============================================ */
struct vfs_entry {
    const char *name;      /* Nom affiché                        */
    const char *size_str;  /* Taille formatée, "" pour les dirs  */
    uint8_t     depth;     /* 0=racine, 1=dossier, 2=fichier     */
    uint8_t     is_dir;
};

static const struct vfs_entry fs_tree[] = {
    { "/",                  "",       0, 1 },
    { "boot/",              "",       1, 1 },
    { "boot.asm",           " 512B",  2, 0 },
    { "kernel/",            "",       1, 1 },
    { "kernel.c",           " 9.2K",  2, 0 },
    { "gui.c",              " 4.1K",  2, 0 },
    { "sysmon.c",           " 3.5K",  2, 0 },
    { "fileexp.c",          " 4.0K",  2, 0 },
    { "timer.c",            " 1.4K",  2, 0 },
    { "mouse.c",            " 4.8K",  2, 0 },
    { "keyboard.c",         " 2.1K",  2, 0 },
    { "serial.c",           " 1.8K",  2, 0 },
    { "bridge/",            "",       1, 1 },
    { "ollama_bridge.py",   " 5.3K",  2, 0 },
    { "build/",             "",       1, 1 },
};
#define FS_COUNT  15

/* ============================================
 * État interne
 * ============================================ */
static int visible  = 0;
static int selected = 0;   /* index dans fs_tree */

/* ============================================
 * Utilitaire : longueur de chaîne
 * ============================================ */
static int str_len(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

/* ============================================
 * Rendu d'une entrée du FS
 * ============================================ */
static void draw_entry(int idx, int line_y) {
    const struct vfs_entry *e = &fs_tree[idx];
    int is_sel = (idx == selected);

    /* Fond de la ligne (surbrillance si sélectionné) */
    uint8_t bg = is_sel ? COL_TITLEBAR : COL_WINBG;
    gfx_rect(FILEEXP_CONTENT_X, line_y, FILEEXP_W - 8, FILEEXP_LINE_H, bg);

    /* Indentation en pixels : 2 chars par niveau */
    int indent_px = e->depth * 16;
    int tx = FILEEXP_CONTENT_X + indent_px;

    /* Icône */
    uint8_t icon_col = e->is_dir ? COL_YELLOW : COL_LGRAY;
    char icon = e->is_dir ? '+' : '-';
    gfx_putchar(tx, line_y, icon, icon_col, bg);
    tx += 8;  /* avance d'un char après l'icône */

    /* Espace entre icône et nom */
    tx += 4;

    /* Nom du fichier/dossier */
    uint8_t name_col = e->is_dir ? COL_YELLOW : COL_WHITE;
    if (is_sel) name_col = COL_WHITE;
    gfx_print(tx, line_y, e->name, name_col, bg);

    /* Taille (colonne droite, fichiers uniquement) */
    if (!e->is_dir && e->size_str[0]) {
        int sx = SIZE_COL_X;
        gfx_print(sx, line_y, e->size_str, COL_LCYAN, bg);
    }
}

/* ============================================
 * Rendu de la barre de statut
 * ============================================ */
static void draw_status(void) {
    gfx_rect(FILEEXP_X + 1, STATUS_Y, FILEEXP_W - 2, STATUS_H - 1, COL_TASKBAR);
    gfx_hline(FILEEXP_X + 1, STATUS_Y, FILEEXP_W - 2, COL_DGRAY);

    const struct vfs_entry *e = &fs_tree[selected];
    int tx = FILEEXP_CONTENT_X;
    int ty = STATUS_Y + 2;

    if (e->is_dir) {
        gfx_print(tx, ty, "Dossier: ", COL_LGRAY, COL_TASKBAR);
        tx += 9 * 8;
        gfx_print(tx, ty, e->name, COL_WHITE, COL_TASKBAR);
    } else {
        gfx_print(tx, ty, "Fichier: ", COL_LGRAY, COL_TASKBAR);
        tx += 9 * 8;
        gfx_print(tx, ty, e->name, COL_WHITE, COL_TASKBAR);
        tx += str_len(e->name) * 8 + 8;
        gfx_print(tx, ty, "Taille:", COL_LGRAY, COL_TASKBAR);
        tx += 7 * 8;
        gfx_print(tx, ty, e->size_str, COL_LCYAN, COL_TASKBAR);
    }
}

/* ============================================
 * Rendu complet de la fenêtre
 * ============================================ */
static void fileexp_draw(void) {
    /* Ombre */
    gfx_rect(FILEEXP_X + 2, FILEEXP_Y + 2, FILEEXP_W, FILEEXP_HEIGHT, COL_SHADOW);

    /* Fond fenêtre */
    gfx_rect(FILEEXP_X, FILEEXP_Y, FILEEXP_W, FILEEXP_HEIGHT, COL_WINBG);

    /* Bordure */
    gfx_rect_outline(FILEEXP_X, FILEEXP_Y, FILEEXP_W, FILEEXP_HEIGHT, COL_DGRAY);

    /* Barre de titre */
    gfx_rect(FILEEXP_X + 1, FILEEXP_Y + 1, FILEEXP_W - 2, TITLEBAR_H, COL_TITLEBAR);
    gfx_print(FILEEXP_X + 4, FILEEXP_Y + 2, "Explorateur de fichiers", COL_WHITE, COL_TITLEBAR);

    /* Bouton fermer */
    gfx_rect(FILEEXP_CLOSE_X, FILEEXP_CLOSE_Y, 9, 9, COL_RED);
    gfx_putchar(FILEEXP_CLOSE_X + 1, FILEEXP_CLOSE_Y + 1, 'x', COL_WHITE, COL_RED);

    /* En-tête colonnes */
    int header_y = CONTENT_Y;
    gfx_rect(FILEEXP_X + 1, header_y, FILEEXP_W - 2, FILEEXP_LINE_H, COL_SHADOW);
    gfx_print(FILEEXP_CONTENT_X, header_y, "Nom", COL_LGRAY, COL_SHADOW);
    gfx_print(SIZE_COL_X, header_y, "Taille", COL_LGRAY, COL_SHADOW);

    /* Entrées du FS */
    int entry_start_y = header_y + FILEEXP_LINE_H + 1;
    for (int i = 0; i < FS_COUNT && i < LINES_VISIBLE - 1; i++) {
        int ly = entry_start_y + i * FILEEXP_LINE_H;
        if (ly + FILEEXP_LINE_H > STATUS_Y) break;
        draw_entry(i, ly);
    }

    /* Barre de statut */
    draw_status();
}

/* ============================================
 * API publique
 * ============================================ */
void fileexp_toggle(void) {
    visible = !visible;
}

void fileexp_hide(void) {
    visible = 0;
}

int fileexp_is_visible(void) {
    return visible;
}

void fileexp_draw_if_visible(void) {
    if (visible) fileexp_draw();
}

/*
 * Appelé par kernel.c quand un clic gauche est détecté
 * dans la zone de contenu de l'explorateur.
 */
void fileexp_on_click(int mx, int my) {
    if (!visible) return;

    int entry_start_y = CONTENT_Y + FILEEXP_LINE_H + 1;

    /* Clic dans la zone des entrées */
    if (mx >= FILEEXP_CONTENT_X && mx < FILEEXP_X + FILEEXP_W - 4 &&
        my >= entry_start_y && my < STATUS_Y) {
        int line = (my - entry_start_y) / FILEEXP_LINE_H;
        if (line >= 0 && line < FS_COUNT) {
            selected = line;
        }
    }
}
