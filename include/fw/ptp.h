/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/ptp.h — USB/PTP стек: таблицы операций, сервис-канал отладки (94FD/FE/FF).
 * Источник: блюпринт §11.
 */
#ifndef RECON_PTP_H
#define RECON_PTP_H

#include <stdint.h>

/* Таблица PTP-операций 0x11387fe0 (группа 2 бут-регистратора 0x102f8904) */
#define PTP_OP_DEBUG_NODATA  0x94FDu  /* no data */
#define PTP_OP_DEBUG_WRITE   0x94FEu  /* write */
#define PTP_OP_DEBUG_READ    0x94FFu  /* read */

/* Таблица суб-команд 0x1138a154: 161 запись x 0x1c.
 * lookup 0x10347d70 -> 0x10328538 (единственный указатель — слово 0x10328598). */
typedef struct ptp_subcmd_entry {
    uint16_t code;          /* +0x00 код u16 */
    uint16_t _pad02;        /* +0x02 */
    uint32_t flags;         /* +0x04 флаг */
    uint32_t _pad08;        /* +0x08 */
    uint32_t precondition;  /* +0x0c (часто 0x10328582) */
    uint32_t begin;         /* +0x10 */
    uint32_t data;          /* +0x14 */
    uint32_t end;           /* +0x18 */
} ptp_subcmd_entry_t;       /* 0x1c байт */

/* Транспорт:
 *   отправка 0x104198fc(ctx,src,len,5000);
 *   приём   0x10419810 (буфер c18e9750+0xc), максимум 0x10419824 = 0x7fff4;
 *   ответ   0x1041998a(ctx,code,nparams,params,mode).
 * Runtime-реестр операций RAM 0xc29250f4 (12-байтовые записи, билдер 0x1032c024).
 * Сервисным операциям нужно ровно 5 PTP-параметров; неизвестные суб-команды
 * чисто отвергаются (0x2006/0x201D) [К]. */

#define PTP_RECV_MAX       0x7fff4u
#define PTP_SEND_TIMEOUT   5000u

/* PTP-свойства */
#define PTP_PROP_MOVIE_SIZE     0xD0A0u  /* 0=4K30, 2=4K24, 7=1080p30 */
#define PTP_PROP_MOVIE_REC_PROH 0xD0A4u  /* 0x4000/0x6000 */
#define PTP_PROP_APP_MODE       0xD1F0u  /* ApplicationMode */
#define PTP_PROP_MOVIE_GATE     0xD1A6u  /* = 0x10172412(0x158e) */

/* Поддерживаемые операции (DeviceInfo, включённая камера): 73 ops
 * 90C0–90CF, 9201–920F, 9400–9464, 9520–9533; выключенная — 11 ops.
 * PID 0x0444 [К]; USB = MTP/PTP (WPD). */

/* Наши отладочные суб-команды (сборки S69/S70R+, гейт: setting 0x158e==1):
 * FEE1 identity+gate, FEE2 чтение слов, FEE0 bulk RAM/EG, FEE3 OVR-запись,
 * FEE6 live word write. Whitelist WORD_RANGES: EG 0x10020000-0x12000000,
 * MMIO 0x20060000-0x20070000, IMP 0x20380000-0x20400000, RAM 0x80000000-0xd1000000.
 * 0x2016 исключён ВСЕГДА (небезопасен, S86). */

#endif /* RECON_PTP_H */
