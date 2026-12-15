/*
 * Reconstruction project — Nikon Z50 C2.60.
 * platform/linker.ld — карта памяти EG для от-источника сборки.
 *
 * ФАКТЫ [К/Q/S]:
 *   - EG грузится на 0x10020000, размер образа ~0x1E00000 (до 0x12000000);
 *   - запись CPU в регион EG невозможна (Data abort DFSR 0x81d);
 *   - код: 0x10020000-0x10560000, 0x119e0000-0x11c00000;
 *   - таблицы/данные: 0x10560000-0x119e0000, строки до 0x11e0xxxx;
 *   - аппенд-зона за концом модуля грузится вместе с EG [К S20];
 *   - RAM: 0x80000000-0xbfffffff (+ рабочие до 0xd1000000);
 *   - 2 ядра Cortex-A15, Thumb-2, GIC 0x2c000000 (256 линий).
 *
 * ВНИМАНИЕ: побайтовая пересборка EG из C невозможна (блюпринт §1, Путь A).
 * Этот скрипт описывает ЦЕЛЕВОЙ адрес загрузки для экспериментальной
 * от-источника сборки; аппаратно-безопасный путь — бинарный базис + патч-слой
 * (Путь B, скрипты build_* в emulator/tools).
 */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_eg_start)

MEMORY
{
    EG_CODE (rx)  : ORIGIN = 0x10020000, LENGTH = 0x05400000  /* 0x10020000-0x10560000 */
    EG_DATA (rw)  : ORIGIN = 0x10560000, LENGTH = 0x14800000  /* 0x10560000-0x11e00000 */
    EG_CODE2(rx)  : ORIGIN = 0x119e0000, LENGTH = 0x02200000  /* 0x119e0000-0x11c00000 */
    RAM     (rwx) : ORIGIN = 0x80000000, LENGTH = 0x51000000  /* ..0xd1000000 */
}

SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) } > EG_CODE
    .rodata : { *(.rodata*) *(.constdata*) } > EG_CODE

    .data : {
        *(.data*)
        *(resizer_t1_table)   /* 0x1136e4dc — при точной сборке класть по адресу */
        *(resizer_t2_table)   /* 0x1136e564 */
    } > EG_DATA

    .bss (NOLOAD) : { *(.bss*) *(COMMON) } > RAM

    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) }
}
