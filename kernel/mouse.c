/*
 * mouse.c - PS/2 mouse driver
 *
 * Initialization sequence:
 * 1. Enable the auxiliary (mouse) device on the PS/2 controller
 * 2. Set the mouse to default settings
 * 3. Enable mouse data reporting
 * 4. Register IRQ12 handler
 * 5. Unmask IRQ12 on the slave PIC
 */

#include "mouse.h"
#include "vga_gfx.h"

/* ============================================
 * I/O ports
 * ============================================ */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* ============================================
 * Mouse state
 * ============================================ */
static int mouse_x = SCREEN_W / 2;
static int mouse_y = SCREEN_H / 2;
static int mouse_buttons = 0;
static int mouse_moved_flag = 0;

/* Packet assembly */
static uint8_t mouse_packet[3];
static int     mouse_cycle = 0;

/* ============================================
 * PS/2 controller helpers
 * ============================================ */
static void mouse_wait_input(void) {
    int timeout = 100000;
    while (timeout--) {
        if (!(inb(0x64) & 0x02)) return;
    }
}

static void mouse_wait_output(void) {
    int timeout = 100000;
    while (timeout--) {
        if (inb(0x64) & 0x01) return;
    }
}

static void mouse_write(uint8_t data) {
    mouse_wait_input();
    outb(0x64, 0xD4);       /* Tell controller: next byte goes to mouse */
    mouse_wait_input();
    outb(0x60, data);
}

static uint8_t mouse_read(void) {
    mouse_wait_output();
    return inb(0x60);
}

/* ============================================
 * IRQ12 handler - called from isr.asm
 * ============================================ */
void mouse_handler(void) {
    uint8_t data = inb(0x60);

    switch (mouse_cycle) {
    case 0:
        /* First byte: flags. Bit 3 must be set (always-1 bit). */
        if (data & 0x08) {
            mouse_packet[0] = data;
            mouse_cycle = 1;
        }
        break;

    case 1:
        mouse_packet[1] = data;
        mouse_cycle = 2;
        break;

    case 2:
        mouse_packet[2] = data;
        mouse_cycle = 0;

        /* Decode packet */
        mouse_buttons = mouse_packet[0] & 0x07;

        /* X movement (signed) */
        int dx = (int)mouse_packet[1];
        if (mouse_packet[0] & 0x10) {
            dx |= 0xFFFFFF00;  /* Sign extend */
        }

        /* Y movement (signed, inverted: PS/2 Y is up-positive) */
        int dy = (int)mouse_packet[2];
        if (mouse_packet[0] & 0x20) {
            dy |= 0xFFFFFF00;
        }

        /* Skip if overflow */
        if (mouse_packet[0] & 0xC0) break;

        mouse_x += dx;
        mouse_y -= dy;  /* Invert Y for screen coords */

        /* Clamp to screen bounds */
        if (mouse_x < 0) mouse_x = 0;
        if (mouse_x >= SCREEN_W) mouse_x = SCREEN_W - 1;
        if (mouse_y < 0) mouse_y = 0;
        if (mouse_y >= SCREEN_H) mouse_y = SCREEN_H - 1;

        mouse_moved_flag = 1;
        break;
    }

    /* Send EOI to both slave and master PIC */
    outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

/* ============================================
 * Public accessors
 * ============================================ */
int mouse_get_x(void) { return mouse_x; }
int mouse_get_y(void) { return mouse_y; }
int mouse_get_buttons(void) { return mouse_buttons; }

int mouse_has_moved(void) {
    int val = mouse_moved_flag;
    mouse_moved_flag = 0;
    return val;
}

/* ============================================
 * Initialization
 * ============================================ */
extern void irq12_stub(void);

void mouse_init(void) {
    /* Enable auxiliary (mouse) device */
    mouse_wait_input();
    outb(0x64, 0xA8);

    /* Enable IRQ12 in controller config byte */
    mouse_wait_input();
    outb(0x64, 0x20);       /* Read config byte */
    mouse_wait_output();
    uint8_t config = inb(0x60);
    config |= 0x02;         /* Bit 1 = enable IRQ12 */
    config &= ~0x20;        /* Bit 5 = disable mouse clock disable */
    mouse_wait_input();
    outb(0x64, 0x60);       /* Write config byte */
    mouse_wait_input();
    outb(0x60, config);

    /* Set mouse defaults */
    mouse_write(0xF6);
    mouse_read();  /* ACK */

    /* Enable data reporting */
    mouse_write(0xF4);
    mouse_read();  /* ACK */

    /* Register IRQ12 handler (INT 0x2C) */
    idt_set_gate(0x2C, (uint32_t)irq12_stub, 0x08, 0x8E);

    /* Unmask IRQ12 on slave PIC (bit 4) */
    uint8_t mask = inb(0xA1);
    mask &= ~(1 << 4);
    outb(0xA1, mask);

    /* Also unmask IRQ2 on master PIC (cascade) */
    mask = inb(0x21);
    mask &= ~(1 << 2);
    outb(0x21, mask);
}
