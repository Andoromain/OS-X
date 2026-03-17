/*
 * kernel.c - MyOS Kernel
 *
 * La mémoire VGA en mode texte commence à 0xB8000
 * Chaque caractère = 2 octets :
 *   - octet 1 : le caractère ASCII
 *   - octet 2 : l'attribut (couleur texte + fond)
 *
 * Attribut = (bg << 4) | fg
 * Couleurs : 0=noir, 1=bleu, 2=vert, 3=cyan, 4=rouge,
 *            5=magenta, 6=marron, 7=gris clair, ...
 *            15=blanc brillant
 */

#define VGA_ADDRESS 0xB8000
#define VGA_WIDTH   80
#define VGA_HEIGHT  25

// Couleurs VGA
#define BLACK       0x0
#define BLUE        0x1
#define GREEN       0x2
#define CYAN        0x3
#define RED         0x4
#define MAGENTA     0x5
#define BROWN       0x6
#define LIGHT_GRAY  0x7
#define LIGHT_GREEN 0xA
#define LIGHT_CYAN  0xB
#define YELLOW      0xE
#define WHITE       0xF

static unsigned short* vga = (unsigned short*)VGA_ADDRESS;
static int cursor_x = 0;
static int cursor_y = 0;
static unsigned char current_color = 0;

// Créer un attribut couleur (fond + texte)
static unsigned char make_color(unsigned char fg, unsigned char bg) {
    return (bg << 4) | fg;
}

// Créer une entrée VGA (caractère + couleur)
static unsigned short make_vgaentry(char c, unsigned char color) {
    return (unsigned short)c | ((unsigned short)color << 8);
}

// Effacer l'écran
void clear_screen(unsigned char color) {
    current_color = color;
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga[i] = make_vgaentry(' ', color);
    }
    cursor_x = 0;
    cursor_y = 0;
}

// Scroller l'écran d'une ligne vers le haut
void scroll() {
    if (cursor_y >= VGA_HEIGHT) {
        // Déplacer chaque ligne une ligne plus haut
        for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++) {
            vga[i] = vga[i + VGA_WIDTH];
        }
        // Effacer la dernière ligne
        for (int i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++) {
            vga[i] = make_vgaentry(' ', current_color);
        }
        cursor_y = VGA_HEIGHT - 1;
    }
}

// Afficher un caractère à la position du curseur
void putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        scroll();
        return;
    }

    int offset = cursor_y * VGA_WIDTH + cursor_x;
    vga[offset] = make_vgaentry(c, current_color);

    cursor_x++;
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
        scroll();
    }
}

// Afficher une chaîne de caractères
void print(const char* str) {
    while (*str) {
        putchar(*str);
        str++;
    }
}

// Afficher avec une couleur spécifique
void print_colored(const char* str, unsigned char fg, unsigned char bg) {
    unsigned char old_color = current_color;
    current_color = make_color(fg, bg);
    print(str);
    current_color = old_color;
}

// ============================================
// Point d'entrée du kernel
// ============================================
void kernel_main() {
    // Effacer l'écran (texte vert clair sur fond noir)
    clear_screen(make_color(LIGHT_GREEN, BLACK));

    // Banner
    print_colored("========================================\n", CYAN, BLACK);
    print_colored("         Welcome to MyOS v0.1           \n", WHITE, BLACK);
    print_colored("    Built from scratch - Hackathon 2026 \n", YELLOW, BLACK);
    print_colored("========================================\n", CYAN, BLACK);
    print("\n");

    // Infos système
    print_colored("[OK] ", GREEN, BLACK);
    print("Booted in 32-bit protected mode\n");

    print_colored("[OK] ", GREEN, BLACK);
    print("VGA text mode initialized (80x25)\n");

    print_colored("[OK] ", GREEN, BLACK);
    print("Kernel loaded at 0x1000\n");

    print("\n");
    print_colored("Next steps: ", YELLOW, BLACK);
    print("IDT, keyboard driver, memory manager, shell\n");
    print("\n");
    print_colored("MyOS> ", LIGHT_CYAN, BLACK);
    print("Ready.\n");

    // Boucle infinie (le kernel ne doit jamais retourner)
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
