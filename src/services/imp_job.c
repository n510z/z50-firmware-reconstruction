/*
 * Reconstruction project — Nikon Z50 C2.60.
 * services/imp_job.c — сервис IMP-задач: acquire/run/wait + протокол сообщений.
 *
 * Реконструировано из декомпилята; классы доказательности проставлены.
 * Оригиналы:
 *   imp_acquire  0x100e211a  [S]  (запрос задачи через msg 0x42180810)
 *   imp_run      0x100e1718  [S]  (запуск конвейера, ожидание, ошибки)
 *   imp_wait     0x100e1512  [S]  (event-loop ожидания завершения)
 *   disp 0x101165e0          [S]  (бэкенд статуса 0x41082800 — отдельно, ниже)
 *
 * КАК ЭТО РАБОТАЕТ (сводка для правок):
 *   Объекты синхронизации: флаги T-Kernel на дескрипторах IMP
 *     IMP0 = 0xc1d8811c, IMP1 = 0xc1d88288 [К блюпринт; S].
 *     Обёртки: FUN_1011014c(handle, mask) = ожидание/очистка группы маски,
 *              FUN_10110154(handle, mask, &out) = wait-с получившимися битами,
 *              FUN_10110174(handle, ctx, cb, lab) = подписка обработчика.
 *     Группы масок [S]: 0xc0 — вход в wait, 0x110 — рабочая фаза run,
 *     0x120 — фаза ack/выключения. Биты результата: 0x01/0x10 — норма,
 *     0x80 — ошибка, 0x100 — idle-ack.
 *
 *   Протокол сообщений IMP-job (отправка через ops->send @param+0xc,
 *   аргумент ops+0x18) [S]:
 *     0x42180810 — acquire: запрос дескриптора задачи (imp_acquire)
 *     0x42180804 — start: команда запуска конвейера
 *     0x42180803 — done: успешное завершение
 *     0x42180806 — abort/стоп с уведомлением
 *     0x4218080b — fatal/error (после него imp_reset + пере-инициализация)
 *   (блюпринт дополнительно знал 0x42180802/08 — другие ветки job-сервиса.)
 *
 *   Колбэки [S]: running 0x100e167f (IMP0)/0x100e15fd (IMP1),
 *   idle 0x100e1443/0x100e13f1; в dual-режиме на IMP0 вешается ещё и
 *   imp1_running_cb — синхронный старт пары.
 *
 *   Ошибки: imp_reset(ctx) (0x10110c30), при dual — reset обеих + FUN_100e2626
 *   (пере-инициализация пары). Успех: пост-обработка FUN_101112e2(ctx,
 *   &DAT_c180b010+unit) — пост-таблица 0x113691e0..0x11369580 (её читатели:
 *   0x10125248 / 0x10126074 / 0x101271c4).
 */
#include "ghidra_types.h"

#include <string.h>

/* --- оригинальные адреса --- */
#define ORIG_IMP_ACQUIRE 0x100e211au
#define ORIG_IMP_RUN     0x100e1718u
#define ORIG_IMP_WAIT    0x100e1512u
#define ORIG_STATUS_DISP 0x101165e0u

/* --- внешние зависимости (авто-дерево) --- */
extern void     tk_lock_pair(unsigned handle, unsigned mask);      /* 0x1011014c */
extern int      tk_wait_pair(unsigned handle, unsigned mask, int *out); /* 0x10110154 */
extern int      tk_subscribe(unsigned handle, void *ctx, void *cb, void *lab); /* 0x10110174 */
extern void     imp_apply_config(void *ctx);                        /* 0x10110d8e */
extern void     imp_ack_config(void *ctx);                          /* 0x10110da8 */
extern void     imp_set_irq_handler(void *ctx, void *cb);           /* 0x1011103a */
extern void     imp_post_process(void *ctx, void *post_slot);       /* 0x101112e2 */
extern void     imp_reset(void *ctx);                               /* 0x10110c30 */
extern void     imp_pair_reinit(void);                              /* 0x100e2626 */

#define IMP0_HANDLE 0xc1d8811cu
#define IMP1_HANDLE 0xc1d88288u

/* сообщения IMP-job [S] */
#define IMP_MSG_ACQUIRE 0x42180810u
#define IMP_MSG_START   0x42180804u
#define IMP_MSG_DONE    0x42180803u
#define IMP_MSG_ABORT   0x42180806u
#define IMP_MSG_FATAL   0x4218080bu

