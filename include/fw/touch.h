/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/touch.h — тачскрин: состояние касания в RAM.
 *
 * Камерная сессия 2026-11-09 (S70R, USB FEE2, только чтение, видеорежим,
 * тач работает и при подключённом USB). Отчёты emulator/reports/usb-captures/
 * touch-e02, touch-e03; таблица — docs/KEYMAP-Z50-RU.md §4.
 * Классы: [К] камера, [S] статика, [ГИПОТЕЗА].
 *
 * Тач идёт НЕ через внешний MCU: ни одного кадра MCU при касаниях [К]. Сервис —
 * BTouchPanelService / CTouchPanelInfoService (RTTI). Блок состояния лежит в
 * области, с которой работают 0x101ac1f2 / 0x101ac340 (таблица 0x10646110) [S].
 */
#ifndef RECON_FW_TOUCH_H
#define RECON_FW_TOUCH_H

#include <stdint.h>

#define TOUCH_EVENT_COUNTER  0xc18171a4u /* +0x100 на каждое касание и отпускание [К] */
#define TOUCH_HOLD           0xc18171acu /* 1 после ~0,45 с удержания [К] */
#define TOUCH_DOWN           0xc18171b4u /* 1, пока палец на экране [К] */
#define TOUCH_HOLD_MS        0xc18171c8u /* длительность удержания, мс (шаг ~100–200) [К] */
#define TOUCH_XY             0xc18171d4u /* (Y << 16) | X, пиксели экрана 720x480 [К] */
/* Сенсорные значки интерфейса (лупа +/−, DISP) [К touch-icons]: касание значка
 * перехватывает слой кнопок — XY и TOUCH_DOWN НЕ обновляются; вместо этого: */
#define TOUCH_ICON           0xc181715cu /* номер нажатого значка, 0 = нет (копия в 0xc1817160) [К] */
#define TOUCH_ICON_COPY      0xc1817160u
#define TOUCH_ICON_ZOOM_IN   1u          /* лупа + [К] */
#define TOUCH_ICON_ZOOM_OUT  2u          /* лупа − [К] */
#define TOUCH_ICON_DISP      4u          /* DISP [К]; 1/2/4 похоже на битовую маску [ГИПОТЕЗА] */
#define TOUCH_ON_ICON_FLAG   0x01000000u /* бит в TOUCH_EVENT_COUNTER, пока нажат значок [К] */

#define TOUCH_X(xy)          ((uint16_t)((xy) & 0xffffu))
#define TOUCH_Y(xy)          ((uint16_t)((xy) >> 16))
#define TOUCH_SCREEN_W       720u
#define TOUCH_SCREEN_H       480u

/* Таблица имён жестов [S]: 0x106461b8, 27 указателей на строки. Индексы:
 * 0 NotDecide, 1 TouchOn, 2 Slide, 3 Flick, 4 TouchRepeat, 5 SlideHold,
 * 6 1PointTouch, 7 2PointTouch, 8 Pinch, 9 Cancel, 10 Error, 11 Undefined,
 * 12 Off, 13 On, 14 Undefined, 15 Off, 16..23 направления (Right, DownRight,
 * Down, DownLeft, Left, UpLeft, Up, UpRight), 24 In, 25 Out, 26 Undefined. */
#define TOUCH_GESTURE_NAMES  0x106461b8u

typedef struct {
    uint32_t event_counter; /* 0xc18171a4 */
    uint32_t pad0;
    uint32_t hold;          /* 0xc18171ac */
    uint32_t pad1;
    uint32_t down;          /* 0xc18171b4 */
    uint32_t pad2[4];
    uint32_t hold_ms;       /* 0xc18171c8 */
    uint32_t pad3[2];
    uint32_t xy;            /* 0xc18171d4 */
} touch_state_t;            /* наложение на 0xc18171a4; поля pad* не изучены */

#endif /* RECON_FW_TOUCH_H */
