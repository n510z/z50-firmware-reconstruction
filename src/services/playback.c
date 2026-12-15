/*
 * Reconstruction project — Nikon Z50 C2.60.
 * services/playback.c — контракт playback→preview-пути ресайзера (П4).
 *
 * Оригиналы [S]:
 *   плеер            services/playback (1395 файлов; задача FUN_1038fa86
 *                    «—», создана через task_create_helper, ctsk 0xc1f13608)
 *   мастер-конфигуратор ступеней  FUN_100c95f4 (services/capture): ветки по
 *                    битам param_1 → resizer_stage_dispatch(0x100c9254)
 *   выбор записи     t1_select 0x10100efa / t2_select 0x10100f24 c TBB-
 *                    фильтром mode 0x10100ecc [Q: 90+90 diff-кейсов]
 *   заливка заглушки 0x0E900000=(3728<<16)|0 в блок 0x20069d04..efc при
 *                    входе в playback-wide [К: s112-p4-register-analysis]
 *
 * Механика П4 [К+С, docs/P4-TABLE-MAP-RU.md]:
 *   1. вход в playback: блок конфигурации ресайзера ЗАЛИВАЕТСЯ заглушкой;
 *   2. валидная конфигурация не применяется: mode-фильтр (области
 *      2/7/0xb/0xd/0xe/0x10 дают mode 0 всегда; иначе mode>=count) →
 *      t1/t2_select → 0 → гейт закрыт → регистры остаются заглушкой;
 *   3. дисплей читает буферы → мусор (зелень/фиолет [П]).
 *
 * Кандидат B патча (код-спецификация; бинарная правка через
 * tools/patch_p4_playback.py после камерной трассы): при закрытом гейте
 * вернуть БЛИЖАЙШУЮ живую превью-запись (области 5/7/9/11 — 1058-высота,
 * T1 base + mode*0x178) вместо 0 — превью оживает для всех режимов.
 * Риск: трогает все пути выбора; необходима камерная валидация.
 */
#include <stdint.h>

typedef struct {
    uint32_t base;   /* первая запись [S] */
    uint32_t count;  /* число записей [S] */
} stage_area_desc_t;

#define T1_AREAS ((const stage_area_desc_t *)0x1136e4dcu)
#define T2_AREAS ((const stage_area_desc_t *)0x1136e564u)

#define T1_STRIDE 0x178u
#define T2_STRIDE 0x094u

/* [S: 0x10100ecc TBB-фильтр] — дифф 90+90 байт-в-байт */
unsigned playback_mode_filter(unsigned area, unsigned mode)
{
    switch (area) {
    case 0: case 3: case 0xf:
        return (mode == 4) ? 1 : mode;
    case 2: case 7: case 0xb: case 0xd: case 0xe: case 0x10:
        return 0;
    case 4: case 5: case 6: case 8: case 9: case 0xa: case 0xc:
        return (mode == 2) ? 0 : mode;
    default:
        return mode;
    }
}

/* [S: 0x10100efa] оригинал: 0 при закрытом гейте */
unsigned playback_t1_select_stock(unsigned area, unsigned mode)
{
    const stage_area_desc_t *d = &T1_AREAS[area];
    unsigned m = playback_mode_filter(area, mode);
    if (d == (const stage_area_desc_t *)0 || d->count <= m)
        return 0;
    return d->base + m * T1_STRIDE;
}

/* [ПАТЧ-КДИДАТ B, [ГИПОТЕЗА]] — «оживление» превью: вместо 0 вернуть
 * первую запись той же области (это 1058-превью для областей 5/7/9/11;
 * для 2/7/0xb/0xd/0xe/0x10 фильтр всегда 0 → вернётся запись[0]).
 * НЕ линкуется в образ — спецификация для patch-скрипта. */
unsigned playback_t1_select_livewide(unsigned area, unsigned mode)
{
    const stage_area_desc_t *d = &T1_AREAS[area];
    unsigned m = playback_mode_filter(area, mode);
    if (d == (const stage_area_desc_t *)0)
        return 0;
    if (d->count > m)
        return d->base + m * T1_STRIDE;
    if (d->count > 0 && d->base != 0)
        return d->base;              /* первая запись вместо 0 */
    return 0;
}

/* Сигнатура заглушки: слово (3728<<16)|0 [К] */
unsigned playback_null_rect(void) { return 0x0E900000u; }
