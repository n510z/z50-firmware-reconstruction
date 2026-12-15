/*
 * Reconstruction project — Nikon Z50 C2.60.
 * services/ptp_debug.c — сервис-канал отладки через PTP (94FD/FE/FF).
 *
 * Источник: блюпринт §11. Таблица операций 0x11387fe0 (группа 2 бут-регистратора
 * 0x102f8904); суб-команды 0x1138a154 (161 запись x 0x1c); lookup 0x10347d70
 * -> 0x10328538 (единственный указатель на таблицу — слово 0x10328598).
 *
 * Правила канала [К]:
 *  - сервисным операциям нужно РОВНО 5 PTP-параметров;
 *  - неизвестные суб-команды чисто отвергаются (0x2006/0x201D);
 *  - гейт фото-режима обязателен (не brick photo): setting 0x158e == 1
 *    через settings_get_u32 0x10172412;
 *  - хендлеры в таблице суб-команд: +0x10 begin / +0x14 data / +0x18 end
 *    (ошибка S69: хендлеры на +0xc давали A004 — правильно +0x10/...);
 *  - whitelist WORD_RANGES: EG 0x10020000-0x12000000; MMIO 0x20060000-0x20070000;
 *    IMP 0x20380000-0x20400000; RAM 0x80000000-0xd1000000; 0x2016 исключён ВСЕГДА.
 */
#include "fw/ptp.h"
#include "fw/contexts.h"
#include "tk/tkernel.h"

extern void ptp_send_response(void *ctx, uint16_t code,
                              uint32_t nparams, const uint32_t *params, uint32_t mode); /* 0x1041998a */
extern int32_t ptp_send_data(void *ctx, const void *src, uint32_t len, uint32_t timeout); /* 0x104198fc */
extern int32_t ptp_recv_data(void *ctx, void *dst, uint32_t *len);                       /* 0x10419810 */

/* Коды ответов для отвержения */
#define PTP_RC_ACCESS_DENIED  0x2006u
#define PTP_RC_PARAM_INVALID  0x201Du

/* Whitelist чтения/записи слов (сборки S70R+) */
static const struct { uint32_t lo, hi; } FEE_WORD_RANGES[] = {
    { 0x10020000u, 0x12000000u },   /* EG */
    { 0x20060000u, 0x20070000u },   /* MMIO capture */
    { 0x20380000u, 0x20400000u },   /* IMP */
    { 0x80000000u, 0xd1000000u },   /* RAM */
};

static int fee_addr_allowed(uint32_t addr)
{
    if (addr >= 0x20160000u && addr < 0x20170000u) {
        return 0;                    /* блок 0x2016 исключён всегда [К S86] */
    }
    for (unsigned i = 0; i < sizeof(FEE_WORD_RANGES) / sizeof(FEE_WORD_RANGES[0]); i++) {
        if (addr >= FEE_WORD_RANGES[i].lo && addr < FEE_WORD_RANGES[i].hi) {
            return 1;
        }
    }
    return 0;
}

/* Гейт отладочного канала: D1A6 = settings_get_u32(0x158e) == 1 */
int ptp_debug_gate_open(void)
{
    return settings_get_u32(0x158eu) == 1u;
}

/* FEE2 — чтение слов. Реконструкция контракта суб-команды. */
void ptp_fee2_read_words(void *ctx, uint32_t addr, uint32_t count)
{
    if (!ptp_debug_gate_open()) {
        goto deny;
    }
    if (!fee_addr_allowed(addr) || count > 0x100u) {
        goto deny;
    }
    {
        uint32_t buf[0x100];
        for (uint32_t i = 0; i < count; i++) {
            buf[i] = *(const volatile uint32_t *)(addr + i * 4u);
        }
        ptp_send_data(ctx, buf, count * 4u, PTP_SEND_TIMEOUT);
        return;
    }
deny:
    {
        const uint32_t params[1] = { PTP_RC_ACCESS_DENIED };
        ptp_send_response(ctx, PTP_OP_DEBUG_READ, 1, params, 0);
    }
}
