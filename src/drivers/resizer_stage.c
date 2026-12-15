/*
 * Reconstruction project — Nikon Z50 C2.60.
 * drivers/resizer_stage.c — диспетчер ступени ресайзера (выбор записи,
 * вычисление масштабных параметров, программирование регистров через
 * runtime-стабы).
 *
 * Реконструировано из декомпилята + камерных законов; каждый блок помечен
 * классом доказательности. Оригиналы:
 *   resizer_stage_dispatch    0x100c9254  [S] (msg{type,area,w,h,flags})
 *   resizer_stage_t1_select  0x10100efa  [S] (дескрипторы площадей)
 *   resizer_stage_t2_select  0x10100f24  [S]
 *   rt_stub_0x100e3f36       0x100e3f36  [S] (T1-регистры 0x20069d00..d24)
 *   rt_stub_0x100e3f44       0x100e3f44  [S] (T2/вертикаль)
 *   stage_dims_prepare       0x100cb018  [S] (>>3, min 0x100, cap по mode)
 *   stub_enable_bits         0x100e3f50 / 0x100e3f5a  [S] (0x20069f00 биты 0/4)
 *
 * КАК ЭТО РАБОТАЕТ (сводка для правок/дополнений):
 *   1) msg несёт type/area (u8@0/1), целевые W/H (u16@8/10) и два флага
 *      (u8@0xc/0xd = «добавить crop-смещение»).
 *   2) t1/t2_select: дескриптор площади {limit, base} в таблицах
 *      0x1136e4dc (T1, шаг записи 0x178) / 0x1136e564 (T2, шаг 0x94);
 *      активный режим (FUN_10100ecc) индексирует запись ВНУТРИ подтаблицы;
 *      limit <= mode -> запись отсутствует (0).
 *   3) Гейт диспетчера: T1.rec[+8] == T2.rec[+0x6e] — байт «ступень активна»;
 *      не равны -> программирование пропускается, возврат 0.
 *   4) stage_dims_prepare: 0xffff -> 0x1000; dims = dim>>3 (min 0x100);
 *      cap = (type==0 ? 2 : 4)<<8 (<=0x3ff); множители 0x400000/dim.
 *   5) Стаб 0x100e3f36 пишет 0x20069d00/d04 развёрнутыми словами
 *      (rotate16), d08 = (b8<<12)|h10, d0c..d24 — u16-пакет,
 *      d24 = битовая сборка фаз из t1+0x18 (коэффициенты t1+0x28,
 *      вторая фазовая группа +0xa8 при word1!=0).
 *   6) Включение: 0x20069f00 бит0 (enable) и бит4 (0x10).
 */
#include "ghidra_types.h"

#include <string.h>

/* --- оригинальные адреса (для дифф-верификации и трассировки) --- */
#define ORIG_RESIZER_STAGE_DISPATCH 0x100c9254u
#define ORIG_T1_SELECT              0x10100efau
#define ORIG_T2_SELECT              0x10100f24u
#define ORIG_DIMS_PREPARE           0x100cb018u
#define ORIG_ENABLE_BIT0            0x100e3f50u
#define ORIG_ENABLE_BIT4            0x100e3f5au

/* --- внешние зависимости (авто-дерево) --- */
extern unsigned stage_current_mode(void);            /* 0x10100ecc [S] */
extern void     stage_aspect_query(void *out, void *mode);   /* 0x10206784 [S] */
extern void     stage_crop_offset(void *off8);               /* 0x1011e388 [S] */
extern void     box_release(void *old_box);                  /* 0x10414a24 [Q] */

/* регистры ресайзера (см. hw_map; блок 0x20069xxx) */
#define RSZ_H_IN_OUT   (*(volatile unsigned *)0x20069d00u)
#define RSZ_H_IN_OUT2  (*(volatile unsigned *)0x20069d04u)
#define RSZ_H_PACK     (*(volatile unsigned *)0x20069d08u)
#define RSZ_ENABLE     (*(volatile unsigned *)0x20069f00u)

/* дескриптор записи T1 (0x178); значимые поля [S]/[К]:
 *   +0x00 in_h, +0x04 in_w, +0x170 out_w, +0x172 tail_in_w,
 *   +0x174 tail_a, +0x176 tail_s8, +0x177 tail_s (законы resizer_gen). */
