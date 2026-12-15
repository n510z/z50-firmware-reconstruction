/*
 * Reconstruction project — Nikon Z50 C2.60.
 * drivers/imp_tiles.c — расчёт тайлов IMP (курированная реконструкция
 * imp_tiles_compute 0x100bc20a).
 *
 * Контракт [S, декомпил 0x100bc20a]:
 *   desc: +0 type (u8; type==2 → выравнивание 0x20, иначе 0x40), +4 W (u16)
 *   dual (int): учитывается ТОЛЬКО при W > 0x7b0: n = (шаг+3) & ~1
 *   n: W <= 0x400 → 1; W <= 0x7b0 → 2; иначе (W-0x401)/0x3b0 + 2
 *   out (5 x u16):
 *     [0] first  = align * ceil((делимая часть) / align) — при n>=3 = mid+align
 *     [1] mid    = выровненный базовый размер (0x400-ограничен при n>2)
 *     [2] last   = W - first - mid*(n-3)... контракт: W + (0x50-mid)*(n-2), минус first, +0x50
 *     [3] overlap= 0x28 (40) при n>1, иначе 0
 *     [4] n (младший байт)
 *   Камерные примеры [К S88]: 4000 dual → 6 тайлов (736/736/720); 1866 → 2
 *   (992/954); 3446 → 4 (928/928/902).
 *
 * Доказательство эквивалентности: tools/verify_recon.py diff-funcs
 * (побайтовое сравнение с оригиналом 0x100bc20a в Unicorn).
 */
#include <stdint.h>

void imp_tiles_compute(const uint8_t *desc, int dual, uint16_t *out)
{
    uint32_t w = (uint32_t)desc[4] | ((uint32_t)desc[5] << 8);
    uint32_t n;
    if (w < 0x401u) {
        n = 1;
    } else {
        n = 2;
        if (w > 0x7b0u) {
            uint32_t q = (w - 0x401u) / 0x3b0u;
            n = q + 2;
            if (dual != 0) {
                n = (q + 3u) & ~1u;
            }
        }
    }

    uint32_t align = (desc[0] == 2) ? 0x20u : 0x40u;

    uint32_t base = ((w + n * 0x50u - 0x50u) / n) / align * align;
    uint32_t mid = 0;
    if (n > 2) {
        mid = base + align;
        if (mid > 0x400u) {
            mid = base;                    /* 0x400-ограничение [S] */
        }
    }

    uint32_t rest = (0x50u - mid) * (n - 2u) + w;   /* сумма last-частей */
    uint16_t first;
    if (n < 3u) {
        first = (uint16_t)(align * ((align + (rest + 0x50u) / 2u - 1u) / align));
    } else {
        first = (uint16_t)(base + align);
    }

    out[0] = first;
    out[1] = (uint16_t)mid;
    out[2] = (uint16_t)((uint16_t)rest - first + 0x50u);
    out[3] = (n == 1u) ? 0u : 0x28u;
    /* [S] оригинал пишет ТОЛЬКО младший байт out[4] (*(char*)(param_3+4)),
     * старший байт не трогается — сохраняем байт-точную семантику. */
    ((uint8_t *)out)[8] = (uint8_t)n;
}
