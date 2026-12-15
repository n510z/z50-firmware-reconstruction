/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/recon_v2.ld — EG-RECON v2: T-Kernel 2.0 (из исходников) + our main.
 *
 * Память модели (nikon-z50-display / nikon-z30.c):
 *   EG ROM  0x10020000..0x12220000 (0x2200000) — образ;
 *   RAM     0xc1800000..0xc7a00000 (0x6200000) — data/BSS/стеки.
 *   SCArea (EIT + scinfo) — фикс. 0xc3700000 (см. sysinfo_depend.h z50a15).
 * Вход: ARM 0x10020000; VBAR ставит start_v2.S.
 */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_vector_start)

MEMORY
{
    EG  (rx)  : ORIGIN = 0x10020000, LENGTH = 0x2200000
    RAM (rwx) : ORIGIN = 0xc1800000, LENGTH = 0x2000000
}

/* стеки (SVC — системный стек ядра; остальные по 1 КБ) */
__scarea_start  = 0xc3700000;
__scarea_end    = 0xc3700800;   /* intvec[256] + scinfo */

__svc_stack_top = 0xc3710000;
__fiq_stack_top = __svc_stack_top - 0x400;
__irq_stack_top = __fiq_stack_top - 0x400;
__abt_stack_top = __irq_stack_top - 0x400;
__und_stack_top = __abt_stack_top - 0x400;

SECTIONS
{
    . = ORIGIN(EG);

    .vectors : {
        KEEP(*(.vectors))
    } > EG

    .text : {
        *(.text.startup)
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > EG

    .data : {
        __data_start = .;
        *(.data*)
        . = ALIGN(4);
        __data_end = .;
    } > RAM AT> EG
    __data_load = LOADADDR(.data);

    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM

    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }
}
