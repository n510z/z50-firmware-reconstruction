/*
 * Reconstruction project — Nikon Z50 C2.60.
 * apps/snake.h — игра «Змейка»: переносимое ядро + отрисовка в GUI-оверлей.
 *
 * Ядро (snake_core.c) не знает о камере: на вход — маска логических клавиш
 * KEY_* (fw/exmcu.h) раз в тик, на выход — состояние поля. Отрисовка пишет в
 * буфер формата 0x107 (YUV422 пары [Y0,Y1,U,V] + альфа 1 Б/пиксель) — это
 * формат GUI-оверлея контроллера дисплея (hw/hw_map_ext.h) [М].
 * Проверка: tools/test_snake_host.py (хост-gcc, сценарии + PPM-кадр).
 */
#ifndef RECON_APPS_SNAKE_H
#define RECON_APPS_SNAKE_H

#include <stdint.h>

#define SNAKE_W        36            /* клеток по горизонтали (720/20) */
#define SNAKE_H        24            /* клеток по вертикали (480/20) */
#define SNAKE_CELL     20            /* пикселей на клетку при 720x480 */
#define SNAKE_MAX      (SNAKE_W * SNAKE_H)

typedef enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT } snake_dir_t;
typedef enum { SNAKE_RUN, SNAKE_PAUSE, SNAKE_OVER, SNAKE_QUIT } snake_state_t;

typedef struct { uint8_t x, y; } snake_pt_t;

typedef struct {
    snake_pt_t  body[SNAKE_MAX];     /* кольцевой буфер, head = body[head] */
    uint16_t    head, len;
    snake_dir_t dir, next_dir;
    snake_pt_t  food;
    snake_state_t state;
    uint32_t    rng;                 /* xorshift32 */
    uint32_t    score;
    uint16_t    step_ticks;          /* тиков на шаг (скорость) */
    uint16_t    tick;
    uint16_t    prev_keys;
    uint8_t     occ[SNAKE_MAX];      /* занятость клеток телом */
} snake_t;

void     snake_init(snake_t *g, uint32_t seed);
/* Один тик (~33 мс). keys — текущая маска KEY_*; фронты считаются внутри.
 * Возврат: 1, если поле изменилось (нужно перерисовать). */
int      snake_tick(snake_t *g, uint16_t keys);
int      snake_cell(const snake_t *g, int x, int y); /* 0 пусто, 1 тело, 2 голова, 3 еда */

/* Поверхность формата 0x107 */
typedef struct {
    uint8_t *color;                  /* W*H*2 байт: пары [Y0,Y1,U,V] */
    uint8_t *alpha;                  /* W*H байт */
    uint16_t w, h;                   /* пиксели (w чётное) */
    uint16_t color_stride, alpha_stride;
} osd_surface_t;

void     osd_fill_rect(const osd_surface_t *s, int x, int y, int w, int h,
                       uint8_t r, uint8_t g, uint8_t b, uint8_t a);
void     snake_render(const snake_t *g, const osd_surface_t *s);

#endif /* RECON_APPS_SNAKE_H */