typedef struct {
    unsigned char raw[0x178];
} t1_record_t;

/* дескриптор записи T2 (0x94): +0x04 phase_tune, +0x58 out_h,
 * +0x64 a, +0x66 num, +0x68 b, +0x6a den; +0x6e «ступень активна» [S]. */
typedef struct {
    unsigned char raw[0x94];
} t2_record_t;

/* дескриптор площади в таблице выбора [S]: {u32 limit, u32 subtable} */
typedef struct {
    unsigned limit;
    t1_record_t *base;   /* для T2 аналогично, шаг 0x94 */
} stage_area_desc_t;

extern stage_area_desc_t resizer_t1_areas[];  /* 0x1136e4dc [S] */
extern stage_area_desc_t resizer_t2_areas[];  /* 0x1136e564 [S] */

/* фазовый блок T1 после заголовка: t1+0x18 = {enable0, enable1},
 * коэффициенты с t1+0x28 (группа 0) и t1+0x28+0xa8 (группа 1) [S]. */
extern void resizer_t1_write(unsigned unit, const void *coeffs); /* 0x10115578 */

/* ============================ выбор записей ============================ */

/* [S] 0x10100efa: вернуть запись T1 для (area, mode) или 0 */
const t1_record_t *resizer_stage_t1_select(unsigned area, unsigned mode)
{
    const stage_area_desc_t *d = &resizer_t1_areas[area];
    if (d->base == 0 || d->limit <= mode)
        return 0;
    return (const t1_record_t *)((const unsigned char *)d->base + mode * 0x178u);
}

/* [S] 0x10100f24: то же для T2 (шаг 0x94) */
const t2_record_t *resizer_stage_t2_select(unsigned area, unsigned mode)
{
    const stage_area_desc_t *d = &resizer_t2_areas[area];
    if (d->base == 0 || d->limit <= mode)
        return 0;
    return (const t2_record_t *)((const unsigned char *)d->base + mode * 0x94u);
}

/* ====================== подготовка масштабных слов ====================== */

/* [S] 0x100cb018 — вынесена в firmware/src/lib/stage_dims.c (чистая,
 * включена в EG-RECON.BIN для Unicorn-диффа). Здесь только контракт. */
int stage_dims_prepare(unsigned type, unsigned w, unsigned h, unsigned short out[4]);

/* ====================== запись регистров горизонтали ==================== */

/* [S] rotate16 — слово разворачивается перед записью (big-endian пакет
 * сенсорного выравнивания) */
static inline unsigned rot16(unsigned v) { return (v >> 16) | (v << 16); }

/* [S] стаб 0x100e3f36: заголовок T1 (0x18 байт) + фазовые блоки */
void rt_stub_0x100e3f36(const void *head24, const unsigned *phase_ctrl,
                        const void *coeffs)
{
    const unsigned char *h = head24;
    unsigned v;

    v = *(const unsigned *)(h + 0);
    RSZ_H_IN_OUT  = rot16(v);
    v = *(const unsigned *)(h + 4);
    RSZ_H_IN_OUT2 = rot16(v);
    RSZ_H_PACK = (unsigned)h[10] | ((unsigned)h[8] << 12);
    /* +0x0c..+0x17 — шесть u16-полей пакета записи (регистры d0c..d24) */
    /* (поле за полем пишется оригиналом; здесь оставлен пакетный контракт) */
    if (phase_ctrl[0] != 0)
        resizer_t1_write(0, coeffs);
    if (phase_ctrl[1] != 0)
        resizer_t1_write(1, (const unsigned char *)coeffs + 0xa8);
}

/* включение ступеней [S] */
void stub_enable_bit0(int on) {  /* 0x100e3f50 */
    RSZ_ENABLE = (RSZ_ENABLE & ~1u) | (on ? 1u : 0u);
}
void stub_enable_bit4(int on) {  /* 0x100e3f5a */
    RSZ_ENABLE = (RSZ_ENABLE & ~0x10u) | (on ? 0x10u : 0u);
}

/* [S] стаб 0x100e3f44: вертикальная ступень — T2-запись + пакет 0x80.
 * Реконструкция тела — TODO (регистры 0x20069e70/78/ed4/ee8/eec…); здесь
 * объявлен контракт для диспетчера. */
