/*
 * Reconstruction project — Nikon Z50 C2.60.
 * drivers/sensor_request.c — построитель типа запроса к сенсору (ch8).
 *
 * ЧИСТАЯ функция (0 внешних вызовов) — байт-точный Unicorn-дифф против
 * оригинала 0x1011e0cc [Thumb, S]; включена в EG-RECON.BIN.
 *
 * Контракт [S] (декомпилят 0x1011e0cc, размер 0x58):
 *   Вход: пять полей сообщения запроса (param_4 НЕ используется — слот
 *   msg[3] в этой позиции пуст) + param_6.
 *   Выход: тип запроса 0..11 -> пишется в 0xc18fae0c[0] вызывающим
 *   (12 вызовов; sensor ctx 0xc18faf34, колонки blob2 — см. блюпринт §Сенсор).
 *
 * Карта классов (param_1 = msg[0]):
 *   0        -> param_6==1 ? (param_2==2 ? 4 : 3) : (param_2==2 ? 1 : 0)
 *   1, 3     -> 8
 *   2        -> 9
 *   4        -> как класс 0 при param_6==1  (param_2==2 ? 4 : 3)
 *   5        -> param_3==1 ? (param_5<=1 ? 7 : (param_5<=6 ? 6 : 0))
 *               : param_3==2 ? 5 : 0
 *   6        -> 10
 *   7        -> 11
 *   иное     -> 0
 *
 * Типы 7..11 соответствуют кадровым/специальным запросам блоба (записи
 * blob2 req0..req8 сняты с камеры [К]; req6≡req7).
 */
#include <stdint.h>

#define ORIG_SENSOR_REQUEST_TYPE_BUILD 0x1011e0ccu

uint32_t sensor_request_type_build(uint32_t param_1, uint32_t param_2,
                                   uint32_t param_3, uint32_t param_4,
                                   uint32_t param_5, uint32_t param_6)
{
    (void)param_4;   /* слот msg[3] не читается оригиналом [S] */
    switch (param_1) {
    case 0:
        break;
    case 1:
    case 3:
        return 8;
    case 2:
        return 9;
    case 4:
        goto case4;
    case 5:
        if (param_3 == 1) {
            switch (param_5) {
            case 0:
            case 1:
                return 7;
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                return 6;
            default:
                return 0;
            }
        }
        if (param_3 != 2)
            return 0;
        return 5;
    case 6:
        return 10;
    case 7:
        return 11;
    default:
        return 0;
    }
    if (param_6 != 1) {
        return (param_2 == 2) ? 1 : 0;
    }
case4:
    return (param_2 == 2) ? 4 : 3;
}
