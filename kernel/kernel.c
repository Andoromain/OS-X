/*
 * kernel.c - MyOS Kernel
 *
 * Version 0.2 : IDT + Keyboard driver + Shell interactif
 */

#include "idt.h"
#include "keyboard.h"
#include "serial.h"

// ============================================
// VGA Text Mode
// ============================================
#define VGA_ADDRESS 0xB8000
#define VGA_WIDTH   80
#define VGA_HEIGHT  25

// Couleurs VGA
enum vga_color {
    BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHT_GRAY,
    DARK_GRAY, LIGHT_BLUE, LIGHT_GREEN, LIGHT_CYAN,
    LIGHT_RED, LIGHT_MAGENTA, YELLOW, WHITE
};

static unsigned short* vga = (unsigned short*)VGA_ADDRESS;
static int cursor_x = 0;
static int cursor_y = 0;
static unsigned char current_color = 0;

// ============================================
// I/O ports pour le contrôleur VGA
// ============================================
static inline void outb(unsigned short port, unsigned char val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

// Désactiver le curseur VGA clignotant
static void disable_vga_cursor(void) {
    outb(0x3D4, 0x0A);   // Registre cursor start
    outb(0x3D5, 0x20);   // Bit 5 = disable cursor
}

// Mettre à jour la position du curseur VGA (optionnel, pour avoir un underscore fixe)
static void update_vga_cursor(void) {
    unsigned short pos = cursor_y * VGA_WIDTH + cursor_x;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (unsigned char)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

static unsigned char make_color(unsigned char fg, unsigned char bg) {
    return (bg << 4) | fg;
}

static unsigned short make_vgaentry(char c, unsigned char color) {
    return (unsigned short)c | ((unsigned short)color << 8);
}

void clear_screen(unsigned char color) {
    current_color = color;
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga[i] = make_vgaentry(' ', color);
    }
    cursor_x = 0;
    cursor_y = 0;
}

void scroll() {
    if (cursor_y >= VGA_HEIGHT) {
        for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++) {
            vga[i] = vga[i + VGA_WIDTH];
        }
        for (int i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++) {
            vga[i] = make_vgaentry(' ', current_color);
        }
        cursor_y = VGA_HEIGHT - 1;
    }
}

void putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        scroll();
        return;
    }

    if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
        } else if (cursor_y > 0) {
            cursor_y--;
            cursor_x = VGA_WIDTH - 1;
        }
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

void print(const char* str) {
    while (*str) {
        putchar(*str);
        str++;
    }
}

void print_colored(const char* str, unsigned char fg, unsigned char bg) {
    unsigned char old_color = current_color;
    current_color = make_color(fg, bg);
    print(str);
    current_color = old_color;
}

// ============================================
// Comparaison de chaînes
// ============================================
static int strcmp(const char* a, const char* b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a - *b;
}

static int strncmp(const char* a, const char* b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return a[i] - b[i];
        if (a[i] == 0) return 0;
    }
    return 0;
}

static int strlen(const char* s) {
    int len = 0;
    while (s[len]) len++;
    return len;
}

// ============================================
// Shell - Commandes
// ============================================
static void cmd_help(void) {
    print_colored("\nCommandes disponibles:\n", YELLOW, BLACK);
    print("  help     - Affiche cette aide\n");
    print("  clear    - Efface l'ecran\n");
    print("  info     - Informations systeme\n");
    print("  echo     - Repete le texte (ex: echo hello)\n");
    print("  ai       - Parler a l'IA (ex: ai what is linux?)\n");
    print("  reboot   - Redemarrer le systeme\n");
    print("\n");
}

static void cmd_info(void) {
    print_colored("\n=== MyOS v0.3 ===\n", CYAN, BLACK);
    print_colored("[CPU]  ", LIGHT_GREEN, BLACK);
    print("x86 32-bit Protected Mode\n");
    print_colored("[MEM]  ", LIGHT_GREEN, BLACK);
    print("Kernel at 0x1000\n");
    print_colored("[VGA]  ", LIGHT_GREEN, BLACK);
    print("80x25 text mode\n");
    print_colored("[IRQ]  ", LIGHT_GREEN, BLACK);
    print("PIC remapped, IRQ1 (keyboard) active\n");
    print_colored("[COM1] ", LIGHT_GREEN, BLACK);
    print("Serial port 115200 baud 8N1\n");
    print_colored("[AI]   ", LIGHT_CYAN, BLACK);
    print("Ollama bridge via serial port\n");
    print("\n");
}