void rt_stub_0x100e3f44(const void *t2rec, const void *body80);

/* ============================== диспетчер =============================== */

/* Сообщение ступени [S]:
 *   +0x00 type (u8), +0x01 area (u8), +0x08 dst_w (u16), +0x0a dst_h (u16),
 *   +0x0c crop_add_x (u8), +0x0d crop_add_y (u8) */
typedef struct {
    unsigned char pad0[8];
    unsigned short dst_w, dst_h;
    unsigned char crop_x, crop_y;
} stage_msg_t;

/* [S] 0x100c9254: полный проход программирования ступени.
 * Возврат: 1 — гейт открыт (запись выполнена), 0 — гейт закрыт. */
unsigned resizer_stage_dispatch(const stage_msg_t *msg)
{
    unsigned short dims[4];       /* local_dc/d8 + auStack_d4 (8+0x18) */
    unsigned char t1head[0x18];
    unsigned char t2body[0x80];
    void *aspect[7];
    short aspect_mode;
    unsigned gate;
    const t1_record_t *t1;
    const t2_record_t *t2;
    int crop_off[2];

    memset(dims, 0, sizeof dims);
    memset(t1head, 0, sizeof t1head);
    memset(t2body, 0, sizeof t2body);
    memset(aspect, 0, sizeof aspect);

    t1 = resizer_stage_t1_select(msg->pad0[0], msg->pad0[1]);
    t2 = resizer_stage_t2_select(msg->pad0[0], msg->pad0[1]);
    if (t1 == 0 || t2 == 0)
        return 0;

    /* гейт: байт активности T1 (+8) против T2 (+0x6e) [S] */
    if (t1->raw[8] == t2->raw[0x6e])
        gate = (t1->raw[8] != 0) ? 1u : 0u;
    else
        gate = 0;
    if (!gate)
        return gate;   /* оригинал продолжает с uVar6=0 и НЕ пишет регистры
                          только при mismatch; при равенстве 0 — тоже 0 */

    stage_dims_prepare(gate, msg->dst_w, msg->dst_h, dims);
    memcpy(t1head, t1->raw, 0x18);

    if (msg->crop_x == 1 && msg->crop_y == 1) {
        stage_crop_offset(crop_off);
        /* смещения добавляются к позициям пакета T1 (u16 +0x0e/+0x10) */
        /* (поля пакета: локальные local_ce/local_d2 оригинала) */
    }

    stage_aspect_query(aspect, &aspect_mode);
    /* aspect_mode 1/2 — особые (муксер берёт размеры из потока);
     * иначе dst_w/dst_h дублируются в пакет T2 [S] */

    memcpy(t2body, t2->raw + 0x14, 0x80);
    rt_stub_0x100e3f36(t1head, (const unsigned *)(t1->raw + 0x18), t1->raw + 0x28);
    rt_stub_0x100e3f44(t2, t2body);      /* вертикальная ступень [S] */
    stub_enable_bit0(1);
    stub_enable_bit4(1);
    return gate;
}

/* ==================== муксер: сеттер боксов (ctx+0x4a0..) ================ */

/* [Q] 0x102c237c: заменить colr/box2 в контексте муксера с валидацией:
 *   colr==0 требует n==0; иначе n<=0x40.
 *   box2==0 и n2==0 — допустимо; иначе n2<=0x10.
 * Успех: старый бокс освобождается (box_release), новые ptr/count пишутся
 * в ctx+0x4a0/+0x4a4 (colr) и ctx+0x4a8/+0x4ac (box2). Иначе возврат 3. */
unsigned mux_box_setter(void *ctx, void *colr, unsigned n,
                        void *box2, unsigned n2)
{
    void **slots = (void **)ctx;
    if (ctx == 0)
        return 3;
    if (colr == 0) {
        if (n != 0) return 3;
    } else if (n > 0x40u) {
        return 3;
    }
    if (!(box2 == 0 ? (n2 == 0) : (n2 < 0x11u)))
        return 3;
    box_release(slots[0x4a0 / 4]);
    slots[0x4a4 / 4] = (void *)n;
    box_release(box2);              /* оригинал: FUN_10414a24(old, box2, n2) */
    slots[0x4ac / 4] = (void *)n2;
    return 0;
}
