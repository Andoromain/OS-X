/*
 * linker.ld - Script de liaison pour MyOS
 *
 * Indique au linker :
 * - Où placer le code en mémoire (0x1000, là où le bootloader le charge)
 * - Dans quel ordre organiser les sections
 */

ENTRY(_start)

SECTIONS {
    /* Le kernel est chargé à 0x1000 par le bootloader */
    . = 0x1000;

    .text : {
        *(.text)        /* Code exécutable */
    }

    .rodata : {
        *(.rodata)      /* Constantes (strings, etc.) */
    }

    .data : {
        *(.data)        /* Variables initialisées */
    }

    .bss : {
        *(.bss)         /* Variables non-initialisées */
    }
}
