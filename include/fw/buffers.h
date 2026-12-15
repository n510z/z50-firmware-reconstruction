/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/buffers.h — аллокатор буферов, пулы, тайлы IMP, RAM-объекты.
 * Источник: блюпринт §7 п.6, §9, §15.
 */
#ifndef RECON_BUFFERS_H
#define RECON_BUFFERS_H

#include <stdint.h>

/* Реестр аллокатора 0x100e4dcc; таблица пулов 0x100e4db6 (статическая копия 0x1136a958).
 * Шаг записи 0x68 байт на id; слова (в полусловах записи — см. блюпринт):
 *   [1] base, [2] pool bytes, [3] slot bytes, [5] count, [7] desc size.
 * in-use указатели есть НЕ у всех id.
 * УРОК S26: НИКОГДА не вызывать аллокатор из логгера (задача создаётся, не стартует). */
typedef struct buffer_pool_entry {
    uint32_t w[0x68 / 4];   /* +0x00: [1] base, [2] pool bytes, [3] slot bytes,
                             * [5] count, [7] desc size (индексы слов) */
} buffer_pool_entry_t;

/* Живые кадры НЕ ходят через пулы 0x1b/0x20 [К S29–S32]:
 *   0x1b = 2 слота по 0x1105800 (3984x2240x2);
 *   живой путь = IMP out-channel 0x20069a00 (слоты 0x82800000 шаг 0x11a8000, 4K 4000px stride 6000)
 *   + канал 0x20069300 (слоты 0x87cb1400 шаг 0x353a00). */

/* Тайлы IMP: 0x100bc20a(desc{+0 type,+4 W}, dual, out{first,mid,last,overlap,n}) */
typedef struct imp_tile_out {
    uint16_t first;
    uint16_t mid;
    uint16_t last;
    uint16_t overlap;   /* 40 */
    uint16_t n;         /* число тайлов */
} imp_tile_out_t;

/* Пост-ISP геометрия: таблица полуслов 0x113691e0..0x11369580:
 *   FHD  1862x1050 -> 1856x1044 -> 1920x1080
 *   фото 1390x928  -> 1388x926  -> 1920x1280
 * Читатели: 0x10125248 (crop), 0x10126074 (буферы 0x1b/0x20/0x2c — выбор по
 * флагам состояния, НЕ по типу [0x1402]), 0x101271c4 (вход кодера, по video size). */

/* Таблица размеров видео 0x1136b184 (+4*code: 720p/1080p/4K; дубли 0x1136b1b8/0x1136b1ac) */
enum video_size_code {
    VSIZE_720P = 0,
    VSIZE_1080P = 2,
    VSIZE_4K = 7,       /* PTP D0A0: 0=4K30, 2=4K24, 7=1080p30 (код ≠ порядок) */
};

#endif /* RECON_BUFFERS_H */
