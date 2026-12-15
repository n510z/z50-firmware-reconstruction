/*
 * Reconstruction project — Nikon Z50 C2.60.
 * boot/boot.c — регистрация сервисов при буте и карта модулей прошивки.
 *
 * Boot registrar 0x102f8904 (селектор групп 0x102f8a18) [S/Q v10]:
 *   группа 2 = таблица PTP-операций 0x11387fe0.
 * Каждый модуль при init регистрирует задачи (tk_cre_tsk/tk_sta_tsk),
 * eventflag'и и диспетчеры прерываний (tk_def_int).
 */
#include "tk/tkernel.h"
#include "fw/contexts.h"
#include "fw/ptp.h"

typedef struct boot_group {
    uint32_t group;
    uint32_t ops_table;    /* адрес таблицы модуля */
} boot_group_t;

const boot_group_t boot_groups[] = {
    { 2u, 0x11387fe0u },   /* PTP-операции [S/Q v10] */
    /* остальные группы не перечислены в верифицированных данных */
};

const unsigned boot_group_count = sizeof(boot_groups) / sizeof(boot_groups[0]);

/* Модульные кластеры (по строкам исходников и функциям) — блюпринт §4:
 *   1011/1015 — TG/RAW/ресайзер          1017 — обёртки ядра/libc
 *   101f — capture-сервис (LV!)          1025/1026 — сервис 0x2016 (HDMI/EDID)
 *   1029 — movie-сервис                  102c — MOV-муксер
 *   1032/1034 — PTP                      1036/1038 — HDMI
 *   1053/105x — UI                       100c — capture-диспетчер
 * Полная карта: symbols/modules.json. */

/* Известные объекты-события, создаваемые при буте (RAM):
 *   0xc1d36c40 — блок 0x2016            0xc1d53788 — DisSvD00 (HDMI hotplug/EDID)
 *   0xc255903c — capture (bit 0x20)     0xc1d8811c/0xc1d88288 — IMPMIPU0/1 */

/* Урок серверных поисков: диспетчеры вызываются через runtime-стабы
 * (0x100e3fbe и семейство) — вызовы собираются в RAM, статический xref
 * их не видит: «нет вызовов» != «не вызывается». */
