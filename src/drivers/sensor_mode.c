/*
 * Reconstruction project — Nikon Z50 C2.60.
 * drivers/sensor_mode.c — выбор режима сенсора и serial-канал ch8.
 *
 * Верифицированная цепочка (блюпринт §6.1; [К S22] — подтверждено камерой):
 *
 *   sensor_mode_request_entry   0x1010d050
 *     -> sensor_request_type_build 0x1011e0cc   (msg[0],[1],[5],[3],[2])
 *     -> sensor_req_ctx 0xc18fae0c [0]          (request type)
 *     -> sensor_request_column  0x1011b8e6      (колонка)
 *     -> таблица запросов       0x119a9f2e      (данные EG)
 *     -> режим сенсора 0..23
 *     -> sensor_mode_record_copy 0x1011b74c     (копия 0x50 из блоба
 *        [sensor_ctx+0x14] + 0x8d0 — блоб в NOR, НЕ в EG)
 *     -> sensor_mode_apply_glue 0x100e4866
 *     -> tg_config_write        0x100d97bc      (TG-регистры)
 *
 * Сserial-канал ch8 (наполнитель FIFO 0x1006990c):
 *   ctx: +0x28 буфер-полусловия, +0x2c счётчик, +0x30 индекс, +0x1c регистр данных
 *   порт данных 0x2c0a0800; формат кадра: 0x81, addr_hi, addr_lo, data...
 */
#include "ghidra_types.h"
#include "fw/sensor_modes.h"
#include "fw/contexts.h"
#include "hw/hw_map.h"

/* --- примитивы из auto-дерева (полные декомпилированные тела) --- */
extern void sensor_request_type_build(const void *msg);        /* 0x1011e0cc */
extern int   sensor_request_column(void);                      /* 0x1011b8e6 */
extern void  sensor_mode_record_copy(int mode, void *dst);     /* 0x1011b74c */
extern void  sensor_mode_apply_glue(const void *rec);          /* 0x100e4866 */
extern void  tg_config_write(const void *cfg);                 /* 0x100d97bc */
extern void  sensor_blob2_selector(int req_type, void *dst);   /* 0x1011b69a */

/* Контекст сенсора (RAM) */
typedef struct sensor_ctx {
    uint32_t _pad00[5];      /* +0x00..0x14 */
    void    *driver_blob;    /* +0x14 драйвер-блоб (NOR): режимы на +0x8d0 */
    void    *blob2;          /* +0x18 калибровка чёрного уровня (NOR) */
    uint32_t _pad1c[0x14];   /* +0x1c.. */
} sensor_ctx_t;              /* верифицированы поля +0x14/+0x18 [К S46] */

#define SENSOR_MODES_OFF   0x8d0u  /* смещение записей режимов внутри драйвер-блоба */

/* Читаемая реконструкция верхнего звена выбора режима.
 * [ГИПОТЕЗА] по параметрам вызова; сами вызовы — верифицированные адреса. */
int sensor_apply_mode(const void *msg, void *tg_cfg)
{
    /* 1) собрать request type из сообщения */
    sensor_request_type_build(msg);                 /* кладёт в 0xc18fae0c[0] */

    /* 2) колонка таблицы запросов -> режим сенсора 0..23 */
    int mode = sensor_request_column();

    /* 3) запись режима (0x50 байт) из драйвер-блоба */
    sensor_mode_record_copy(mode, tg_cfg);          /* внутри: [blob]+0x8d0+mode*0x50 */

    /* 4) применить: TG-регистры */
    sensor_mode_apply_glue(tg_cfg);
    tg_config_write(tg_cfg);                        /* cfg +0x234/238/23c -> TG */

    return mode;
}

/* --- serial ch8 --- */
typedef struct sensor_ch8_ctx {
    uint32_t _pad00[7];        /* +0x00..0x1b */
    uint32_t reg_data;         /* +0x1c регистр данных (0x2c0a0800) */
    uint32_t _pad20[2];        /* +0x20..0x27 */
    uint16_t *buf;             /* +0x28 буфер-полусловия */
    uint32_t count;            /* +0x2c */
    uint32_t index;            /* +0x30 */
} sensor_ch8_ctx_t;            /* поля верифицированы [S] */

/* Окно сенсора: регистр 0x0000, 24-полусловный кадр [К S48]:
 *   data+10 = первая строка (LE16), data+12 = число строк.
 *   фото-LV 106/1132; 4K 308/3174; 1080p 308/1058.
 * Байер-фаза: старт окна ЧЁТНЫЙ (нечётный 31 -> маджента/полосы; 32 -> чисто) [К S49/S50].
 * fps НЕ задаётся сенсором: 4K-сетап инвариантен 24p/30p [К]. */
int sensor_window_set(void *frame24, uint16_t start_line, uint16_t lines)
{
    if (start_line & 1u) {
        return -1;             /* нечётный старт запрещён правилом Байер-фазы [К] */
    }
    CH8_WINDOW_START(frame24) = start_line;
    CH8_WINDOW_LINES(frame24) = lines;
    return 0;
}

/* Запись одного полуслова в FIFO ch8 (упрощение наполнителя 0x1006990c). */
void sensor_ch8_put(sensor_ch8_ctx_t *ctx, uint16_t halfword)
{
    ctx->buf[ctx->index++] = halfword;
    if (ctx->index >= ctx->count) {
        ctx->index = 0;
        mmio_w32(SENSOR_CH8_DATA, ctx->reg_data); /* выгрузка в порт */
    }
}
