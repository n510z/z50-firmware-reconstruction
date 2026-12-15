/*
 * Reconstruction project — Nikon Z50 C2.60.
 * apps/snake/snake_core.c — ядро «Змейки» и отрисовка в оверлей 0x107.
 *
 * Чистый C без libc и без адресов прошивки: собирается и хостовым gcc
 * (tools/test_snake_host.py), и ARM GCC для образа NKA1 / EG-RECON-V2.
 * Управление: стрелки — поворот, OK — пауза/рестарт, MENU — выход.
 */
#include "apps/snake.h"
#include "fw/exmcu.h"

static uint32_t rng_next(snake_t *g)
{
    uint32_t x = g->rng;              /* xorshift32: детерминирован для тестов */
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g->rng = x ? x : 0x2545f491u;
}

static int idx(int x, int y) { return y * SNAKE_W + x; }

static void place_food(snake_t *g)
{
    uint32_t free_cells = SNAKE_MAX - g->len;
    if (!free_cells) { g->state = SNAKE_OVER; return; }
    uint32_t k = rng_next(g) % free_cells;   /* k-я свободная клетка: еда не попадёт в тело */
    for (int i = 0; i < SNAKE_MAX; i++) {
        if (!g->occ[i] && k-- == 0) {
            g->food.x = (uint8_t)(i % SNAKE_W);
            g->food.y = (uint8_t)(i / SNAKE_W);
            return;
        }
    }
}

void snake_init(snake_t *g, uint32_t seed)
{
    uint8_t *p = (uint8_t *)g;
    for (uint32_t i = 0; i < sizeof(*g); i++) { p[i] = 0; }
    g->rng = seed ? seed : 1u;
    g->len = 3;
    g->head = 2;
    for (int i = 0; i < 3; i++) {    /* по центру, голова справа */
        g->body[i].x = (uint8_t)(SNAKE_W / 2 - 2 + i);
        g->body[i].y = SNAKE_H / 2;
        g->occ[idx(g->body[i].x, g->body[i].y)] = 1;
    }
    g->dir = g->next_dir = DIR_RIGHT;
    g->step_ticks = 6;               /* ~5 шагов/с при тике 33 мс */
    g->state = SNAKE_RUN;
    place_food(g);
}

static void handle_keys(snake_t *g, uint16_t keys)
{
    uint16_t pressed = keys & (uint16_t)~g->prev_keys;   /* только фронты */
    g->prev_keys = keys;
    if (pressed & KEY_MENU) { g->state = SNAKE_QUIT; return; }
    if (pressed & KEY_OK) {
        if (g->state == SNAKE_OVER) { snake_init(g, rng_next(g)); return; }
        g->state = g->state == SNAKE_RUN ? SNAKE_PAUSE : SNAKE_RUN;
    }
    /* разворот на 180° запрещён: сравниваем с ТЕКУЩИМ направлением шага */
    if ((pressed & KEY_UP) && g->dir != DIR_DOWN) { g->next_dir = DIR_UP; }
    else if ((pressed & KEY_DOWN) && g->dir != DIR_UP) { g->next_dir = DIR_DOWN; }
    else if ((pressed & KEY_LEFT) && g->dir != DIR_RIGHT) { g->next_dir = DIR_LEFT; }
    else if ((pressed & KEY_RIGHT) && g->dir != DIR_LEFT) { g->next_dir = DIR_RIGHT; }
}

static int step(snake_t *g)
{
    static const int8_t dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    g->dir = g->next_dir;
    snake_pt_t h = g->body[g->head];
    int nx = h.x + dx[g->dir], ny = h.y + dy[g->dir];
    if (nx < 0 || ny < 0 || nx >= SNAKE_W || ny >= SNAKE_H) { g->state = SNAKE_OVER; return 1; }
    int eat = nx == g->food.x && ny == g->food.y;
    uint16_t tail = (uint16_t)((g->head + SNAKE_MAX + 1 - g->len) % SNAKE_MAX);
    if (!eat) {                      /* хвост уходит раньше, чем голова занимает клетку */
        g->occ[idx(g->body[tail].x, g->body[tail].y)] = 0;
    }
    if (g->occ[idx(nx, ny)]) { g->state = SNAKE_OVER; return 1; }
    g->head = (uint16_t)((g->head + 1) % SNAKE_MAX);
    g->body[g->head].x = (uint8_t)nx;
    g->body[g->head].y = (uint8_t)ny;
    g->occ[idx(nx, ny)] = 1;
    if (eat) {
        g->len++;
        g->score += 10;
        if (g->step_ticks > 2 && g->len % 5 == 0) { g->step_ticks--; }   /* ускорение */
        place_food(g);
    }
    return 1;
}

