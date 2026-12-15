/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/stubs.c — тестовые дубли для функций, реальные тела которых живут
 * ВНЕ EG (ядро T-Kernel) или не восстанавливаются из декомпилята.
 *
 * ЭТО НЕ КОД ПРОШИВКИ: это двойники для автономного исполняемого образа.
 * В прошивке реальные адреса: settings_get_u32 = 0x10172412 [S] и т.п.
 */
#include <stdint.h>

/* settings_get_u32: 0x10172412(id) [S]. Для самотеста setting 0x158e
 * (movie-гейт D1A6) возвращает 1 — состояние «отладка разрешена» [К S70R+]. */
uint32_t settings_get_u32(uint32_t id)
{
    (void)id;
    return 1u;
}
