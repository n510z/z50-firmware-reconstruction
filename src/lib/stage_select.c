/*
 * Reconstruction project — Nikon Z50 C2.60.
 * lib/stage_select.c — выбор записей ступеней ресайзера [S].
 *
 * Оригиналы (Thumb):
 *   resizer_stage_mode_filter 0x10100ecc — TBB-фильтр (area,mode)->mode:
 *     area 0/3/0xf: mode 4 -> 1; area 2/7/0xb/0xd/0xe/0x10: -> 0;
 *     area 4/5/6/8/9/0xa/0xc: mode 2 -> 0; иначе mode как есть;
 *     area >= 0x11: без изменений.
 *   t1_select 0x10100efa: m=filter(area,mode); d=&areas[area];
 *     d==0 || d->count<=m -> 0; иначе d->base + m*0x178.
 *   t2_select 0x10100f24: то же, таблица +0x88, шаг 0x94.
 * Таблицы дескрипторов {u32 base, u32 count}: T1 0x1136e4dc, T2 0x1136e564.
 * «0» = гейт закрыт, регистры ступени не пишутся (механика П4).
 *
 * Включается в EG-RECON.BIN для Unicorn-диффа (verify_recon REGISTRY).
 */
#include <stdint.h>

typedef struct {
    uint32_t base;   /* указатель на первую запись [S: word0] */
    uint32_t count;  /* число записей [S: word1] */
} stage_area_desc_t;

#define T1_AREAS ((const stage_area_desc_t *)0x1136e4dcu)
#define T2_AREAS ((const stage_area_desc_t *)0x1136e564u)

unsigned resizer_stage_mode_filter(unsigned area, unsigned mode)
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

unsigned resizer_stage_t1_select(unsigned area, unsigned mode)
{
    const stage_area_desc_t *d = &T1_AREAS[area];
    unsigned m = resizer_stage_mode_filter(area, mode);
    if (d == (const stage_area_desc_t *)0 || d->count <= m)
        return 0;
    return d->base + m * 0x178u;
}

unsigned resizer_stage_t2_select(unsigned area, unsigned mode)
{
    const stage_area_desc_t *d = &T2_AREAS[area];
    unsigned m = resizer_stage_mode_filter(area, mode);
    if (d == (const stage_area_desc_t *)0 || d->count <= m)
        return 0;
    return d->base + m * 0x94u;
}
