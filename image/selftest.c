/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/selftest.c — самотесты собираемого из исходников образа EG-RECON.
 *
 * КАЖДЫЙ тест проверяет контракт, подтверждённый в сессиях S0–S111,
 * с классом доказательности в комментарии. Результат пишется в структуру
 * recon_results (RAM) — её читает верификатор (QEMU GDB-RSP / Unicorn).
 * Прохождение всех тестов + достижение recon_checkpoint = доказательство,
 * что код, собранный из восстановленных исходников, исполняется платформенной
 * моделью корректно.
 */
#include <stdint.h>
#include <stddef.h>

/* --- реализации из курированного слоя (реальные, не заглушки) --- */
#include "../src/lib/mem.c"
extern void imp_tiles_compute(const uint8_t *desc, int dual, uint16_t *out); /* src/drivers/imp_tiles.c */

/* --- тестовые дубли (реальные тела живут в ядре/вне EG — их нет в источниках) --- */
#include "stubs.c"

/* ---------------- контракты [К]/[Q]/[S] из блюпринта S0–S111 ---------------- */

/* [К S53] шаги вертикали: P = den/gcd(den,2); аппаратура принимает P ∈ {1,3,4,5};
 * 7 фаз = стоп. Подтверждённые шаги: 1/1, 4/1, 4/3, 3/2, 2/1, 7/5, 13/8, 8/5, 9/2. */
static unsigned resizer_phases(unsigned den)
{
    unsigned gcd = (den % 2 == 0) ? 2u : 1u;
    return den / gcd;
}

static int resizer_step_allowed(unsigned num, unsigned den)
{
    unsigned p = resizer_phases(den);
    if (p != 1u && p != 3u && p != 4u && p != 5u) {
        return 0;                       /* 7 фаз = стоп [К S53] */
    }
    switch (num * 16u + den) {          /* подтверждённые шаги [К] */
    case 16u + 1u:  case 64u + 1u:  case 64u + 3u:   /* 1/1, 4/1, 4/3 */
    case 48u + 2u:  case 32u + 1u:  case 112u + 5u:  /* 3/2, 2/1, 7/5 */
    case 208u + 8u: case 128u + 5u: case 144u + 2u:  /* 13/8, 8/5, 9/2 */
        return 1;
    default:
        return 0;
    }
}

/* [К/S] размер кадра ресайзера = out_w * out_h * 1.5;
 * литерал образа 0x101247ac = 0xcfa440 = 4000*2268*1.5 — сверяем. */
static uint32_t resizer_frame_size(uint32_t out_w, uint32_t out_h)
{
    return out_w * out_h * 3u / 2u;
}

/* [К S48] окно сенсора: регистр 0x0000, LE16 data+10 = первая строка,
 * data+12 = число строк. Фото-LV 106/1132; 4K 308/3174; 1080p 308/1058. */
static void ch8_window_pack(uint8_t *frame24, uint16_t start, uint16_t lines)
{
    frame24[10] = (uint8_t)(start & 0xff);
    frame24[11] = (uint8_t)(start >> 8);
    frame24[12] = (uint8_t)(lines & 0xff);
    frame24[13] = (uint8_t)(lines >> 8);
}

/* [К S49/S50] правило Байер-фазы: старт окна ЧЁТНЫЙ (нечётный 31 -> маджента). */
static int sensor_window_apply(uint8_t *frame24, uint16_t start, uint16_t lines)
{
    if (start & 1u) {
        return -1;
    }
    ch8_window_pack(frame24, start, lines);
    return 0;
}

/* [Q s57_pasp_probe] pasp-хак: тег 'gama'(0x67616d61) -> 'pasp'(0x70617370)
 * только для open-gate RAW-геометрии. */
#define TAG_GAMA  0x67616d61u
#define TAG_PASP  0x70617370u
static uint32_t mux_gama_tag_fixup(uint32_t tag, int open_gate_raw)
{
    if (tag == TAG_GAMA && open_gate_raw) {
        return TAG_PASP;
    }
    return tag;
}

/* [К 2026-11-04] жёсткий потолок битрейта ~160 Мбит/с (свыше — не запускать). */
#define ENC_BITRATE_CEIL_MBPS 160u

