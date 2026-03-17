# ============================================
# Makefile - MyOS
# ============================================

ASM      = nasm
CC       = gcc
LD       = ld
QEMU     = qemu-system-i386

# Flags
CFLAGS   = -m32 -ffreestanding -fno-pie -nostdlib -nostdinc -fno-builtin -fno-stack-protector -Wall -Wextra
LDFLAGS  = -m elf_i386 -T linker.ld --oformat binary

# Répertoires
BOOT_DIR = boot
KERN_DIR = kernel
BUILD    = build

# Fichiers
BOOT_BIN    = $(BUILD)/boot.bin
KENTRY_OBJ  = $(BUILD)/kernel_entry.o
KERNEL_OBJ  = $(BUILD)/kernel.o
KERNEL_BIN  = $(BUILD)/kernel.bin
OS_IMAGE    = $(BUILD)/myos.img

# ============================================
# Cible par défaut : compiler + lancer
# ============================================
all: $(OS_IMAGE)

run: $(OS_IMAGE)
	$(QEMU) -drive format=raw,file=$(OS_IMAGE)

# ============================================
# Assembler le bootloader
# ============================================
$(BOOT_BIN): $(BOOT_DIR)/boot.asm
	@mkdir -p $(BUILD)
	$(ASM) -f bin $< -o $@

# ============================================
# Compiler le point d'entrée kernel (ASM)
# ============================================
$(KENTRY_OBJ): $(KERN_DIR)/kernel_entry.asm
	@mkdir -p $(BUILD)
	$(ASM) -f elf32 $< -o $@

# ============================================
# Compiler le kernel (C)
# ============================================
$(KERNEL_OBJ): $(KERN_DIR)/kernel.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

# ============================================
# Linker le kernel (entrée ASM + code C)
# ============================================
$(KERNEL_BIN): $(KENTRY_OBJ) $(KERNEL_OBJ)
	$(LD) $(LDFLAGS) $^ -o $@

# ============================================
# Créer l'image disque finale
# Bootloader (512 octets) + Kernel
# ============================================
$(OS_IMAGE): $(BOOT_BIN) $(KERNEL_BIN)
	cat $^ > $@
	# Padding à 32K pour que QEMU soit content
	truncate -s 32K $@

# ============================================
# Nettoyage
# ============================================
clean:
	rm -rf $(BUILD)

.PHONY: all run clean
