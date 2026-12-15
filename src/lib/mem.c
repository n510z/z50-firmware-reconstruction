/*
 * Reconstruction project — Nikon Z50 C2.60.
 * lib/mem.c — libc: memcpy / memset / heap.
 *
 * Тела memcpy/memset в EG верифицированы декомпиляцией (адреса [U]):
 *   memcpy 0x10172fb4 — векторизованный: цикл по 32 байта, затем 16/8/4/2/1;
 *   memset 0x10173018.
 * Ниже — портируемая реконструкция той же семантики (финальный код прошивки
 * должен использовать именно адресные реализации образа).
 *
 * heap: malloc 0x10172348 = heap_alloc_core(0x101723ee)(n*0x14 - 0x3e069468, n)
 *   [U] — обёртка над ядром аллокатора; free 0x1017235a.
 */
#include <stddef.h>
#include <stdint.h>

void *memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    /* 32-байтовые строки (в образе — LDM/STM по 8 регистров) */
    while (n >= 32u) {
        uint32_t t0 = *(const uint32_t *)(s + 0), t1 = *(const uint32_t *)(s + 4);
        uint32_t t2 = *(const uint32_t *)(s + 8), t3 = *(const uint32_t *)(s + 12);
        uint32_t t4 = *(const uint32_t *)(s + 16), t5 = *(const uint32_t *)(s + 20);
        uint32_t t6 = *(const uint32_t *)(s + 24), t7 = *(const uint32_t *)(s + 28);
        *(uint32_t *)(d + 0)  = t0;  *(uint32_t *)(d + 4)  = t1;
        *(uint32_t *)(d + 8)  = t2;  *(uint32_t *)(d + 12) = t3;
        *(uint32_t *)(d + 16) = t4;  *(uint32_t *)(d + 20) = t5;
        *(uint32_t *)(d + 24) = t6;  *(uint32_t *)(d + 28) = t7;
        s += 32; d += 32; n -= 32;
    }
    if (n & 16u) { /* 16 байт */
        *(uint32_t *)(d + 0) = *(const uint32_t *)(s + 0);
        *(uint32_t *)(d + 4) = *(const uint32_t *)(s + 4);
        *(uint32_t *)(d + 8) = *(const uint32_t *)(s + 8);
        *(uint32_t *)(d + 12) = *(const uint32_t *)(s + 12);
        s += 16; d += 16;
    }
    if (n & 8u) { /* 8 байт */
        *(uint32_t *)(d + 0) = *(const uint32_t *)(s + 0);
        *(uint32_t *)(d + 4) = *(const uint32_t *)(s + 4);
        s += 8; d += 8;
    }
    if (n & 4u) { *(uint32_t *)d = *(const uint32_t *)s; s += 4; d += 4; }
    if (n & 2u) { *(uint16_t *)d = *(const uint16_t *)s; s += 2; d += 2; }
    if (n & 1u) { *d = *s; }
    return dst;
}

void *memset(void *dst, int c, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    unsigned char v = (unsigned char)c;
    /* В образе 0x10173018 — выровненные строковые записи; реконструкция портируемая */
    while (n--) { *d++ = v; }
    return dst;
}

/* --- Кэш (v7, Cortex-A15) ---
 * Верифицированные точки входа EG:
 *   cache_clean             0x101db010
 *   cache_invalidate        0x101db04c
 *   cache_clean_invalidate  0x101db080
 * ОБЯЗАТЕЛЬНЫ перед чтением DMA-памяти (сенсор/IMP/кодер/SD),
 * иначе «пустые» чтения (урок S27/S28: стейл-строки WC-заголовка).
 * Тела — ассемблерные (MCR/PUSH), из декомпиляции не восстанавливаются;
 * в от-источника сборке подставлять эквиваленты armcc/GCC intrinsics. */
void cache_clean(void *addr, unsigned len)             { (void)addr; (void)len; /* 0x101db010 */ }
void cache_invalidate(void *addr, unsigned len)        { (void)addr; (void)len; /* 0x101db04c */ }
void cache_clean_invalidate(void *addr, unsigned len)  { (void)addr; (void)len; /* 0x101db080 */ }
