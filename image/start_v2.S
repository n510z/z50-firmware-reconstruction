/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/start_v2.S — вход EG-RECON v2: T-Kernel 2.0 из официальных исходников.
 *
 * Отличия от v1 (start.S): после парковки CPU1 настраиваем режимы/стеки,
 * ставим VBAR на таблицу ядра (vectors.S) и уходим в t_kernel_main().
 * Контракты [S]: CPU стартует в ARM на 0x10020000 (generic loader);
 * MPIDR бит0 = CPU1 (SMP-урок S19); svc#6 = штатный SWI_SVC T-Kernel 2.0.
 */
.syntax unified

.arm
.section .vectors, "ax", %progbits
.global _vector_start
_vector_start:
    b   _start_kernel           /* 0x10020000 — reset */
    b   _start_kernel
    b   _start_kernel
    b   _start_kernel
    b   _start_kernel
    .word 0
    .word 0
    b   _start_kernel

.arm
.section .text.startup, "ax", %progbits
.global _start_kernel
.type _start_kernel, %function
_start_kernel:
    /* второе ядро — паркуем (SMP-урок S19) */
    mrc p15, 0, r0, c0, c0, 5
    tst r0, #1
    bne park_cpu1_v2

    /* SVC-режим (мы уже в SVC), sp = системный стек ядра */
    ldr sp, =__svc_stack_top

    /* IRQ/ABT/UND/FIQ стеки: по 1 КБ ниже системного (режимы по очереди) */
    msr cpsr_c, #0xD1           /* FIQ mode, irq/fiq disabled */
    ldr sp, =__fiq_stack_top
    msr cpsr_c, #0xD2           /* IRQ mode */
    ldr sp, =__irq_stack_top
    msr cpsr_c, #0xD7           /* ABT mode */
    ldr sp, =__abt_stack_top
    msr cpsr_c, #0xDB           /* UND mode */
    ldr sp, =__und_stack_top
    msr cpsr_c, #0xD3           /* SVC mode */

    ldr r0, =vectors_start
    mcr p15, 0, r0, c12, c0, 0  /* VBAR */
    isb

    /* системная общая область (SCArea) — обнулить (EIT-таблица + scinfo) */
    ldr r0, =__scarea_start
    ldr r1, =__scarea_end
    mov r2, #0
1:  cmp r1, r0
    strlo r2, [r0], #4
    blo 1b

    /* данные из ROM -> RAM (скрипт даёт __data_load/__data_start/__data_end) */
    ldr r0, =__data_load
    ldr r1, =__data_start
    ldr r2, =__data_end
2:  cmp r1, r2              /* пока start < end: копируем слово */
    ldrlo r3, [r0], #4
    strlo r3, [r1], #4
    blo 2b

    /* обнулить .bss */
    ldr r1, =__bss_start
    ldr r2, =__bss_end
    mov r3, #0
3:  cmp r1, r2              /* пока start < end: пишем ноль */
    strlo r3, [r1], #4
    blo 3b

    /* t_kernel_main(inittask) — официальный старт T-Kernel 2.0 */
    ldr r0, =init_task
    ldr lr, =park_here
    ldr pc, =t_kernel_main

park_here:
    /* сюда не возвращаются (force_dispatch), но на всякий случай — park */
    wfi
    b   park_here

park_cpu1_v2:
    wfe
    b   park_cpu1_v2

.pool

/* inittask описан в kernel_main.c (внешняя связь) */
.global init_task