/* интерфейс отправителя [S]: param_2 = { ..., +0x0c: send(msg, id), +0x18: id } */
typedef struct {
    unsigned char pad0[0x0c];
    void (*send)(unsigned msg, unsigned job_id);
    unsigned char pad10[0x18 - 0x10];
    unsigned job_id;
} imp_ops_t;

/* RAM-состояние сервиса [S] (адреса — для диффа/патчей) */
extern unsigned char DAT_c180afe4;  /* IMP0 dual-готовность */
extern unsigned char DAT_c180afe8;  /* IMP1 dual-готовность */
extern void *DAT_c180aff0;          /* текущий ctx run */
extern unsigned DAT_c180affc, DAT_c180b000, DAT_c180b004;
extern int DAT_c180b010, DAT_c180b014;   /* пост-слоты 0/1 */

/* колбэки (метки кода) [S] */
void imp0_running_cb(unsigned a, unsigned b);   /* 0x100e167f */
void imp1_running_cb(unsigned a, unsigned b);   /* 0x100e15fd */
void imp0_idle_cb(unsigned a, unsigned b);      /* 0x100e1443 */
void imp1_idle_cb(unsigned a, unsigned b);      /* 0x100e13f1 */

/* ============================== imp_acquire ============================= */

/* [S] 0x100e211a: запрос задачи у job-сервиса: локальная {msg 0x42180810,
 * cb = точка возврата} -> блокирующая отправка через объект IMPMIPU0
 * (lock 2 / send / wait 2 / lock 2). Реконструкция потока; точные поля
 * запроса — bzero(0x1c)+id (см. авто-файл 100e211a). */
void imp_acquire_request(void)
{
    unsigned char req[0x1c];
    int ack = 0;

    memset(req, 0, sizeof req);
    /* req: msg id 0x42180810 @+0, callback @+? (оригинал: local_1c=&LAB) */
    tk_lock_pair(IMP0_HANDLE, 2);
    /* FUN_100e210a(req) — отправка через очередь задач IMP */
    tk_lock_pair(IMP0_HANDLE, 2);
    (void)ack;
}

/* ================================ imp_wait ============================== */

/* [S] 0x100e1512: ждать завершения задачи на handle с базовой маской.
 * Возврат (в hi/lo паре): 0 = успех, 1 = ушёл в idle-обработку, 2 = ошибка. */
int imp_wait(imp_ops_t *ops, void *ctx, unsigned handle, unsigned base_mask)
{
    int flags = 0, state = 0, sub, rc;

    tk_lock_pair(handle, 0xc0);
    do {
        int rc = tk_wait_pair(handle, base_mask | 0x40, &flags);
        sub = tk_subscribe(handle, ctx, (void *)0x100e14ab, (void *)0x100e14f8);
        if (sub != 0) {
            if (state == 1)
                imp_ack_config(ctx);
            tk_wait_pair(handle, base_mask | 0x80, &flags);
            if (flags & 0x80) {           /* (flags<<0x18)<0 = бит 0x80 */
                /* FUN_100e14aa(ctx, state) — обработка ошибки подписки */
                return 1;
            }
        }
        if (flags & 0x100) {              /* бит idle-ack */
            if (flags & 0x11)
                return 0;
            return 2;
        }
        if (flags & 0x11)
            return 0;
    } while (rc != 0);
    return 0;
}

/* ================================ imp_run =============================== */

/* [S] 0x100e1718: запуск задачи.
 *   ctx+4: unit (0=IMP0, 1=IMP1); ops: отправитель сообщений;
 *   dual: 1 = синхронный запуск ПАРЫ (IMP0+IMP1) — dual-IMP 4K [К]. */