int snake_tick(snake_t *g, uint16_t keys)
{
    snake_state_t before = g->state;
    handle_keys(g, keys);
    if (g->state != SNAKE_RUN) { return g->state != before; }
    if (++g->tick < g->step_ticks) { return 0; }
    g->tick = 0;
    return step(g);
}

int snake_cell(const snake_t *g, int x, int y)
{
    if (x == g->food.x && y == g->food.y) { return 3; }
    snake_pt_t h = g->body[g->head];
    if (x == h.x && y == h.y) { return 2; }
    return g->occ[idx(x, y)] ? 1 : 0;
}

/* RGB → YUV (BT.601, как z50_rgb_yuv модели) */
static void rgb_yuv(uint8_t r, uint8_t g, uint8_t b, uint8_t *y, uint8_t *u, uint8_t *v)
{
    int Y = ((66 * r + 129 * g + 25 * b + 128) >> 8) + 16;
    int U = ((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128;
    int V = ((112 * r - 94 * g - 18 * b + 128) >> 8) + 128;
    *y = (uint8_t)(Y < 0 ? 0 : Y > 255 ? 255 : Y);
    *u = (uint8_t)(U < 0 ? 0 : U > 255 ? 255 : U);
    *v = (uint8_t)(V < 0 ? 0 : V > 255 ? 255 : V);
}

void osd_fill_rect(const osd_surface_t *s, int x, int y, int w, int h,
                   uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    uint8_t Y, U, V;
    rgb_yuv(r, g, b, &Y, &U, &V);
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s->w) { w = s->w - x; }
    if (y + h > s->h) { h = s->h - y; }
    x &= ~1; w = (w + 1) & ~1;       /* цвет пишется парами пикселей */
    for (int j = y; j < y + h; j++) {
        uint8_t *c = s->color + j * s->color_stride + x * 2;
        uint8_t *al = s->alpha + j * s->alpha_stride + x;
        for (int i = 0; i < w; i += 2, c += 4) {
            c[0] = Y; c[1] = Y; c[2] = U; c[3] = V;
            al[i] = a; al[i + 1] = a;
        }
    }
}

void snake_render(const snake_t *g, const osd_surface_t *s)
{
    int cw = s->w / SNAKE_W, ch = s->h / SNAKE_H;
    int ox = (s->w - cw * SNAKE_W) / 2, oy = (s->h - ch * SNAKE_H) / 2;
    osd_fill_rect(s, 0, 0, s->w, s->h, 0, 0, 0, 160);           /* полупрозрачный фон */
    for (int y = 0; y < SNAKE_H; y++) {
        for (int x = 0; x < SNAKE_W; x++) {
            int c = snake_cell(g, x, y);
            if (!c) { continue; }
            uint8_t r = c == 3 ? 240 : 40, gg = c == 3 ? 60 : c == 2 ? 255 : 200, b = 60;
            osd_fill_rect(s, ox + x * cw + 1, oy + y * ch + 1, cw - 2, ch - 2, r, gg, b, 255);
        }
    }
    if (g->state == SNAKE_OVER || g->state == SNAKE_PAUSE) {    /* полоса-индикатор */
        uint8_t red = g->state == SNAKE_OVER ? 255 : 255, grn = g->state == SNAKE_OVER ? 40 : 200;
        osd_fill_rect(s, ox, oy + ch * SNAKE_H / 2 - ch, cw * SNAKE_W, ch * 2, red, grn, 40, 200);
    }
}
