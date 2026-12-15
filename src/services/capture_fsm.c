/*
 * Reconstruction project — Nikon Z50 C2.60.
 * services/capture_fsm.c — capture-конечный автомат и завершение кадра.
 *
 * Источник: блюпринт §7 п.9, §15 «Захват / FSM».
 *
 * Модуль 101f — capture-сервис, ТЕКУЩИЙ БЛОКЕР live view в эмуляции:
 * StartLV-ожидания (статус 0x3 на честном ожидании [Q S109]).
 *
 * Завершение кадра/FSM:
 *   msg 0x4190008 на кадр; бит 6 цикла статуса ISP (цикл 0x21/0x8/0x10/0x40);
 *   маски юнитов — таблица 0x11368a68; очередь третьей ступени 0xc233f2e0;
 *   in-flight счётчик 0xc261de14; FSM FE 0xc18db25c (строка 4 ждёт событие 2/6);
 *   отложенный стоп 0x100c7568 (0xc261dd58);
 *   диспетчеры 0x101165e0 (0x41082800, status[8]), 0x100793a1;
 *   FUN_100799be — 0x419000c на переходе 4->5; FUN_1007e50a — событие 2.
 *
 * Завершение кодера: статусы + IRQ106 + 4 миниатюры + event 0x40,
 * иначе jpeg_mask 0x19 и повисание [Q E2].
 */
#include "fw/messages.h"
#include "fw/contexts.h"
#include "hw/hw_map.h"

/* --- примитивы auto-дерева --- */
extern void capture_fsm_msg000c(void *ctx);    /* FUN_100799be: 0x419000c на 4->5 */
extern void capture_fsm_event2(void *ctx);     /* FUN_1007e50a */
extern void capture_delayed_stop(void *ctx);   /* 0x100c7568 */

/* Состояния FSM (наблюдённые переходы; полная машина не восстановлена) */
enum capture_state {
    CAP_ST_IDLE = 0,
    CAP_ST_4    = 4,     /* 4 -> 5 по 0x419000c */
    CAP_ST_5    = 5,
};

/* Прогон цикла статуса ISP: 0x21 -> 0x8 -> 0x10 -> 0x40(бит 6 = конец кадра). */
int capture_isp_frame_end(uint32_t status)
{
    return (status & ISP_STATUS_FRAME_END) != 0u;
}

/* Чтение статуса capture-блока. 0x20068210 основной, 0x20068140 второй. */
uint32_t capture_status_read(void)
{
    return *(volatile uint32_t *)CAP_STATUS;
}

/* Отложенный стоп записи (контракт 0x100c7568 + флаг 0xc261dd58). */
void capture_request_delayed_stop(void)
{
    *(volatile uint32_t *)CAPTURE_DELAYED_STOP = 1u;
    capture_delayed_stop((void *)CAPTURE_DELAYED_STOP);
}
