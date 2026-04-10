/*
 * kernel.c - MyOS Kernel v0.4
 *
 * Graphical mode with virtual terminal, GUI desktop, and mouse support.
 * The shell runs inside a graphical terminal window.
 */

#include "idt.h"
#include "keyboard.h"
#include "serial.h"
#include "mouse.h"
#include "vga_gfx.h"
#include "gui.h"
#include "timer.h"
#include "sysmon.h"
#include "fileexp.h"

/* ============================================
 * Virtual Terminal
 *
 * All text output goes to this buffer.
 * The GUI reads it and renders characters on screen.
 * ============================================ */
char    term_chars[TERM_ROWS][TERM_COLS];
uint8_t term_colors[TERM_ROWS][TERM_COLS];
int     term_cx = 0;
int     term_cy = 0;

static uint8_t current_color = 0;

/* VGA text color constants (reused from text mode) */
enum vga_color {
    BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHT_GRAY,
    DARK_GRAY, LIGHT_BLUE, LIGHT_GREEN, LIGHT_CYAN,
    LIGHT_RED, LIGHT_MAGENTA, YELLOW, WHITE
};

static unsigned char make_color(unsigned char fg, unsigned char bg) {
    return (bg << 4) | fg;
}

/* ============================================
 * Terminal: clear
 * ============================================ */
static void term_clear(void) {
    for (int r = 0; r < TERM_ROWS; r++) {
        for (int c = 0; c < TERM_COLS; c++) {
            term_chars[r][c] = ' ';
            term_colors[r][c] = current_color;
        }
    }
    term_cx = 0;
    term_cy = 0;
}

/* ============================================
 * Terminal: scroll up one line
 * ============================================ */
static void term_scroll(void) {
    for (int r = 0; r < TERM_ROWS - 1; r++) {
        for (int c = 0; c < TERM_COLS; c++) {
            term_chars[r][c] = term_chars[r + 1][c];
            term_colors[r][c] = term_colors[r + 1][c];
        }
    }
    for (int c = 0; c < TERM_COLS; c++) {
        term_chars[TERM_ROWS - 1][c] = ' ';
        term_colors[TERM_ROWS - 1][c] = current_color;
    }
    term_cy = TERM_ROWS - 1;
}

/* ============================================
 * putchar / print / print_colored
 *
 * These are called by keyboard.c and serial.c via extern.
 * They write to the virtual terminal buffer.
 * ============================================ */
void putchar(char c) {
    if (c == '\n') {
        term_cx = 0;
        term_cy++;
        if (term_cy >= TERM_ROWS) term_scroll();
        return;
    }

    if (c == '\b') {
        if (term_cx > 0) {
            term_cx--;
        } else if (term_cy > 0) {
            term_cy--;
            term_cx = TERM_COLS - 1;
        }
        return;
    }

    if (c == '\t') {
        int spaces = 4 - (term_cx % 4);
        for (int i = 0; i < spaces; i++) putchar(' ');
        return;
    }

    if (term_cx >= TERM_COLS) {
        term_cx = 0;
        term_cy++;
        if (term_cy >= TERM_ROWS) term_scroll();
    }

    term_chars[term_cy][term_cx] = c;
    term_colors[term_cy][term_cx] = current_color;
    term_cx++;
}

void print(const char *str) {
    while (*str) {
        putchar(*str);
        str++;
    }
}

void print_colored(const char *str, unsigned char fg, unsigned char bg) {
    unsigned char old = current_color;
    current_color = make_color(fg, bg);
    print(str);
    current_color = old;
}

/* ============================================
 * String utilities
 * ============================================ */
static int strcmp(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a - *b;
}

static int strncmp(const char *a, const char *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return a[i] - b[i];
        if (a[i] == 0) return 0;
    }
    return 0;
}

/* ============================================
 * Shell commands
 * ============================================ */
static void cmd_help(void) {
    print_colored("\nCommandes disponibles:\n", YELLOW, BLACK);
    print("  help     - Affiche cette aide\n");
    print("  clear    - Efface l'ecran\n");
    print("  info     - Informations systeme\n");
    print("  echo     - Repete le texte\n");
    print("  ai       - Parler a l'IA (ex: ai hello)\n");
    print("  reboot   - Redemarrer le systeme\n");
    print("\n");
}

