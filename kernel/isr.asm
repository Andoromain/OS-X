[BITS 32]

; ============================================
; idt_load - Charge l'IDT dans le registre IDTR
; ============================================
[GLOBAL idt_load]
idt_load:
    mov eax, [esp + 4]
    lidt [eax]
    ret

; ============================================
; irq0_stub - Timer PIT (IRQ0 -> INT 0x20)
; ============================================
[GLOBAL irq0_stub]
[EXTERN timer_handler]

irq0_stub:
    pusha
    cld
    call timer_handler
    popa
    iret

; ============================================
; irq1_stub - Clavier (IRQ1 -> INT 0x21)
; ============================================
[GLOBAL irq1_stub]
[EXTERN keyboard_handler]

irq1_stub:
    pusha
    cld
    call keyboard_handler
    popa
    iret

; ============================================
; irq12_stub - Souris (IRQ12 -> INT 0x2C)
; ============================================
[GLOBAL irq12_stub]
[EXTERN mouse_handler]

irq12_stub:
    pusha
    cld
    call mouse_handler
    popa
    iret

; ============================================
; Default exception handler (INT 0-31)
; Halte le CPU au lieu de triple fault -> reboot
; ============================================
[GLOBAL exception_halt_stub]
exception_halt_stub:
    cli
    hlt
    jmp exception_halt_stub

; ============================================
; Default IRQ handler master PIC (INT 0x20-0x27)
; Envoie EOI et retourne
; ============================================
[GLOBAL default_irq_master_stub]
default_irq_master_stub:
    pusha
    mov al, 0x20
    out 0x20, al
    popa
    iret

; ============================================
; Default IRQ handler slave PIC (INT 0x28-0x2F)
; Envoie EOI aux deux PIC et retourne
; ============================================
[GLOBAL default_irq_slave_stub]
default_irq_slave_stub:
    pusha
    mov al, 0x20
    out 0xA0, al
    out 0x20, al
    popa
    iret
