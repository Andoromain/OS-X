# ============================================
# MyOS - Makefile v0.3
# Keyboard + Serial + Ollama AI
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
	qemu-system-i386 -fda $(OS_IMAGE) -serial pty

debug: all
	qemu-system-i386 -fda $(OS_IMAGE) -serial pty -monitor stdio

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

# ============================================
# Linker - assembler le kernel
# kernel_entry DOIT être en premier (point d'entrée à 0x1000)
# ============================================
KERNEL_OBJS = $(BUILD)/kernel_entry.o $(BUILD)/isr.o $(BUILD)/idt.o $(BUILD)/keyboard.o $(BUILD)/serial.o $(BUILD)/kernel.o

$(KERNEL_BIN): $(KERNEL_OBJS)
	$(LD) $(LDFLAGS) $^ -o $@

# ============================================
# Image disque finale
# ============================================
$(OS_IMAGE): $(BOOT_BIN) $(KERNEL_BIN)
	cat $^ > $@
	truncate -s 32K $@

# ============================================
# Utilitaires
# ============================================
$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: all run debug clean