static void cmd_info(void) {
    print_colored("\n=== MyOS v0.4 GUI ===\n", CYAN, BLACK);
    print_colored("[CPU]  ", LIGHT_GREEN, BLACK);
    print("x86 32-bit Protected Mode\n");
    print_colored("[VGA]  ", LIGHT_GREEN, BLACK);
    print("320x200 256-color (Mode 13h)\n");
    print_colored("[GUI]  ", LIGHT_GREEN, BLACK);
    print("Desktop + Terminal Window\n");
    print_colored("[IRQ]  ", LIGHT_GREEN, BLACK);
    print("Keyboard (IRQ1) + Mouse (IRQ12)\n");
    print_colored("[COM1] ", LIGHT_GREEN, BLACK);
    print("Serial 115200 baud 8N1\n");
    print_colored("[AI]   ", LIGHT_CYAN, BLACK);
    print("Ollama bridge via serial\n");
    print("\n");
}

static void cmd_ai(const char *prompt) {
    while (*prompt == ' ') prompt++;

    if (*prompt == '\0') {
        print_colored("\nUsage: ", YELLOW, BLACK);
        print("ai <your question>\n");
        return;
    }

    print("\n");
    print_colored("[AI] ", LIGHT_CYAN, BLACK);
    print("Sending to Ollama...\n");

    serial_puts(prompt);
    serial_putchar('\n');

    print_colored("[AI] ", LIGHT_CYAN, BLACK);

    /* Read and display response with periodic GUI refresh */
    while (1) {
        char c = serial_getchar();
        if (c == '\x04') break;
        putchar(c);
        /* Refresh display periodically for streaming effect */
        gui_refresh();
    }
    print("\n");
}

static void cmd_echo(const char *args) {
    print("\n");
    while (*args == ' ') args++;
    print(args);
    print("\n");
}

static void cmd_reboot(void) {
    print_colored("\nRebooting...\n", RED, BLACK);
    gui_refresh();
    struct idt_ptr null_idt = {0, 0};
    __asm__ __volatile__("lidt %0" : : "m"(null_idt));
    __asm__ __volatile__("int $0x03");
}

/* ============================================
 * Process a shell command
 * ============================================ */
static void process_command(const char *input) {
    if (input[0] == '\0') {
        return;
    } else if (strcmp(input, "help") == 0) {
        cmd_help();
    } else if (strcmp(input, "clear") == 0) {
        term_clear();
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
        print_colored("\nUnknown: ", RED, BLACK);
        print(input);
        print("\n");
    }
}

/* ============================================
 * Print shell prompt
 * ============================================ */
static void print_prompt(void) {
    print_colored("MyOS", LIGHT_GREEN, BLACK);
    print_colored("> ", WHITE, BLACK);
    current_color = make_color(LIGHT_CYAN, BLACK);
}

/* ============================================
 * GUI main event loop (non-blocking)
 * ============================================ */