void imp_run(void *ctx, imp_ops_t *ops, int dual)
{
    unsigned handle;
    int rc, ack = 0;
    void *running_cb, *idle_cb;
    unsigned unit = ((unsigned char *)ctx)[4];

    running_cb = (unit == 0) ? (void *)imp0_running_cb : (void *)imp1_running_cb;
    if (unit == 0) DAT_c180affc = 0; else DAT_c180b000 = 0;
    DAT_c180b004 = dual ? 0u : 0xffffffffu;
    DAT_c180aff0 = ctx;
    imp_set_irq_handler(ctx, running_cb);
    if (dual)
        imp_set_irq_handler(0, (void *)imp1_running_cb);
    handle = (unit == 0) ? IMP0_HANDLE : IMP1_HANDLE;

    tk_lock_pair(handle, 0x110);
    imp_apply_config(ctx);
    ops->send(IMP_MSG_START, ops->job_id);

    rc = imp_wait(ops, ctx, handle, 0x110);
    tk_lock_pair(handle, 0x110);
    if (rc == 0) {
        tk_lock_pair(handle, 0x120);
        if (unit == 0) DAT_c180afe4 = 1; else DAT_c180afe8 = 1;
        imp_ack_config(ctx);
        tk_wait_pair(handle, 0x120, &ack);
        if (!(ack & 0x100)) {              /* нет idle-ack */
            tk_lock_pair(handle, 0x120);
            rc = 2;
        } else {
            tk_lock_pair(handle, 0x120);
            goto success;
        }
    } else if (rc == 2) {
        rc = 2;
    }

    if (rc != 0) {
        /* error/fatal: сброс (в dual — обеих) + пере-инициализация */
        if (dual == 0) {
            imp_reset(ctx);
        } else {
            imp_reset(0);
            imp_reset(0);
            imp_pair_reinit();
        }
        imp_set_irq_handler(ctx, (unit == 0) ? (void *)imp0_idle_cb
                                             : (void *)imp1_idle_cb);
        if (dual)
            imp_set_irq_handler(0, (void *)imp1_idle_cb);
        ops->send(rc == 2 ? IMP_MSG_FATAL : IMP_MSG_ABORT, ops->job_id);
        return;
    }
    return;

success:
    if (dual == 0) {
        imp_post_process(ctx, &DAT_c180b010 + unit);
        imp_reset(ctx);
    } else {
        imp_post_process(0, &DAT_c180b010);
        imp_post_process(0, &DAT_c180b014);
        imp_reset(0);
        imp_reset(0);
        imp_pair_reinit();
    }
    imp_set_irq_handler(ctx, (unit == 0) ? (void *)imp0_idle_cb
                                         : (void *)imp1_idle_cb);
    if (dual)
        imp_set_irq_handler(0, (void *)imp1_idle_cb);
    ops->send(IMP_MSG_DONE, ops->job_id);
}

/* ==================== диспетчер бэкенда статуса ========================= */

/* [S] 0x101165e0 — receive-dispatch сообщения 0x41082800 (status[8]).
 * FUN_10116eca(status) -> битовая маска событий; маска управляет ТАБЛИЦЕЙ
 * указателей-обработчиков в RAM (заполняется при регистрации сервисов):
 *
 *   бит 0        -> DAT_c18066a0      бит 6        -> DAT_c18066a4
 *   бит 1        -> DAT_c18066b0      бит 7        -> DAT_c18066a8
 *   биты 2|3     -> DAT_c180669c      бит 9        -> DAT_c1806694
 *   бит 4        -> DAT_c18066b8      бит 10       -> DAT_c1806698
 *   бит 5        -> DAT_c1806690      бит 11       -> DAT_c18066ac
 *   бит 28       -> DAT_c18066b4
 *
 * Это механизм «невидимых» косвенных вызовов: обработчики пишутся в RAM при
 * инициализации (fp-рёбра в callgraph), статический xref их не связывает.
 * Типовой обработчик: (void f(unsigned param_1, unsigned status_word)). */
typedef void (*status_handler_t)(unsigned, unsigned);

extern status_handler_t DAT_c1806690, DAT_c1806694, DAT_c1806698, DAT_c180669c;
extern status_handler_t DAT_c18066a0, DAT_c18066a4, DAT_c18066a8, DAT_c18066ac;
extern status_handler_t DAT_c18066b0, DAT_c18066b4, DAT_c18066b8;
extern unsigned status_event_mask(unsigned status);   /* 0x10116eca [S] */

void capture_status_dispatch(unsigned param_1, unsigned status)
{
    unsigned m = status_event_mask(status);

    if ((m & 1u) && DAT_c18066a0) DAT_c18066a0(param_1, status);
    if ((m & 2u) && DAT_c18066b0) DAT_c18066b0(param_1, status);
    if ((m & 0xcu) && DAT_c180669c) DAT_c180669c(param_1, status);
    if ((m & 0x10u) && DAT_c18066b8) DAT_c18066b8(param_1, status);
    if ((m & 0x20u) && DAT_c1806690) DAT_c1806690(param_1, status);
    if ((m & 0x40u) && DAT_c18066a4) DAT_c18066a4(param_1, status);
    if ((m & 0x80u) && DAT_c18066a8) DAT_c18066a8(param_1, status);
    if ((m & 0x200u) && DAT_c1806694) DAT_c1806694(param_1, status);
    if ((m & 0x400u) && DAT_c1806698) DAT_c1806698(param_1, status);
    if ((m & 0x800u) && DAT_c18066ac) DAT_c18066ac(param_1, status);
    if ((m & 0x10000000u) && DAT_c18066b4) DAT_c18066b4(param_1, status);
}
