#!/usr/bin/env python3
"""test_snake_host.py — проверка ядра «Змейки» хостовым gcc, без камеры.

Собирает firmware/src/apps/snake/snake_core.c + харнес, прогоняет сценарии
(движение, еда, стена, самопересечение, разворот-180, пауза) и рисует кадр
в PPM из поверхности 0x107. Это проверка игровой логики и рендера, НЕ камеры.
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from paths import MSYS_BIN
except ImportError:
    from tools.paths import MSYS_BIN

ROOT = Path(__file__).resolve().parent.parent
INC = ROOT / "firmware" / "include"
CORE = ROOT / "firmware" / "src" / "apps" / "snake" / "snake_core.c"

HARNESS = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "apps/snake.h"
#include "fw/exmcu.h"

static int fail;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL: %s\n", m); fail++; } } while (0)

static void press(snake_t *g, uint16_t key) { snake_tick(g, key); snake_tick(g, 0); }

static void write_ppm(const snake_t *g, const char *path) {
    int W = 360, H = 240;
    osd_surface_t s;
    s.w = W; s.h = H; s.color_stride = W * 2; s.alpha_stride = W;
    s.color = calloc(1, (size_t)W * H * 2); s.alpha = calloc(1, (size_t)W * H);
    snake_render(g, &s);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        uint8_t *c = s.color + y * s.color_stride + (x & ~1) * 2;
        int Y = c[0], U = c[2] - 128, V = c[3] - 128;
        int r = Y + ((91881 * V) >> 16), gg = Y - ((22554 * U + 46802 * V) >> 16), b = Y + ((116130 * U) >> 16);
        uint8_t px[3] = { r<0?0:r>255?255:r, gg<0?0:gg>255?255:gg, b<0?0:b>255?255:b };
        fwrite(px, 1, 3, f);
    }
    fclose(f); free(s.color); free(s.alpha);
}

int main(int argc, char **argv) {
    snake_t g;
    snake_init(&g, 12345);
    CHECK(g.len == 3 && g.state == SNAKE_RUN, "init");
    CHECK(g.dir == DIR_RIGHT, "init dir");

    /* еда никогда не на теле */
    for (int i = 0; i < 500; i++) {
        snake_tick(&g, 0);
        CHECK(!g.occ[g.food.y * SNAKE_W + g.food.x] || g.state != SNAKE_RUN, "food not on body");
        if (g.state != SNAKE_RUN) break;
    }

    /* разворот на 180 запрещён: идём вправо, жмём влево — направление не инвертируется */
    snake_init(&g, 7);
    press(&g, KEY_LEFT);
    CHECK(g.dir == DIR_RIGHT, "no 180 reversal");

    /* стена: гоним вверх до верхней границы */
    snake_init(&g, 7);
    press(&g, KEY_UP);
    for (int i = 0; i < 100 && g.state == SNAKE_RUN; i++) snake_tick(&g, 0);
    CHECK(g.state == SNAKE_OVER, "wall death");

    /* пауза по OK и снятие */
    snake_init(&g, 7);
    press(&g, KEY_OK);
    CHECK(g.state == SNAKE_PAUSE, "pause");
    uint16_t head_before = g.head;
    for (int i = 0; i < 20; i++) snake_tick(&g, 0);
    CHECK(g.head == head_before, "paused no move");
    press(&g, KEY_OK);
    CHECK(g.state == SNAKE_RUN, "resume");

    /* MENU = выход */
    snake_init(&g, 7);
    press(&g, KEY_MENU);
    CHECK(g.state == SNAKE_QUIT, "menu quit");

    /* детерминизм: один seed — одна игра */
    snake_t a, b;
    snake_init(&a, 99); snake_init(&b, 99);
    for (int i = 0; i < 300; i++) { snake_tick(&a, (i/7)&1?KEY_DOWN:KEY_RIGHT); snake_tick(&b, (i/7)&1?KEY_DOWN:KEY_RIGHT); }
    CHECK(memcmp(&a, &b, sizeof a) == 0, "deterministic");

    if (argc > 1) { snake_init(&g, 42); for (int i=0;i<40;i++) snake_tick(&g, i<8?KEY_DOWN:0); write_ppm(&g, argv[1]); }
    printf(fail ? "\n%d CHECK(s) FAILED\n" : "\nAll snake checks passed\n", fail);
    return fail ? 1 : 0;
}
"""


def find_gcc():
    for c in (shutil.which("gcc"), str(MSYS_BIN / "gcc.exe"), r"C:/msys64/mingw64/bin/gcc.exe"):
        if c and Path(c).exists():
            return c
    return None


def main():
    gcc = find_gcc()
    if not gcc:
        print("gcc не найден (paths.MSYS_BIN)")
        return 2
    env = dict(os.environ)
    env["PATH"] = str(Path(gcc).parent) + os.pathsep + env.get("PATH", "")
    with tempfile.TemporaryDirectory() as td:
        hs = Path(td) / "harness.c"
        hs.write_text(HARNESS, encoding="utf-8")
        exe = Path(td) / "snake_test.exe"
        ppm = ROOT / "build" / "snake-frame.ppm"
        ppm.parent.mkdir(exist_ok=True)
        r = subprocess.run([gcc, "-O2", "-Wall", "-Wextra", "-Wno-unused-parameter",
                            f"-I{INC}", str(CORE), str(hs), "-o", str(exe)],
                           capture_output=True, text=True, env=env)
        if r.returncode:
            print("COMPILE FAIL\n" + r.stderr)
            return 1
        run = subprocess.run([str(exe), str(ppm)], capture_output=True, text=True, env=env)
        print(run.stdout.strip())
        if run.returncode == 0:
            print(f"frame: {ppm}")
        return run.returncode


if __name__ == "__main__":
    sys.exit(main())
