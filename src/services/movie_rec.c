/*
 * Reconstruction project — Nikon Z50 C2.60.
 * services/movie_rec.c — movie-сервис (старт/стоп записи) и MOV-муксер.
 *
 * Источник: блюпринт §7 п.1, §10.
 *
 * Movie-сервис: 0x10297662 (ctx+0xa0), 0x102977b0 (ctx+0xb2).
 * Качество: 0x1014cdb6 выводит 0x151c и принуждает 1 в 4K; принуждение НЕ
 * снимать (0x1014cdfa — урок S11).
 * Dual-IMP в 4K-записи: условие 0x100ac084 (cfg+0xcc = ctx+0x374):
 *   state[0]==1 && (state[0x492] ∈ {0,1} || (state[0x491]==2 && state[4]==0))
 *   — НЕ от ширины [К S71].
 *
 * Муксер MOV: avc1-писатели 0x102c23c4 / 0x102c2506; шаблоны 0x10645906 (MOV,
 * tmcd 0x106458e4+0x22) / 0x10645969 (MP4); colr 0x102c2700 (ctx+0x4a0/4a4),
 * gama 0x102c2708 (ctx+0x4a8/4ac); файл: ftyp, moov, free, mdat@0x2c0000.
 * pasp-хак: тег 'gama'->'pasp' + возврат значений только для open-gate
 * RAW-геометрии [Q s57_pasp_probe — байт-в-байт].
 */
#include <stdint.h>
#include "fw/buffers.h"

extern void movie_service_start(void *ctx);   /* 0x10297662 */
extern void movie_service_stop(void *ctx);    /* 0x102977b0 */
extern void movie_quality_enforce(void *cfg); /* 0x1014cdb6 */
extern int  imp_dual_condition(const void *cfg); /* 0x100ac084 */

/* Таблица режимов записи 0x106459cc (строки 0–5). Формат записи как у Z30:
 * W, H, timebase, duration, M, N, +0x14 max bps, +0x18 avg bps.
 * ПОЛЯ Z50 НЕ ВЕРИФИЦИРОВАНЫ [S]. */
typedef struct enc_mode_entry {
    uint16_t w;
    uint16_t h;
    uint32_t timebase;
    uint32_t duration;
    uint32_t m;
    uint32_t n;
    uint32_t max_bps;    /* +0x14 */
    uint32_t avg_bps;    /* +0x18 */
} enc_mode_entry_t;

/* Жёсткий потолок битрейта: сток High ~160 Мбит/с [К 2026-11-04].
 * СВИПЫ 180+ НЕ ЗАПУСКАТЬ НИКОГДА. Камерно: 4K NORMAL 134.5, HIGH 167.3 [К]. */
#define ENC_BITRATE_CEIL_MBPS  160u

/* Кодер = аппаратный IP: 0x24070e00 = 0x8000|W; MB-счёт 0x24070c80 [Q/U].
 * SPS/VUI генерирует железо; SAR решается на стороне муксера (pasp). */

/* MOV-структура файла: ftyp, moov, free, mdat@0x2c0000 */
#define MOV_MDAT_OFFSET  0x2c0000u

typedef struct mux_ctx {
    uint32_t _pad00[0x4a0 / 4];
    uint32_t colr_prim;   /* ctx+0x4a0 */
    uint32_t colr_tf;     /* ctx+0x4a4 */
    uint32_t gama_val;    /* ctx+0x4a8 */
    uint32_t gama_flag;   /* ctx+0x4ac */
} mux_ctx_t;

extern void mux_box_setter(mux_ctx_t *ctx, uint32_t box_tag,
                           uint32_t n, const void *box1,
                           uint32_t n2, const void *box2);   /* 0x102c237c */

/* Запись colr+nclc (реконструкция вызова 0x102c2700). */
void mux_write_colr(mux_ctx_t *ctx)
{
    mux_box_setter(ctx, 0x636f6c72u /* 'colr' */, 2u, "nclc", 0u, "");
}

/* pasp-хак open-gate: тег 'gama'(0x67616d61) -> 'pasp'(0x70617370),
 * значения возвращаются только для open-gate RAW-геометрии [Q]. */
#define TAG_GAMA  0x67616d61u
#define TAG_PASP  0x70617370u

uint32_t mux_gama_tag_fixup(uint32_t tag, int open_gate_raw)
{
    if (tag == TAG_GAMA && open_gate_raw) {
        return TAG_PASP;
    }
    return tag;
}
