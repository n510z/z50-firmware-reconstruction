/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/sensor_modes.h — режимы сенсора и типы запросов.
 * Источник: блюпринт §6.1 [К S22] — подтверждено на камере.
 *
 * Цепочка выбора режима:
 *   sensor_mode_request_entry 0x1010d050
 *     -> sensor_request_type_build 0x1011e0cc (msg[0],[1],[5],[3],[2])
 *     -> [0xc18fae0c][0] (sensor_req_ctx)
 *     -> sensor_request_column 0x1011b8e6
 *     -> таблица запросов 0x119a9f2e (данные)
 *     -> режим сенсора 0..23
 *     -> sensor_mode_record_copy 0x1011b74c: копия 0x50 байт из
 *        драйвер-блоба [0xc18faf34+0x14]+0x8d0 (блоб НЕ в EG, в NOR!)
 *     -> sensor_mode_apply_glue 0x100e4866
 *     -> tg_config_write 0x100d97bc (TG-регистры).
 */
#ifndef RECON_SENSOR_MODES_H
#define RECON_SENSOR_MODES_H

#include <stdint.h>

/* Request types (типы запросов) */
enum sensor_request_type {
    SREQ_PHOTO_LV_0     = 0,   /* фото-LV */
    SREQ_PHOTO_LV_1     = 1,   /* фото-LV */
    SREQ_PHOTO_LV_2     = 2,   /* фото-LV */
    SREQ_PHOTO_LV_3     = 3,   /* фото-LV */
    SREQ_PHOTO_LV_4     = 4,   /* фото-LV */
    SREQ_MOVIE_4K       = 5,   /* 4K movie */
    SREQ_MOVIE_1080P30  = 6,   /* 1080p30 */
    SREQ_MOVIE_120P     = 7,   /* 120/100p */
    SREQ_PHOTO_LV_RO    = 8,   /* фото-LV readout (тип 3 фото-геометрии) */
    SREQ_MOVIE_4K_ALT   = 9,   /* 4K */
};

/* Режимы сенсора 0..23 (полуслова записи: 28=ширина, 12=высота) [К S22] */
enum sensor_mode_id {
    SMODE_5600x3728_A   = 1,
    SMODE_5600x3728_B   = 3,
    SMODE_5600x3728_C   = 5,
    SMODE_5600x3728_D   = 7,
    SMODE_5600x3728_E   = 9,
    SMODE_5600x3728_F   = 11,
    SMODE_5600x3728_4KT = 21,  /* 5600x3728 с 4K-таймингом */
    SMODE_5600x3174     = 13,  /* 4K */
    SMODE_5600x1058_A   = 15,  /* 1080p */
    SMODE_5600x1058_B   = 17,  /* 1080p */
    SMODE_1864x1242     = 19,  /* фото-LV */
    SMODE_1864x124_A    = 22,  /* 120p-класс */
    SMODE_1864x124_B    = 23,  /* 120p-класс */
};

/* Запись режима сенсора: 0x50 байт из драйвер-блоба (layout: полуслова
 * ширины/высоты подтверждены; остальные поля — регистровые последовательности). */
typedef struct sensor_mode_record {
    uint16_t raw[0x28];   /* 0x50 байт; [14]=ширина(полуслово 28), [6]=высота(12) */
} sensor_mode_record_t;   /* [К] ширина: полуслово 28, высота: 12 */

/* Блоки настроек blob2 (по типу запроса; селектор 0x1011b69a, tbb 0x1011b6c0).
 * blob2 = послучайная калибровка чёрного уровня по колонкам (LE16, rev16),
 * НЕ регистры окна [К S46]. Блоб в NOR, в EG не входит. */
typedef struct blob2_block_offset {
    uint32_t req_mask;      /* типы запросов */
    uint32_t offset;        /* смещение внутри blob2 */
    uint32_t size;          /* размер (req 8 = 0x1d80 при блоке 0x5860) */
} blob2_block_offset_t;
/* данные: req 0/2 +0xae3c0; 1 +0xb3c20; 3 +0xb9480; 4/9 +0xbece0; 5 +0xc4540;
 *         6 +0xc9da0; 7 +0xcf600; 8 +0xd4e60 (блок 0x5860). */

/* Serial ch8: окно (регистр 0x0000, 24-полусловный кадр) [К S48]
 * LE16 на data+10 = первая строка, data+12 = число строк:
 *   фото-LV 106/1132; 4K 308/3174; 1080p 308/1058.
 * Правило Байер-фазы: старт окна ЧЁТНЫЙ (нечётный 31 = маджента и полосы) [К].
 * fps НЕ задаётся сенсором (4K: инвариант 24p/30p, единственный меняющийся
 * регистр 0x0a2b — AE-подобный) [К]. */
#define CH8_WINDOW_START(data)   (*(uint16_t *)((data) + 10))
#define CH8_WINDOW_LINES(data)   (*(uint16_t *)((data) + 12))

/* Экспозиционная группа (13 регистров на кадр, скипается в журналах) */
static const uint16_t CH8_EXP_GROUP[13] = {
    0x0003, 0x0007, 0x001d, 0x002c, 0x0040, 0x0056,
    0x0402, 0x0408, 0x059c, 0x0880, 0x0893, 0x08bd, 0x08bf
};

#endif /* RECON_SENSOR_MODES_H */
