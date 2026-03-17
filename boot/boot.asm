[BITS 16]
[ORG 0x7C00]

; ============================================
; Bootloader - MyOS
; Le BIOS charge ce code à 0x7C00
; Job : charger le kernel, passer en 32-bit
; ============================================

start:
    ; Setup des segments
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00          ; Stack descend depuis 0x7C00

    ; Sauvegarder le numéro du disque (BIOS le met dans DL)
    mov [BOOT_DRIVE], dl

    ; Afficher message de boot
    mov si, MSG_BOOT
    call print_string_rm

    ; ============================================
    ; Charger le kernel depuis le disque
    ; On charge 15 secteurs à partir du secteur 2
    ; vers l'adresse 0x1000
    ; ============================================
    mov bx, 0x1000          ; Adresse destination en mémoire
    mov al, 15              ; Nombre de secteurs à lire
    mov cl, 2               ; Secteur de départ (1 = bootloader, 2 = kernel)
    mov ch, 0               ; Cylindre 0
    mov dh, 0               ; Tête 0
    mov dl, [BOOT_DRIVE]    ; Disque source
    mov ah, 0x02            ; Fonction BIOS : lire secteurs
    int 0x13                ; Appel BIOS
    jc disk_error           ; Si erreur (carry flag), afficher erreur

    ; ============================================
    ; Passer en mode protégé (32-bit)
    ; ============================================
    cli                     ; Désactiver les interrupts
    lgdt [gdt_descriptor]   ; Charger la GDT
    mov eax, cr0
    or eax, 1              ; Activer le bit PE (Protection Enable)
    mov cr0, eax
    jmp CODE_SEG:start_pm   ; Far jump pour vider le pipeline

; ============================================
; Fonctions utilitaires (16-bit)
; ============================================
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
    jmp $                   ; Boucle infinie

; ============================================
; GDT (Global Descriptor Table)
; Définit les segments mémoire en mode protégé
; ============================================
gdt_start:
    dq 0                    ; Descripteur nul (obligatoire)

gdt_code:                   ; Segment code
    dw 0xFFFF               ; Limit (bits 0-15)
    dw 0x0000               ; Base (bits 0-15)
    db 0x00                 ; Base (bits 16-23)
    db 10011010b            ; Flags: present, ring 0, code, readable
    db 11001111b            ; Flags: 4K granularity, 32-bit
    db 0x00                 ; Base (bits 24-31)

gdt_data:                   ; Segment data
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b            ; Flags: present, ring 0, data, writable
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1   ; Taille GDT
    dd gdt_start                   ; Adresse GDT

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; ============================================
; Mode protégé 32-bit
; ============================================
[BITS 32]
start_pm:
    ; Setup des segments data en 32-bit
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000        ; Stack en mode protégé

    ; Sauter vers le kernel chargé à 0x1000
    jmp CODE_SEG:0x1000

; ============================================
; Données
; ============================================
MSG_BOOT:       db "Booting MyOS...", 13, 10, 0
MSG_DISK_ERR:   db "Disk read error!", 0
BOOT_DRIVE:     db 0

; ============================================
; Padding + signature magique
; Le bootloader DOIT faire exactement 512 octets
; et se terminer par 0xAA55
; ============================================
times 510-($-$$) db 0
dw 0xAA55
