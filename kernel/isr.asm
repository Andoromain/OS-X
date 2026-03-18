[BITS 32]

; ============================================
; idt_load - Charge l'IDT dans le registre IDTR
; ============================================
[GLOBAL idt_load]
idt_load:
    mov eax, [esp + 4]     ; Récupérer le pointeur IDT passé en argument
    lidt [eax]              ; Charger l'IDT
    ret

; ============================================
; irq1_stub - Handler d'interruption clavier
;
; Quand une touche est pressée :
; 1. Le clavier envoie un signal au PIC
; 2. Le PIC envoie INT 0x21 au CPU
; 3. Le CPU saute ici
; 4. On sauvegarde les registres, appelle le handler C, restaure
; ============================================
[GLOBAL irq1_stub]
[EXTERN keyboard_handler]

irq1_stub:
    pusha                   ; Sauvegarder tous les registres
    cld                     ; Direction flag = forward (convention C)
    call keyboard_handler   ; Appeler notre handler en C
    popa                    ; Restaurer les registres
    iret                    ; Retour d'interruption (restaure CS, EIP, EFLAGS)