static void gui_main_loop(void) {
    char input[256];
    int input_pos = 0;
    int prev_buttons = 0;

    print_prompt();
    gui_refresh();

    while (1) {
        int dirty = 0;

        /* Non-blocking keyboard check */
        char c = keyboard_trygetchar();
        if (c) {
            if (c == '\n') {
                /* Execute command */
                input[input_pos] = '\0';
                putchar('\n');
                current_color = make_color(LIGHT_GRAY, BLACK);
                process_command(input);
                input_pos = 0;
                print_prompt();
                dirty = 1;
            } else if (c == '\b') {
                if (input_pos > 0) {
                    input_pos--;
                    putchar('\b');
                    putchar(' ');
                    putchar('\b');
                    dirty = 1;
                }
            } else if (input_pos < 255) {
                input[input_pos++] = c;
                putchar(c);
                dirty = 1;
            }
        }

        /* Mouse click detection (rising edge on left button) */
        int cur_buttons = mouse_get_buttons();
        if ((cur_buttons & 1) && !(prev_buttons & 1)) {
            int mx = mouse_get_x();
            int my = mouse_get_y();

            /* Bouton fermer du terminal : efface le terminal */
            if (mx >= CLOSE_BTN_X && mx < CLOSE_BTN_X + CLOSE_BTN_W &&
                my >= CLOSE_BTN_Y && my < CLOSE_BTN_Y + CLOSE_BTN_H) {
                term_clear();
                input_pos = 0;
                print_prompt();
                dirty = 1;
            }

            /* Bouton fermer du sysmon */
            if (sysmon_is_visible() &&
                mx >= SYSMON_CLOSE_X && mx < SYSMON_CLOSE_X + SYSMON_CLOSE_W &&
                my >= SYSMON_CLOSE_Y && my < SYSMON_CLOSE_Y + SYSMON_CLOSE_H) {
                sysmon_hide();
                dirty = 1;
            }

            /* Bouton fermer de l'explorateur */
            if (fileexp_is_visible() &&
                mx >= FILEEXP_CLOSE_X && mx < FILEEXP_CLOSE_X + FILEEXP_CLOSE_W &&
                my >= FILEEXP_CLOSE_Y && my < FILEEXP_CLOSE_Y + FILEEXP_CLOSE_H) {
                fileexp_hide();
                dirty = 1;
            }

            /* Clic dans le contenu de l'explorateur (sélection d'entrée) */
            if (fileexp_is_visible()) {
                fileexp_on_click(mx, my);
                dirty = 1;
            }

            /* Bouton Start (MyOS) : System Monitor */
            if (mx >= START_BTN_X && mx < START_BTN_X + START_BTN_W &&
                my >= START_BTN_Y && my < START_BTN_Y + START_BTN_H) {
                sysmon_toggle();
                dirty = 1;
            }

            /* Bouton Files : Explorateur de fichiers */
            if (mx >= FILES_BTN_X && mx < FILES_BTN_X + FILES_BTN_W &&
                my >= FILES_BTN_Y && my < FILES_BTN_Y + FILES_BTN_H) {
                fileexp_toggle();
                dirty = 1;
            }
        }
        prev_buttons = cur_buttons;

        /* Mouse movement */
        if (mouse_has_moved()) {
            dirty = 1;
        }

        /* Refresh display if something changed */
        if (dirty) {
            gui_refresh();
        } else {
            /* Wait for next interrupt (saves CPU) */
            __asm__ __volatile__("hlt");
        }
    }
}

/* ============================================
 * Kernel entry point
 * ============================================ */
void kernel_main(void) {
    /* Initialize color */
    current_color = make_color(LIGHT_GRAY, BLACK);

    /* Clear virtual terminal */
    term_clear();

    /* Initialize IDT (interrupts) */
    idt_init();

    /* Initialize keyboard (IRQ1) */
    keyboard_init();

    /* Enable interrupts */
    __asm__ __volatile__("sti");

    /* Initialize serial port (for AI bridge) */
    serial_init();

    /* Initialize timer (IRQ0) */
    timer_init();

    /* Initialize mouse (IRQ12) */
    mouse_init();

    /* Initialize GUI (graphics mode, palette) */
    gui_init();

    /* Boot messages in the virtual terminal */
    print_colored("========================================\n", CYAN, BLACK);
    print_colored("       Welcome to MyOS v0.4 GUI         \n", WHITE, BLACK);
    print_colored("  Built from scratch - Hackathon 2026   \n", YELLOW, BLACK);
    print_colored("       Powered by Ollama AI             \n", LIGHT_CYAN, BLACK);
    print_colored("========================================\n", CYAN, BLACK);
    print("\n");

    print_colored("[OK] ", GREEN, BLACK);
    print("IDT + PIC initialized\n");
    print_colored("[OK] ", GREEN, BLACK);
    print("Keyboard driver (IRQ1)\n");
    print_colored("[OK] ", GREEN, BLACK);
    print("Mouse driver (IRQ12)\n");
    print_colored("[OK] ", GREEN, BLACK);
    print("Timer PIT 18.2Hz (IRQ0)\n");
    print_colored("[OK] ", GREEN, BLACK);
    print("Serial COM1 115200 baud\n");
    print_colored("[OK] ", GREEN, BLACK);
    print("VGA 320x200 Mode 13h\n");
    print("\n");
    print("Type 'help' for commands.\n\n");

    /* Enter GUI event loop */
    gui_main_loop();
}