static void cmd_ai(const char* prompt) {
    // Sauter les espaces
    while (*prompt == ' ') prompt++;

    if (*prompt == '\0') {
        print_colored("\nUsage: ", YELLOW, BLACK);
        print("ai <your question>\n");
        print("Example: ai what is an operating system?\n");
        return;
    }

    print("\n");
    print_colored("[AI] ", LIGHT_CYAN, BLACK);
    print("Sending to Ollama...\n");

    // Envoyer la question au bridge via port série
    serial_puts(prompt);
    serial_putchar('\n');   // Terminer par newline = fin de la question

    // Lire et afficher la réponse en streaming
    print_colored("[AI] ", LIGHT_CYAN, BLACK);
    serial_read_response();
    print("\n");
}

static void cmd_echo(const char* args) {
    print("\n");
    // Sauter les espaces après "echo"
    while (*args == ' ') args++;
    print(args);
    print("\n");
}

static void cmd_reboot(void) {
    print_colored("\nRebooting...\n", RED, BLACK);
    // Triple fault → reboot
    // On charge une IDT vide et on déclenche une interruption
    struct idt_ptr null_idt = {0, 0};
    __asm__ __volatile__("lidt %0" : : "m"(null_idt));
    __asm__ __volatile__("int $0x03");
}

// ============================================
// Shell - Boucle principale
// ============================================
static void shell_run(void) {
    char input[256];

    while (1) {
        // Prompt
        print_colored("MyOS", LIGHT_GREEN, BLACK);
        print_colored("> ", WHITE, BLACK);

        // Lire l'input utilisateur
        current_color = make_color(LIGHT_CYAN, BLACK);
        keyboard_readline(input, sizeof(input));
        current_color = make_color(LIGHT_GRAY, BLACK);

        // Parser et exécuter la commande
        if (input[0] == '\0') {
            // Ligne vide, ignorer
            continue;
        } else if (strcmp(input, "help") == 0) {
            cmd_help();
        } else if (strcmp(input, "clear") == 0) {
            clear_screen(make_color(LIGHT_GRAY, BLACK));
        } else if (strcmp(input, "info") == 0) {
            cmd_info();
        } else if (strncmp(input, "echo ", 5) == 0) {
            cmd_echo(input + 5);
        } else if (strcmp(input, "echo") == 0) {
            print("\n");
        } else if (strcmp(input, "reboot") == 0) {
            cmd_reboot();
        } else if (strncmp(input, "ai ", 3) == 0) {
            cmd_ai(input + 3);
        } else if (strcmp(input, "ai") == 0) {
            cmd_ai("");
        } else {
            print_colored("\nUnknown command: ", RED, BLACK);
            print(input);
            print("\nType 'help' for available commands.\n");
        }
    }
}

// ============================================
// Point d'entrée du kernel
// ============================================
void kernel_main(void) {
    // Initialiser l'écran
    disable_vga_cursor();
    clear_screen(make_color(LIGHT_GRAY, BLACK));

    // Banner
    print_colored("========================================\n", CYAN, BLACK);
    print_colored("         Welcome to MyOS v0.3           \n", WHITE, BLACK);
    print_colored("   Built from scratch - Hackathon 2026  \n", YELLOW, BLACK);
    print_colored("        Powered by Ollama AI            \n", LIGHT_CYAN, BLACK);
    print_colored("========================================\n", CYAN, BLACK);
    print("\n");

    // Initialiser l'IDT (interruptions)
    print_colored("[", WHITE, BLACK);
    print_colored("OK", GREEN, BLACK);
    print_colored("] ", WHITE, BLACK);
    print("IDT initialized (256 entries)\n");
    idt_init();

    // Initialiser le clavier
    print_colored("[", WHITE, BLACK);
    print_colored("OK", GREEN, BLACK);
    print_colored("] ", WHITE, BLACK);
    print("Keyboard driver loaded (IRQ1 -> INT 0x21)\n");
    keyboard_init();

    // Activer les interruptions !
    __asm__ __volatile__("sti");

    print_colored("[", WHITE, BLACK);
    print_colored("OK", GREEN, BLACK);
    print_colored("] ", WHITE, BLACK);
    print("Interrupts enabled\n");

    // Initialiser le port série
    serial_init();
    print_colored("[", WHITE, BLACK);
    print_colored("OK", GREEN, BLACK);
    print_colored("] ", WHITE, BLACK);
    print("Serial port COM1 initialized (115200 baud)\n");

    print("\n");
    print("Type 'help' for available commands.\n");
    print("\n");

    // Lancer le shell interactif
    shell_run();
}
