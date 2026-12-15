/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/exmcu.h — внешний MCU (ExMcuDriver): пакеты, семейства, КНОПКИ.
 *
 * Источники: emulator/emulator/README-RU.md (семейство 1), ori/reports/ghidra-mcu-*,
 * байты стока z50-eg-stock.bin 57e834fa…, и КАМЕРНАЯ СЕССИЯ E-01 2026-11-09
 * (S70R, USB FEE2, только чтение; отчёты emulator/reports/usb-captures/keymap-e01*,
 * docs/KEYMAP-Z50-RU.md).
 * Классы: [К] камера, [Q] QEMU, [S] статика, [ГИПОТЕЗА].
 *
 * Кнопки, колёса и спуск читает внешний MCU (образ ex1630_021000.bi) и шлёт EG
 * кадры по SPI. Сенсорные значки на экране (DISP, лупа +/−) идут через тачскрин,
 * НЕ через MCU [К E-01].
 */
#ifndef RECON_FW_EXMCU_H
#define RECON_FW_EXMCU_H

#include <stdint.h>

/* ---------- Транспорт [S/Q] ---------- */
#define EXMCU_FRAME_BYTES        256u        /* полудуплексный кадр SPI [Q модель] */
#define EXMCU_RX_CHECK           0x1005c646u /* проверка кадра: база 0xc1d6c948+0x5c [S] */
#define EXMCU_RX_FRAME           0xc1d6c9a4u /* ЕДИНЫЙ буфер приёма: перезаписывается кадром любого семейства [К] */
#define EXMCU_RX_HANDLER         0x100590eau /* байт0 семейство 1..0x11, байт1 канал 1..3, +2 длина [S] */
#define EXMCU_FAMILY_DISPATCH    0x100592e6u
#define EXMCU_FAMILY_TABLE       0x11367d8cu /* 17 записей по 16 Б: {index, register, receive, codec} [S, байты] */

/* Заголовок кадра [К]: [0] семейство, [1] канал, [2:4] длина тела, [8] id, тело с +0x0c. */
typedef struct {
    uint32_t index;      /* 1..0x11 */
    uint32_t reg_fn;     /* Thumb-адрес |1 или 0 */
    uint32_t receive_fn;
    uint32_t codec_fn;
} exmcu_family_t;

/* Фоновый трафик MCU→EG без нажатий [К E-01]:
 *   семейство 10 id 2 (26 Б)  — несколько раз в секунду (управление изображением)
 *   семейство 4  id 19 (96 Б) — периодически
 *   семейство 7  id 1 (10 Б)  — раз в секунду, тело похоже на часы (секунды растут)
 *   семейство 1  id 11 (1 Б)  — раз в ~10 с */

/* ---------- КНОПКИ = семейство 2, id 1, тело 121 Б [К E-01] ----------
 * Приём 0x101acc7b, кодек 0x10245f6d (таблица семейств, запись index 2).
 * Кодек обнуляет и заполняет РАЗОБРАННОЕ состояние 0xc25565e8 — стабильная
 * точка опроса (держится всё время удержания кнопки). */
#define EXMCU_F2_RECEIVE         0x101acc7bu
#define EXMCU_F2_CODEC           0x10245f6du
#define EXMCU_KEYS_STATE         0xc25565e8u /* слово 0 — крестовина, слово 1 — OK/MENU [К] */

/* Слово 0 (0xc25565e8) [К]: бит 0x200 стоит всегда в покое */
#define EXMCU_K0_IDLE            0x00000200u
#define EXMCU_K0_DOWN            0x00000010u
#define EXMCU_K0_UP              0x00000020u
#define EXMCU_K0_LEFT            0x00000040u
#define EXMCU_K0_RIGHT           0x00000080u
/* Слово 1 (0xc25565ec) [К] */
#define EXMCU_K1_OK              0x00000001u
#define EXMCU_K1_MENU            0x00008000u