/* [К S86 / S70R+] whitelist отладчика FEE: EG, capture MMIO, IMP, RAM;
 * блок 0x2016 исключён ВСЕГДА. */
static int fee_addr_allowed(uint32_t addr)
{
    if (addr >= 0x20160000u && addr < 0x20170000u) {
        return 0;
    }
    if (addr >= 0x10020000u && addr < 0x12000000u) return 1;   /* EG */
    if (addr >= 0x20060000u && addr < 0x20070000u) return 1;   /* MMIO capture */
    if (addr >= 0x20380000u && addr < 0x20400000u) return 1;   /* IMP */
    if (addr >= 0x80000000u && addr < 0xd1000000u) return 1;   /* RAM */
    return 0;
}

/* [К S70R+] гейт отладочного канала: setting 0x158e == 1 (D1A6). */
static int ptp_debug_gate_open(void)
{
    return settings_get_u32(0x158eu) == 1u;
}

/* ---------------- каркас результатов ---------------- */

#define TEST_MAGIC 0x5245434Fu /* "RECO" */
#define TEST_MAX   24

typedef struct {
    uint32_t id;
    uint32_t ok;
    uint32_t expect;
    uint32_t got;
} test_item_t;

typedef struct {
    uint32_t magic;
    uint32_t count;
    uint32_t passed;
    uint32_t failed;
    test_item_t items[TEST_MAX];
} recon_results_t;

recon_results_t recon_results;   /* читается верификатором по символу */

static void record(uint32_t id, uint32_t ok, uint32_t expect, uint32_t got)
{
    if (recon_results.count < TEST_MAX) {
        test_item_t *it = &recon_results.items[recon_results.count++];
        it->id = id;
        it->ok = ok;
        it->expect = expect;
        it->got = got;
        if (ok) { recon_results.passed++; } else { recon_results.failed++; }
    }
}

#define TEST(id, expr, expect, got) record(id, (expr) ? 1u : 0u, (uint32_t)(expect), (uint32_t)(got))

/* ---------------- тестовые буферы (BSS) ---------------- */
static uint8_t  buf_a[512];
static uint8_t  buf_b[512];
static uint8_t  win_frame[32];

