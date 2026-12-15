/*
 * Reconstruction project — Nikon Z50 C2.60.
 * apps/snake/snake_app.c — вход приложения SNAKE.NKA для загрузчика (fw/app_api.h).
 *
 * СТАТУС: [ГИПОТЕЗА] — не запускалось ни в QEMU, ни на камере.
 * Ядро игры проверено отдельно (tools/test_snake_host.py).
 *
 * Как работает на камере (план, docs/LOADER-AND-APPS-RU.md §4):
 *   ввод   — опрос копии снимка кнопок MCU (api->buttons, 0x14 Б) каждые 33 мс,
 *            перевод бит → KEY_* по api->keymap (таблица из опыта E-01);
 *   экран  — режим A: рисуем в ТЕКУЩИЙ буфер GUI-оверлея, адреса берём из
 *            регистров LCD (DISP_OSD_COLOR/ALPHA); режим B: свои буферы и
 *            подмена адресов оверлея с восстановлением при выходе;
 *   время  — tk_dly_tsk(33); задача приложения ниже по приоритету, чем сервисы;
 *   выход  — MENU или api->stop_request → восстановить оверлей, вернуть 0.
 */
#include <stdint.h>
#include "fw/app_api.h"
#include "fw/exmcu.h"
#include "hw/hw_map_ext.h"
#include "apps/snake.h"

#ifndef SNAKE_OWN_BUFFERS
#define SNAKE_OWN_BUFFERS 0          /* 0 — режим A (рисуем в GUI-буфер), 1 — режим B */
#endif

static uint16_t read_keys(const app_api_t *api)
{
    const exmcu_keymap_t *map = (const exmcu_keymap_t *)api->keymap;
    uint16_t keys = 0;
    for (uint32_t i = 0; i < api->keymap_count; i++) {
        if (map[i].word < 4 && (api->buttons[map[i].word] >> map[i].bit) & 1u) { keys |= map[i].key; }
    }
    return keys;
}

static uint32_t lcd(const app_api_t *api, uint32_t off) { return api->disp_lcd[off / 4]; }

int32_t snake_main(const app_api_t *api, uint32_t argc, const char *arg)
{
    static snake_t game;             /* в .bss образа: ~3,5 КиБ, не на стеке задачи */
    if (api->version < NKA_API_VERSION || !api->keymap_count) { return -1; }

    uint32_t size = lcd(api, DISP_OSD_SIZE);
    osd_surface_t s;
    s.w = (uint16_t)(size & 0xffffu);
    s.h = (uint16_t)(size >> 16);
    if (!(lcd(api, DISP_OSD_ENABLE) & 1u) || s.w < SNAKE_W * 4 || s.h < SNAKE_H * 4) {
        api->log("snake: OSD off or tiny");
        return -2;
    }
    s.color_stride = (uint16_t)lcd(api, DISP_OSD_COLOR_STR);
    s.alpha_stride = (uint16_t)lcd(api, DISP_OSD_ALPHA_STR);
    uint32_t color_bytes = (uint32_t)s.color_stride * s.h, alpha_bytes = (uint32_t)s.alpha_stride * s.h;

#if SNAKE_OWN_BUFFERS
    uint32_t saved_color = lcd(api, DISP_OSD_COLOR), saved_alpha = lcd(api, DISP_OSD_ALPHA);
    s.color = api->malloc(color_bytes, 0);
    s.alpha = api->malloc(alpha_bytes, 0);
    if (!s.color || !s.alpha) { api->log("snake: no memory"); return -3; }
    api->disp_lcd[DISP_OSD_COLOR / 4] = (uint32_t)(uintptr_t)s.color;   /* [ГИПОТЕЗА] защёлкивается сразу */
    api->disp_lcd[DISP_OSD_ALPHA / 4] = (uint32_t)(uintptr_t)s.alpha;
#else
    s.color = (uint8_t *)(uintptr_t)lcd(api, DISP_OSD_COLOR);
    s.alpha = (uint8_t *)(uintptr_t)lcd(api, DISP_OSD_ALPHA);
#endif

    snake_init(&game, (uint32_t)(uintptr_t)&game ^ api->buttons[0] ^ size);
    snake_render(&game, &s);
    api->cache_clean(s.color, color_bytes);
    api->cache_clean(s.alpha, alpha_bytes);

    while (game.state != SNAKE_QUIT && !*api->stop_request) {
        api->tk_dly_tsk(33);
        if (snake_tick(&game, read_keys(api))) {
            snake_render(&game, &s);
            api->cache_clean(s.color, color_bytes);   /* дисплей читает DMA мимо кэша CPU */
            api->cache_clean(s.alpha, alpha_bytes);
        }
    }

#if SNAKE_OWN_BUFFERS
    api->disp_lcd[DISP_OSD_COLOR / 4] = saved_color;
    api->disp_lcd[DISP_OSD_ALPHA / 4] = saved_alpha;
    api->tk_dly_tsk(100);            /* дать кадру смениться до освобождения */
    api->free(s.color);
    api->free(s.alpha);
#else
    api->bzero(s.alpha, alpha_bytes); /* прозрачный оверлей; GUI перерисует себя сам */
    api->cache_clean(s.alpha, alpha_bytes);
#endif
    api->log("snake: exit");
    return (int32_t)game.score;
}