/* Сырые байты кадра семейства 2 (смещение от EXMCU_RX_FRAME; 01 = нажато) [К E-01].
 * Подтип «клавиши»: тело[0] (+0x0c) = 01, +0x17 = 02. Другие подтипы: 02, 0x13
 * (смена режима, вероятно Play). +0x30..+0x3d — блок, похожий на датчик положения
 * (+0x30 = 0f/1f флаги состава), не кнопки. +0x5f мигает на каждом событии. */
enum {
    EXMCU_RAW_SHUTTER_HALF = 0x0f, EXMCU_RAW_SHUTTER_FULL = 0x10, EXMCU_RAW_REC = 0x11,
    EXMCU_RAW_SUB_DIAL = 0x13,   /* int8: ff = вправо, 01 = влево */
    EXMCU_RAW_MAIN_DIAL = 0x14,  /* int8: ff = вправо, 01 = влево */
    EXMCU_RAW_EXP_COMP = 0x1d, EXMCU_RAW_ISO = 0x1e, EXMCU_RAW_AEL_AFL = 0x24,
    EXMCU_RAW_RIGHT = 0x2a, EXMCU_RAW_LEFT = 0x2b, EXMCU_RAW_UP = 0x2c, EXMCU_RAW_DOWN = 0x2d,
    EXMCU_RAW_FN1 = 0x43, EXMCU_RAW_FN2 = 0x44, EXMCU_RAW_MENU = 0x4b, EXMCU_RAW_DELETE = 0x4d,
    EXMCU_RAW_I = 0x50, EXMCU_RAW_OK = 0x52, EXMCU_RAW_EVENT_TOGGLE = 0x5f,
};

/* ---------- Семейство 1 id 7 — НЕ кнопки на камере [К E-01 опровергло] ----------
 * Статика: декодер 0x10243f32 → буфер 0xc2554b74 (0x14 Б), колбэк 0x10059586
 * (msg 0x03040003) → копия 0xc29722cc. На камере при нажатии крестовины, OK и др.
 * эти буферы и окружение (~2,9 КБ) НЕ менялись. Назначение id7 — открыто
 * (возможно переключатели/питание). */
#define EXMCU_ID7_DECODE         0x10243f32u
#define EXMCU_ID7_BITMAP_RAM     0xc2554b74u
#define EXMCU_F1_NOTIFY_CB       0x10059586u
#define EXMCU_F1_COPY_RAM        0xc29722ccu

/* ---------- Логические клавиши приложений ---------- */
enum {
    KEY_UP = 1u << 0, KEY_DOWN = 1u << 1, KEY_LEFT = 1u << 2, KEY_RIGHT = 1u << 3,
    KEY_OK = 1u << 4, KEY_MENU = 1u << 5, KEY_PLAY = 1u << 6, KEY_DEL = 1u << 7,
    KEY_REC = 1u << 8, KEY_SHUTTER_HALF = 1u << 9, KEY_SHUTTER_FULL = 1u << 10,
};

/* Отображение: слово (от EXMCU_KEYS_STATE) + бит → клавиша */
typedef struct {
    uint8_t  word;
    uint8_t  bit;
    uint16_t key;
} exmcu_keymap_t;

/* Раскладка по умолчанию, снятая на камере [К E-01] */
static const exmcu_keymap_t EXMCU_KEYMAP_Z50[] = {
    { 0, 5,  KEY_UP },   { 0, 4, KEY_DOWN },
    { 0, 6,  KEY_LEFT }, { 0, 7, KEY_RIGHT },
    { 1, 0,  KEY_OK },   { 1, 15, KEY_MENU },
};
#define EXMCU_KEYMAP_Z50_COUNT (sizeof(EXMCU_KEYMAP_Z50) / sizeof(EXMCU_KEYMAP_Z50[0]))

#endif /* RECON_FW_EXMCU_H */
