[BITS 32]
[EXTERN kernel_main]

; ============================================
; Point d'entrée du kernel
; Le bootloader saute ici après le passage en 32-bit
; On appelle kernel_main() écrit en C
; ============================================

section .text
    global _start

_start:
    call kernel_main    ; Appeler notre kernel C
    jmp $               ; Si kernel_main retourne, boucle infinie
