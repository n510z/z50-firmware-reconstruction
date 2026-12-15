/*
 * Reconstruction project — Nikon Z50 C2.60.
 * drivers/resizer.c — полифазный ресайзер: применение таблиц T1/T2.
 *
 * Источник законов: блюпринт §8 — все [К] (камера), модель воспроизводит [Q].
 *
 * Диспетчер ступеней: resizer_stage_dispatch 0x100c9254 (msg{type,area})
 *   -> resizer_stage_t1_select 0x10100efa (таблица 0x1136e4dc)  — горизонталь
 *   -> resizer_stage_t2_select 0x10100f24 (таблица 0x1136e564)  — вертикаль
 *   -> runtime-стабы 0x100e3f36/0x100e3f44
 *   -> resizer_t1_write 0x10115578(unit, rec+0xd0) / resizer_t2_write 0x10115704.
 */
#include "ghidra_types.h"
#include "fw/resizer_tables.h"
#include "hw/hw_map.h"

/* таблицы записей (данные EG) */
extern resizer_t1_record_t resizer_t1_table[];   /* 0x1136e4dc */
extern resizer_t2_record_t resizer_t2_table[];   /* 0x1136e564 */

extern void resizer_t1_write(unsigned unit, const void *block);  /* 0x10115578 */
extern void resizer_t2_write(unsigned unit, const void *rec);    /* 0x10115704 */
extern void resizer_cfg_write(const void *cfg);                  /* 0x10115254 -> 0x20069514..28 */

/* Подтверждённые шаги вертикали [К]: num/den с P = den/gcd(den,2) фазами.
 * Аппаратура принимает P ∈ {1,3,4,5}; 7 фаз -> СТОП (сигнатура S53). */
static const struct { uint16_t num, den; } RSZ_STEPS_OK[] = {
    {1,1},{4,1},{4,3},{3,2},{2,1},{7,5},{13,8},{8,5},{9,2},
};

/* Подтверждённые b-пары (out_w, b) [К]:
 *   (4000, 492/280/…окно 280–506), (3446, 738/1392), 1080p (1400, 1195).
 * НЕИЗВЕСТНАЯ пара -> отказ: isp_failure=5, стоп через 8 строк (S63–S72). */

/* Программирование вертикальной ступени — реконструкция контракта регистров.
 * Регистры живые [К]:
 *   RSZ_PHASE_A = a<<16 | num
 *   RSZ_PHASE_B = b<<16 | den<<1 | flag
 *   RSZ_IN_H, RSZ_OUT_H, RSZ_WIDTHS (out|in), RSZ_FRAME_SIZE = out W*H*1.5. */
int resizer_apply_vertical(unsigned unit, uint16_t out_w,
                           uint16_t in_h, uint16_t out_h,
                           uint16_t num, uint16_t den,
                           uint16_t a, uint16_t b)
{
    /* P фаз: den/gcd(den,2); отказ на запрещённых значениях */
    unsigned p = den >> __builtin_ctz(den | 1u);  /* den / gcd(den,2) при den нечётном = den */
    if (p != 1u && p != 3u && p != 4u && p != 5u) {
        return -1;                            /* 7 фаз = стоп [К S53] */
    }

    mmio_w32(RSZ_IN_H,    in_h);
    mmio_w32(RSZ_OUT_H,   out_h);
    mmio_w32(RSZ_PHASE_A, ((uint32_t)a << 16) | num);
    mmio_w32(RSZ_PHASE_B, ((uint32_t)b << 16) | ((uint32_t)den << 1) | 0u);

    /* размер кадра: out W * out H * 1.5 (Bayer 12-bit упакованный) */
    mmio_w32(RSZ_FRAME_SIZE, (uint32_t)out_w * out_h * 3u / 2u);
    return 0;
}

/* Горизонтальная ступень: таблица T1, писатель берёт блок rec+0xd0. */
void resizer_apply_horizontal(unsigned unit, unsigned rec_index)
{
    resizer_t1_record_t *rec = &resizer_t1_table[rec_index];
    resizer_t1_write(unit, (const unsigned char *)rec + 0xd0);
}

/* Вертикальная ступень: таблица T2, писатель копирует по 24 байта коэф-тов
 * на блок (цикл r5 = 0..0x18). */
void resizer_apply_vertical_table(unsigned unit, unsigned rec_index)
{
    resizer_t2_write(unit, &resizer_t2_table[rec_index]);
}
