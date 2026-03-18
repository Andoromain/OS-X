[BITS 16]
[ORG 0x7C00]

; ============================================
; Bootloader - MyOS
; Le BIOS charge ce code à 0x7C00
; Job : charger le kernel, passer en 32-bit
; ============================================

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    mov [BOOT_DRIVE], dl

    mov si, MSG_BOOT
    call print_string_rm

    ; Charger le kernel en 2 passes (gestion track boundaries floppy)
    ; Pass 1 : secteurs 2-18 de C0/H0 = 17 secteurs -> 0x1000
    mov bx, 0x1000
    mov ah, 0x02
    mov al, 17           ; 17 secteurs (reste du track 0 head 0)
    mov ch, 0             ; cylindre 0
    mov cl, 2             ; secteur 2
    mov dh, 0             ; head 0
    mov dl, [BOOT_DRIVE]
    int 0x13
    jc disk_error

    ; Pass 2 : secteurs 1-18 de C0/H1 = 18 secteurs -> 0x1000 + 17*512
    mov bx, 0x3200        ; 0x1000 + 17*512 = 0x3200
    mov ah, 0x02
    mov al, 18            ; 18 secteurs (tout le track 0 head 1)
    mov ch, 0             ; cylindre 0
    mov cl, 1             ; secteur 1
    mov dh, 1             ; head 1
    mov dl, [BOOT_DRIVE]
    int 0x13
    jc disk_error

    ; Total: 35 secteurs = 17920 octets (kernel ~12KB, largement suffisant)

    ; Activer le mode graphique VGA 320x200 256 couleurs (Mode 13h)
    mov ax, 0x0013
    int 0x10

    ; Passer en mode protégé
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp CODE_SEG:start_pm

print_string_rm:
    pusha
.loop:
    lodsb
    cmp al, 0
    je .done
    mov ah, 0x0E
    int 0x10
    jmp .loop
.done:
    popa
    ret

disk_error:
    mov si, MSG_DISK_ERR
    call print_string_rm
    jmp $

; ============================================
; GDT
; ============================================
gdt_start:
    dq 0

gdt_code:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10011010b
    db 11001111b
    db 0x00

gdt_data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; ============================================
; Mode protégé 32-bit
; ============================================
[BITS 32]
start_pm:
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    jmp CODE_SEG:0x1000

; ============================================
; Données
; ============================================
MSG_BOOT:       db "Booting MyOS...", 13, 10, 0
MSG_DISK_ERR:   db "Disk read error!", 13, 10, 0
BOOT_DRIVE:     db 0

; ============================================
; Padding + signature MBR
; ============================================
times 510-($-$$) db 0
dw 0xAA55
