/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/recon.ld — линковка собираемого из исходников образа EG-RECON.
 *
 * Память модели QEMU (nikon-z50-display, nikon-z30.c):
 *   EG ROM  0x10020000..0x12200000 (0x2200000) — образ грузится сюда;
 *   RAM     0xc1800000..0xc7a00000             — data/BSS/стек.
 * Вход: ARM-режим на 0x10020000 (сток: 0xEA002F20 = B +0xBC80 [S]).
 */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_vector_start)

MEMORY
{
    EG  (rx)  : ORIGIN = 0x10020000, LENGTH = 0x2200000
    RAM (rwx) : ORIGIN = 0xc1800000, LENGTH = 0x1000000
}

__stack_top = ORIGIN(RAM) + LENGTH(RAM) - 0x1000;

SECTIONS
{
    . = ORIGIN(EG);

    .vectors : {
        KEEP(*(.vectors))
    } > EG

    .text : {
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > EG

    .data : {
        *(.data*)
        . = ALIGN(4);
    } > RAM AT> EG
    __data_load = LOADADDR(.data);

    .bss (NOLOAD) : {
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
    } > RAM

    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }
}
