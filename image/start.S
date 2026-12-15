/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/start.S — вход собираемого из исходников образа EG-RECON.
 *
 * Факт из стока [S]: первые байты z50-eg-stock.bin = 20 2f 00 ea
 *   0xEA002F20 = ARM-mode `B +0xBC80` → 0x1002BC88, далее нулевые слоты векторов.
 * CPU стартует в ARM-режиме на 0x10020000 (generic loader задаёт PC per-CPU),
 * затем сток переключается в Thumb. Повторяем эту схему честно: векторная
 * строка в ARM-режиме, переключение в Thumb, парковка второго ядра (SMP,
 * урок S19 — не писать разделяемое состояние из случайного контекста).
 */
.syntax unified

.arm
.section .vectors, "ax", %progbits
.global _vector_start
_vector_start:
    b   arm_entry               /* 0x10020000 — reset [S: у стока B 0x1002BC88] */
    b   arm_entry               /* 0x10020004 — undefined */
    b   arm_entry               /* 0x10020008 — swi */
    b   arm_entry               /* 0x1002000c — prefetch abort */
    b   arm_entry               /* 0x10020010 — data abort */
    .word 0                     /* 0x10020014 — reserved (как в стоке) */
    .word 0                     /* 0x10020018 */
    b   arm_entry               /* 0x1002001c — irq */

arm_entry:
    /* Второе ядро паркуем сразу: mrc MPIDR, бит0 = номер ядра */
    mrc p15, 0, r0, c0, c0, 5
    tst r0, #1
    bne park_cpu1

    ldr sp, =__stack_top
    ldr r0, =c_entry            /* функция в Thumb; bx выставит T */
    bx  r0

park_cpu1:
    wfe
    b   park_cpu1

.thumb
.section .text
.global c_entry
.type c_entry, %function
c_entry:
    bl   recon_main             /* C main (selftest.c): пишет recon_results */
    bl   recon_checkpoint       /* паркинг-петля = чекпоинт верификатора */
.size c_entry, . - c_entry
