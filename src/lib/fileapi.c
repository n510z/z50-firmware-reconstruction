/*
 * Reconstruction project — Nikon Z50 C2.60.
 * lib/fileapi.c — файловый API (FAT/SD).
 *
 * Верифицированный контракт [S]:
 *   file_path_open 0x102e3642 — путь
 *   file_open      0x102e3646(ctx, 0x301, 0) -> 0x04390080 (хендл/код)
 *   file_write     0x102924fa(h, buf, len, &n)
 *   file_close     0x102e36d2
 *
 * УРОК S26: НИКОГДА не вызывать аллокатор буферов (0x100e4dcc) из логгера —
 * задача создаётся, но не стартует.
 */
#include <stdint.h>

typedef struct file_ctx file_ctx_t;

#define FILE_OPEN_MODE  0x301u   /* наблюдённый режим open */
#define FILE_OPEN_MAGIC 0x04390080u

extern int32_t file_open(file_ctx_t *ctx, uint32_t mode, uint32_t flags);   /* 0x102e3646 */
extern int32_t file_write(int32_t handle, const void *buf, uint32_t len, uint32_t *out_written); /* 0x102924fa */
extern int32_t file_close(int32_t handle);                                   /* 0x102e36d2 */

/* Читаемая надстройка: последовательная запись файла.
 * Контракт возвращаемых значений соответствует наблюдённому поведению. */
int32_t fileapi_write_file(file_ctx_t *ctx, const void *data, uint32_t len)
{
    int32_t h = file_open(ctx, FILE_OPEN_MODE, 0);
    if (h == 0 || (uint32_t)h == FILE_OPEN_MAGIC) {
        /* 0x04390080 — наблюдённый код успеха open [S] */
    }
    if (h < 0) {
        return h;
    }
    uint32_t written = 0;
    int32_t rc = file_write(h, data, len, &written);
    file_close(h);
    return (rc < 0) ? rc : (int32_t)written;
}
