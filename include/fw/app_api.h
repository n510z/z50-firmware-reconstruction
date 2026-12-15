/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/app_api.h — ABI загрузчика пользовательских программ с SD-карты (NKA1).
 *
 * СТАТУС 2026-11-13: РАБОТАЕТ НА КАМЕРЕ [К]. Загрузчик прошит в сборке S138 и
 * новее, «Змейка» и эмулятор NES запускаются с карты. Справочник —
 * emulator/docs/research/APPS-PLATFORM-RU.md; правила для приложений —
 * docs/TKERNEL2-MANUAL-RU.md §17. Исходный проект — docs/LOADER-AND-APPS-RU.md.
 *
 * Идея (как CHDK / Magic Lantern / Fujihack, но на T-Kernel Z50):
 *   1. В прошивку (путь B: сток + патчи) один раз добавляется маленький
 *      ЗАГРУЗЧИК — appended-код + один хук (как S20/S27/S36/S70R).
 *   2. Загрузчик по строке «Apps» в меню видеорежима читает A:\SNAKE.NKA
 *      (одно фиксированное имя), проверяет заголовок и CRC, кладёт код в RAM
 *      (malloc), чистит кэш и вызывает вход из задачи T-Kernel NKAAPP
 *      (приоритет 0x26, стек 16 КБ).
 *   3. Программе передаётся таблица app_api_t — она НЕ знает адресов прошивки
 *      и переносима между версиями (меняется только таблица в загрузчике).
 */
#ifndef RECON_FW_APP_API_H
#define RECON_FW_APP_API_H

#include <stdint.h>

/* ---------- Формат файла NKA1 ---------- */
#define NKA_MAGIC        0x31414b4eu   /* 'N','K','A','1' little-endian */
#define NKA_API_VERSION  1u
#define NKA_MAX_IMAGE    (512u * 1024u) /* предел образа приложения */
#define NKA_DIR          "A:\\NKAPPS\\"  /* проект; прошитый загрузчик S138 читает "A:\\SNAKE.NKA" */

typedef struct {
    uint32_t magic;        /* NKA_MAGIC */
    uint16_t hdr_size;     /* sizeof(nka_header_t) */
    uint16_t api_version;  /* минимальная версия app_api_t */
    uint32_t image_size;   /* байт кода+данных после заголовка */
    uint32_t bss_size;     /* обнуляемый хвост после образа */
    uint32_t entry_off;    /* смещение входа от начала образа; бит 0 = Thumb */
    uint32_t reloc_off;    /* смещение таблицы релокаций (u32 смещений слов) или 0 */
    uint32_t reloc_count;
    uint32_t stack_size;   /* стек задачи (0 → 0x2000) */
    uint16_t priority;     /* приоритет T-Kernel (0 → 0x30, ниже сервисов) */
    uint16_t crc16;        /* CRC-16/XMODEM образа (как трейлер модулей Z50) */
    char     name[16];     /* имя задачи (TA_ONAME), ASCII */
} nka_header_t;

/* ---------- Таблица сервисов для приложения ----------
 * Все указатели — ГОТОВЫЕ К blx: Thumb-функции с битом 0, ARM — чётные.
 * Режимы ISA взяты из байтов стока (verify_recon/audit_tkernel_abi) [S/U]. */
typedef struct app_api app_api_t;
struct app_api {
    uint32_t version;                 /* NKA_API_VERSION */
    uint32_t size;                    /* sizeof(app_api_t) */
    /* память / libc */
    void   *(*malloc)(uint32_t size, uint32_t flags);            /* 0x10172348 [U,К S28] */
    void    (*free)(void *p);                                    /* 0x1017235a [К S28] */
    void   *(*memcpy)(void *d, const void *s, uint32_t n);       /* 0x10172fb4 ARM [U] */
    void    (*bzero)(void *d, uint32_t n);                       /* 0x10173018 Thumb [U] */
    void    (*cache_clean_inval)(void *p, uint32_t n);           /* 0x101db080 [U,К S28] */
    void    (*cache_clean)(void *p, uint32_t n);                 /* 0x101db010 [U] */
    void    (*cache_inval)(void *p, uint32_t n);                 /* 0x101db04c [U] */
    /* T-Kernel (svc #6, ARM-обёртки) */
    int32_t (*tk_cre_tsk)(const void *ctsk);                     /* 0x10035fdc [К S27] */
    int32_t (*tk_sta_tsk)(int32_t tskid, int32_t stacd);         /* 0x10036444 [К S27] */
    int32_t (*tk_dly_tsk)(int32_t ms);                           /* 0x10036094 [К S27] */
    void    (*tk_ext_tsk)(void);                                 /* 0x100360e4 [S] */
    void    (*tk_exd_tsk)(void);                                 /* 0x1005223c [К S27] */
    /* файлы (FAT, буква A:) */
    void    (*file_path)(void *ctx, const char *path);           /* 0x102e3642 [К S20] */
    int32_t (*file_open)(void *ctx, uint32_t mode, uint32_t fl); /* 0x102e3646; 0x301 запись [К], 0 чтение [Q S138]; 0x101 в QEMU отказ */
    int32_t (*file_read)(int32_t h, void *b, uint32_t n, uint32_t *got);   /* 0x102924ca опкод 8; через ctx 0x102e37b8 [Q S138] */
    int32_t (*file_write)(int32_t h, const void *b, uint32_t n, uint32_t *put); /* 0x102924fa опкод 9 [К S20] */
    int32_t (*file_close)(void *ctx);                            /* 0x102e36d2 [К S20] */
    /* настройки / режим камеры */
    uint32_t (*settings_get)(uint32_t id);                       /* 0x10172412; 0x158e = 1 в видео [К S69] */
    /* железо, прочитанное загрузчиком */
    volatile const uint32_t *buttons;  /* EXMCU_KEYS_STATE 0xc25565e8 (2 слова) [К E-01] */
    volatile uint32_t       *disp_lcd; /* DISP_LCD 0x20144000 [Q] */
    const void              *keymap;   /* exmcu_keymap_t[]: EXMCU_KEYMAP_Z50 [К E-01] */
    uint32_t                 keymap_count;
    /* служебное */
    void   (*log)(const char *msg);    /* кольцо в RAM, читается FEE0 по USB */
    volatile uint32_t *stop_request;   /* загрузчик ставит 1 → приложение обязано выйти */
    /* тачскрин (fw/touch.h) [К 2026-11-09] */
    volatile const uint32_t *touch;    /* TOUCH_EVENT_COUNTER 0xc18171a4: наложить touch_state_t */
};

/* Сигнатура входа приложения. Возврат = код выхода (0 ок). */
typedef int32_t (*nka_entry_t)(const app_api_t *api, uint32_t argc, const char *arg);

/* CRC-16/XMODEM (poly 0x1021, init 0) — тот же, что у трейлеров модулей Z50 */
static inline uint16_t nka_crc16(const uint8_t *p, uint32_t n)
{
    uint16_t crc = 0;
    while (n--) {
        crc ^= (uint16_t)(*p++) << 8;
        for (int i = 0; i < 8; i++) {
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

#endif /* RECON_FW_APP_API_H */
