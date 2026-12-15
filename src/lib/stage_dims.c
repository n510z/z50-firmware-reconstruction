/*
 * Reconstruction project — Nikon Z50 C2.60.
 * lib/stage_dims.c — подготовка масштабных слов ступени ресайзера.
 *
 * ЧИСТАЯ функция (без внешних вызовов) — пригодна для байт-точного
 * Unicorn-диффа против оригинала 0x100cb018 [Thumb, S].
 * Включается в EG-RECON.BIN (build_image.py) как stage_dims_prepare.
 *
 * Контракт [S] (декомпилят 0x100cb018):
 *   w/h == 0xffff  -> считается 0x1000 («нет ограничения»)
 *   cap  = (type==0 ? 2 : 4) << 8, потолок 0x3ff
 *   out[0] = clamp(max(w>>3, 0x100), cap); out[1] — то же для h
 *   out[2] = 0x400000 / out[0]; out[3] = 0x400000 / out[1]
 *   возврат 1
 */
#include <stdint.h>

#define ORIG_STAGE_DIMS_PREPARE 0x100cb018u

int stage_dims_prepare(unsigned type, unsigned w, unsigned h, unsigned short out[4])
{
    unsigned cap8;
    if (w == 0xffffu) w = 0x1000u;
    if (h == 0xffffu) h = 0x1000u;
    cap8 = (type == 0 ? 2u : 4u) << 8;
    if (cap8 > 0x3ffu) cap8 = 0x3ffu;
    out[0] = (unsigned short)(w >> 3);
    out[1] = (unsigned short)(h >> 3);
    if ((w >> 3) < 0x100u) out[0] = 0x100;
    if ((h >> 3) < 0x100u) out[1] = 0x100;
    if (out[0] > cap8) out[0] = (unsigned short)cap8;
    if (out[1] > cap8) out[1] = (unsigned short)cap8;
    out[2] = (unsigned short)(0x400000u / out[0]);
    out[3] = (unsigned short)(0x400000u / out[1]);
    return 1;
}
