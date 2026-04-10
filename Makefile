# ============================================
# MyOS - Makefile v0.4
# GUI Desktop + Keyboard + Mouse + Serial + Ollama AI
# ============================================

# Répertoires
BUILD    = build
BOOT_DIR = boot
KERN_DIR = kernel

# Fichiers de sortie
BOOT_BIN   = $(BUILD)/boot.bin
KERNEL_BIN = $(BUILD)/kernel.bin
OS_IMAGE   = $(BUILD)/myos.img

# Outils
ASM      = nasm
CC       = gcc
LD       = ld

# Flags
CFLAGS   = -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -nostdinc -Wall -Wextra -c
LDFLAGS  = -m elf_i386 -T linker.ld --oformat binary

# ============================================
# Cibles
# ============================================
all: $(OS_IMAGE)

run: all
	qemu-system-i386 -drive format=raw,file=$(OS_IMAGE),if=floppy -serial pty

debug: all
	qemu-system-i386 -drive format=raw,file=$(OS_IMAGE),if=floppy -serial pty -monitor stdio

# ============================================
# Bootloader
# ============================================
$(BOOT_BIN): $(BOOT_DIR)/boot.asm | $(BUILD)
	$(ASM) -f bin $< -o $@

# ============================================
# Kernel - fichiers objets
# ============================================
$(BUILD)/kernel_entry.o: $(KERN_DIR)/kernel_entry.asm | $(BUILD)
	$(ASM) -f elf32 $< -o $@

$(BUILD)/isr.o: $(KERN_DIR)/isr.asm | $(BUILD)
	$(ASM) -f elf32 $< -o $@

$(BUILD)/kernel.o: $(KERN_DIR)/kernel.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/idt.o: $(KERN_DIR)/idt.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/keyboard.o: $(KERN_DIR)/keyboard.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/serial.o: $(KERN_DIR)/serial.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/font8x8.o: $(KERN_DIR)/font8x8.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/vga_gfx.o: $(KERN_DIR)/vga_gfx.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/mouse.o: $(KERN_DIR)/mouse.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/gui.o: $(KERN_DIR)/gui.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/timer.o: $(KERN_DIR)/timer.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/sysmon.o: $(KERN_DIR)/sysmon.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD)/fileexp.o: $(KERN_DIR)/fileexp.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

# ============================================
# Linker - assembler le kernel
# kernel_entry DOIT être en premier (point d'entrée à 0x1000)
# ============================================
KERNEL_OBJS = $(BUILD)/kernel_entry.o \
              $(BUILD)/isr.o \
              $(BUILD)/idt.o \
              $(BUILD)/keyboard.o \
              $(BUILD)/serial.o \
              $(BUILD)/font8x8.o \
              $(BUILD)/vga_gfx.o \
              $(BUILD)/mouse.o \
              $(BUILD)/gui.o \
              $(BUILD)/timer.o \
              $(BUILD)/sysmon.o \
              $(BUILD)/fileexp.o \
              $(BUILD)/kernel.o

$(KERNEL_BIN): $(KERNEL_OBJS)
	$(LD) $(LDFLAGS) $^ -o $@

# ============================================
# Image disque finale (64KB pour le kernel GUI)
# ============================================
$(OS_IMAGE): $(BOOT_BIN) $(KERNEL_BIN)
	cat $^ > $@
	truncate -s 64K $@

# ============================================
# Utilitaires
# ============================================
$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: all run debug clean
