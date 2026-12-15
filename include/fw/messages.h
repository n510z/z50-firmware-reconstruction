/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/messages.h — идентификаторы сообщений между сервисами (наблюдённые константы).
 * Доставка: через runtime-стабы (0x100e3fbe и семейство) — вызовы собираются в RAM,
 * статический xref их не видит («нет вызовов» != «не вызывается»).
 */
#ifndef RECON_MESSAGES_H
#define RECON_MESSAGES_H

/* IMP job service */
#define MSG_IMP_JOB_SETUP     0x42180802u  /* setup (задача IMPMIPU0/1) */
#define MSG_IMP_JOB_OK        0x42180803u  /* результат ok */
#define MSG_IMP_JOB_ALT       0x42180806u
#define MSG_IMP_BUSY_DUAL     0x42180808u  /* busy-dual (0xc180afe0) */
#define MSG_IMP_JOB_ERROR     0x4218080bu

/* Buffer-size query */
#define MSG_BUFSZ_QUERY       0x43100008u
#define MSG_BUFSZ_QUERY2      0x43100009u

/* Кадры / capture FSM */
#define MSG_CAP_FRAME         0x4190006u   /* evflag 0xc255903c bit 0x20 */
#define MSG_CAP_FRAME_DONE    0x4190008u   /* на кадр */
#define MSG_CAP_FRAME_000C    0x419000cu   /* FSM 4->5 (FUN_100799be) */
#define MSG_CAP_DISPATCH_A    0x4180041u
#define MSG_CAP_DISPATCH_B    0x41a0041u
#define MSG_STATUS_BACKEND    0x41082800u  /* диспетчер 0x101165e0, status[8] */

/* ISP статус-цикл: 0x21/0x8/0x10/0x40; бит 6 (0x40) = конец кадра [Q] */
#define ISP_STATUS_IDLE       0x21u
#define ISP_STATUS_S1         0x08u
#define ISP_STATUS_S2         0x10u
#define ISP_STATUS_FRAME_END  0x40u

/* Кодер: завершение = IRQ106 + 4 миниатюры + event 0x40, иначе jpeg_mask 0x19 и повисание [Q E2] */
#define ENC_EVENT_DONE        0x40u

#endif /* RECON_MESSAGES_H */