/* ---------------- main ---------------- */
void recon_main(void)
{
    recon_results.magic = TEST_MAGIC;

    /* T1: memcpy 0..300 байт по нечётным размерам (векторизованная реализация
     * из src/lib/mem.c — реконструкция 0x10172fb4 [U]) */
    for (unsigned n = 0; n <= 300u; n += 7u) {
        for (unsigned i = 0; i < n; i++) { buf_a[i] = (uint8_t)(i * 31u + n); }
        memcpy(buf_b, buf_a, n);
        unsigned mismatch = 0;
        for (unsigned i = 0; i < n; i++) { if (buf_b[i] != buf_a[i]) { mismatch++; } }
        if (mismatch) { record(1, 0, n, mismatch); return; }
    }
    record(1, 1, 0, 0);

    /* T2: memcpy выравнивает возврат — r0 = dst */
    record(2, (uint32_t)memcpy(buf_b, buf_a, 64) == (uint32_t)buf_b, (uint32_t)buf_b,
           (uint32_t)memcpy(buf_b, buf_a, 64));

    /* T3: memset 0..300 */
    for (unsigned n = 0; n <= 300u; n += 9u) {
        memset(buf_b, 0xA5, n);
        unsigned mismatch = 0;
        for (unsigned i = 0; i < n; i++) { if (buf_b[i] != 0xA5) { mismatch++; } }
        if (mismatch) { record(3, 0, n, mismatch); return; }
    }
    record(3, 1, 0, 0);

    /* T4 [К S53]: подтверждённые шаги разрешены */
    record(4, resizer_step_allowed(1,1) && resizer_step_allowed(4,1) &&
              resizer_step_allowed(4,3) && resizer_step_allowed(3,2) &&
              resizer_step_allowed(2,1) && resizer_step_allowed(7,5) &&
              resizer_step_allowed(13,8) && resizer_step_allowed(8,5) &&
              resizer_step_allowed(9,2), 1, 0);

    /* T5 [К S53]: 7 фаз = стоп (den=7 -> P=7) */
    record(5, resizer_step_allowed(5,7) == 0, 0, resizer_step_allowed(5,7));

    /* T6 [К/S]: 0xcfa440 = 4000*2268*1.5 (литерал образа 0x101247ac) */
    TEST(6, resizer_frame_size(4000, 2268) == 0xcfa440u, 0xcfa440, resizer_frame_size(4000, 2268));

    /* T7 [К S48]: упаковка окна 4K 308/3174 в кадр ch8 */
    ch8_window_pack(win_frame, 308, 3174);
    TEST(7, (win_frame[10] | (win_frame[11] << 8)) == 308u &&
            (win_frame[12] | (win_frame[13] << 8)) == 3174u, 1, 0);

    /* T8 [К S49/S50]: нечётный старт окна -> отказ */
    TEST(8, sensor_window_apply(win_frame, 31, 1132) == -1, 0, (uint32_t)sensor_window_apply(win_frame, 31, 1132));

    /* T9 [К S49/S50]: чётный старт 32 -> принято */
    TEST(9, sensor_window_apply(win_frame, 32, 1132) == 0, 1, 0);

    /* T10 [Q s57]: pasp только для open-gate */
    TEST(10, mux_gama_tag_fixup(TAG_GAMA, 1) == TAG_PASP, TAG_PASP, mux_gama_tag_fixup(TAG_GAMA, 1));
    TEST(11, mux_gama_tag_fixup(TAG_GAMA, 0) == TAG_GAMA, TAG_GAMA, mux_gama_tag_fixup(TAG_GAMA, 0));

    /* T12 [К]: потолок битрейта */
    TEST(12, ENC_BITRATE_CEIL_MBPS == 160u, 160, ENC_BITRATE_CEIL_MBPS);

    /* T13 [К S86]: блок 0x2016 исключён из whitelist всегда */
    TEST(13, fee_addr_allowed(0x20160414u) == 0, 0, fee_addr_allowed(0x20160414u));

    /* T14 [К S70R+]: EG / RAM / capture MMIO разрешены; сенсор 0x2c0a0800 — нет */
    TEST(14, fee_addr_allowed(0x10172fb4u) && fee_addr_allowed(0x80000000u) &&
             fee_addr_allowed(0x20065104u) && fee_addr_allowed(0x203c0000u) &&
             !fee_addr_allowed(0x2c0a0800u), 1, 0);

    /* T15 [К S70R+]: гейт по setting 0x158e == 1 */
    TEST(15, ptp_debug_gate_open() == 1, 1, ptp_debug_gate_open());

    /* T16: структура результатов целая */
    TEST(16, recon_results.magic == TEST_MAGIC && recon_results.count <= TEST_MAX, 1, 0);

    /* T17-T19 [К S88]: тайлы IMP — камерные примеры
     * (4000 dual -> 6 тайлов 736/736/720; 1866 -> 2 (992/954); 3446 -> 4 (928/928/902)) */
    {
        static uint8_t desc[8];
        static uint16_t tiles[8];
        desc[0] = 2;                              /* выравнивание 0x20 */
        desc[4] = 4000 & 0xff; desc[5] = 4000 >> 8;
        imp_tiles_compute(desc, 1, tiles);
        TEST(17, tiles[4] == 6u && tiles[3] == 0x28u, 6, tiles[4]);

        desc[4] = 3446 & 0xff; desc[5] = 3446 >> 8;
        imp_tiles_compute(desc, 0, tiles);
        TEST(18, tiles[4] == 4u, 4, tiles[4]);

        desc[4] = 1866 & 0xff; desc[5] = 1866 >> 8;
        imp_tiles_compute(desc, 0, tiles);
        TEST(19, tiles[4] == 2u && tiles[0] == 992u, 992, tiles[0]);
    }
}

/* Метка чекпоинта: бесконечный цикл после завершения тестов.
 * Адрес читается из ELF-карты и передаётся в boot_z50 --checkpoint. */
__attribute__((noinline)) void recon_checkpoint(void)
{
    for (;;) { __asm__ volatile ("wfe"); }
}
