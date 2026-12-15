/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/kernel_main.c — main-задача EG-RECON v2 под ОФИЦИАЛЬНЫМ T-Kernel 2.0.
 *
 * Порядок: (1) 19 прежних selftest-контрактов [К] -> recon_results @0xc1800000
 *          (2) ОС-тесты: задачи/флаг/задержка через ШТАТНЫЕ tk_* вызовы
 *              (svc #6 + код 0x80NNAA00 — тот же ABI, что у стока Nikon)
 *              -> kernel_results (magic "KRN1") — символ kernel_results, адрес даёт линкер
 *          (3) паркинг в recon_checkpoint (символ для GDB-верификатора).
 *
 * Доказательство Я2: образ из исходников грузится моделью, ядро создаёт/
 * диспетчеризует задачи, обёртки стока обслуживаются официальным ядром.
 */
#include <stdint.h>
#include <stddef.h>
#include <tk/tkernel.h>

/* freestanding: memset из src/lib/mem.c (компилируется с selftest.c) */
extern void *memset(void *s, int c, unsigned n);

/* --- из selftest.c (пере-используем контракты) --- */
extern void recon_main(void);
extern void recon_checkpoint(void);

/* --- результаты ОС-тестов (отдельный блок, тот же принцип) --- */
#define KR_MAGIC 0x4B524E31u /* "KRN1" */
#define KR_MAX   16

typedef struct {
    uint32_t magic;
    uint32_t count;
    uint32_t passed;
    uint32_t failed;
    struct kr_item { uint32_t id, ok, expect, got; } items[KR_MAX];
} kernel_results_t;

kernel_results_t kernel_results;

static void kr_record(uint32_t id, uint32_t ok, uint32_t expect, uint32_t got)
{
    if (kernel_results.count < KR_MAX) {
        struct kr_item *it = &kernel_results.items[kernel_results.count++];
        it->id = id; it->ok = ok; it->expect = expect; it->got = got;
        if (ok) kernel_results.passed++; else kernel_results.failed++;
    }
}

/* --- ОС-тесты --- */

static ID g_worker;
static ID g_flg;
static volatile uint32_t g_worker_done;
static volatile uint32_t g_worker_prio_seen;

/* --- сервисный слой: imp_job-протокол на mbx (контракт firmware/src/services/imp_job.c) --- */
#define IMP_MSG_ACQUIRE 0x42180810u
#define IMP_MSG_START   0x42180804u
/* биты статуса: 0x01 готово (acquire-ack), 0x10 выполнено (done) — маски
 * 0xc0/0x110 из imp_job.c отображаются сюда же [S] */
#define IMP_BIT_READY 0x01u
#define IMP_BIT_DONE  0x10u

static ID g_imp_mbx;
static ID g_imp_flg;
static ID g_imp_srv;

typedef struct {
    T_MSG hdr;          /* очередь ядра (T-Kernel не копирует данные) */
    uint32_t msgid;     /* полезная нагрузка: id сообщения imp-протокола */
} imp_msg_t;

/* imp-сервер: полноценная задача-сервис, живёт на rcv_mbx (как сток:
 * задачи-события PTPIP/GuiAfEv1... сидят на очередях [S: TASK-ATLAS]) */
static void imp_server_task(INT stacd, void *exinf)
{
    (void)stacd; (void)exinf;
    for (;;) {
        T_MSG *msg = 0;
        ER ercd = tk_rcv_mbx(g_imp_mbx, &msg, TMO_FEVR);
        if (ercd == E_OK && msg != 0) {
            imp_msg_t *im = (imp_msg_t *)msg;
            if (im->msgid == IMP_MSG_ACQUIRE)
                tk_set_flg(g_imp_flg, IMP_BIT_READY);
            else if (im->msgid == IMP_MSG_START)
                tk_set_flg(g_imp_flg, IMP_BIT_DONE);  /* done 0x42180803 */
        }
    }
}

/* --- IRQ-драйвер: круг SGI → GIC → vectors.S → EIT → хендлер → флаг --- */
static ID g_irq_flg;

static void sdes_ack_isr(UINT dintno)   /* механика A2-цепи: бит → флаг */
{
    (void)dintno;
    tk_set_flg(g_irq_flg, 2u);
}

#define GICD_SGIR 0x2c001f00u  /* dist@0x2c001000 + 0xf00; SGI 5 → CPU0 */
#define EIT_IRQ_SGI5 37        /* EIT_IRQ(n)=32+n */

/* рабочий: ставит флаг бит1 и завершается явно (задача не возвращается) */
static void worker_task(INT stacd, void *exinf)
{
    (void)stacd; (void)exinf;
    g_worker_prio_seen = (uint32_t)tk_get_tid();
    g_worker_done = 1;
    tk_set_flg(g_flg, 2u);
    tk_ext_tsk();    /* [Q 2026-11-08] return из задачи = прыжок по мусорному lr */
}

static void run_kernel_tests(void)
{
    ER ercd;
    T_CTSK ctsk;
    T_CFLG cflg;
    UINT flgptn;
    ID tid0;
    SYSTIM t0, t1;

    kernel_results.magic = KR_MAGIC;
    kernel_results.count = kernel_results.passed = kernel_results.failed = 0;

    /* K1: get_tid в задаче -> валидный id */
    tid0 = tk_get_tid();
    kr_record(1, (tid0 >= 1) && (tid0 <= 64), 1, (uint32_t)tid0);

    /* K2: создать флаг */
    memset(&cflg, 0, sizeof(cflg));
    cflg.flgatr = TA_TFIFO | TA_WMUL;
    cflg.iflgptn = 0;
    ercd = tk_cre_flg(&cflg);
    kr_record(2, ercd > 0, 1, (uint32_t)ercd);
    g_flg = ercd;

    /* K3: рабочий-задача создана и стартована */
    memset(&ctsk, 0, sizeof(ctsk));
    ctsk.exinf = 0;
    ctsk.tskatr = TA_HLNG | TA_RNG0;
    ctsk.task = (FP)worker_task;
    ctsk.itskpri = 10;
    ctsk.stksz = 4096;
    ercd = tk_cre_tsk(&ctsk);
    kr_record(3, ercd > 0, 1, (uint32_t)ercd);
    g_worker = ercd;

    g_worker_done = 0;
    ercd = tk_sta_tsk(g_worker, 0);
    kr_record(4, ercd == E_OK, 0, (uint32_t)ercd);

    /* K5: флаг получен от рабочего (диспетчеризация реально прошла) */
    ercd = tk_wai_flg(g_flg, 2u, TWF_ORW, &flgptn, TMO_FEVR);
    kr_record(5, ercd == E_OK && (flgptn & 2u), 2, flgptn);

    /* K6: рабочий дошёл до конца (не deadlock) */
    kr_record(6, g_worker_done == 1, 1, g_worker_done);

    /* K7: dly_tsk реально спит по системному тику */
    tk_get_tim(&t0);
    tk_dly_tsk(50);
    tk_get_tim(&t1);
    kr_record(7, (t1.lo - t0.lo) >= 50, 1, (uint32_t)(t1.lo - t0.lo));

    /* K8: ref_tsk рабочего: после ext_tsk -> TS_DORMANT */
    {
        T_RTSK rtsk;
        ercd = tk_ref_tsk(g_worker, &rtsk);
        kr_record(8, ercd == E_OK && rtsk.tskstat == TTS_DMT,
                  TTS_DMT, (ercd == E_OK) ? rtsk.tskstat : 0xffffffffu);
    }

    /* ================= сервисный слой (Этап 1 плана) ================= */

    /* флаги imp-сервиса и IRQ */
    memset(&cflg, 0, sizeof(cflg));
    cflg.flgatr = TA_TFIFO | TA_WMUL;
    cflg.iflgptn = 0;
    g_imp_flg = tk_cre_flg(&cflg);
    g_irq_flg = tk_cre_flg(&cflg);

    /* K9: tk_cre_mbx — очередь сообщений (первое применение mailbox.c) */
    {
        T_CMBX cmbx;
        memset(&cmbx, 0, sizeof(cmbx));
        cmbx.mbxatr = TA_TFIFO | TA_MFIFO;
        ercd = tk_cre_mbx(&cmbx);
        kr_record(9, ercd > 0, 1, (uint32_t)ercd);
        g_imp_mbx = ercd;
    }

    /* imp-сервер (задача-сервис на очереди, как сток) */
    memset(&ctsk, 0, sizeof(ctsk));
    ctsk.tskatr = TA_HLNG | TA_RNG0;
    ctsk.task = (FP)imp_server_task;
    ctsk.itskpri = 12;
    ctsk.stksz = 4096;
    g_imp_srv = tk_cre_tsk(&ctsk);
    tk_sta_tsk(g_imp_srv, 0);

    /* K10: snd_mbx acquire → сервер получил, поставил IMP_BIT_READY */
    {
        static imp_msg_t m;
        UINT ptn = 0;
        m.msgid = IMP_MSG_ACQUIRE;
        ercd = tk_snd_mbx(g_imp_mbx, &m.hdr);
        kr_record(10, ercd == E_OK, 0, (uint32_t)ercd);
        ercd = tk_wai_flg(g_imp_flg, IMP_BIT_READY, TWF_ORW, &ptn, 100);
        kr_record(11, ercd == E_OK && (ptn & IMP_BIT_READY),
                  IMP_BIT_READY, (ercd == E_OK) ? ptn : (uint32_t)ercd);
    }

    /* K12: полный цикл imp_acquire→run→done (start → бит done) */
    {
        static imp_msg_t m;
        UINT ptn = 0;
        m.msgid = IMP_MSG_START;
        ercd = tk_snd_mbx(g_imp_mbx, &m.hdr);
        ercd |= 0; /* snd проверен выше; здесь важен исход цикла */
        ercd = tk_wai_flg(g_imp_flg, IMP_BIT_DONE, TWF_ORW, &ptn, 100);
        kr_record(12, ercd == E_OK && (ptn & IMP_BIT_DONE),
                  IMP_BIT_DONE, (ercd == E_OK) ? ptn : (uint32_t)ercd);
    }

    /* K13: IRQ-круг: def_int(EIT 37) → GICD_SGIR → irq_entry → ISR → флаг */
    {
        T_DINT dint;
        UINT ptn = 0;
        memset(&dint, 0, sizeof(dint));
        dint.intatr = TA_HLNG;
        dint.inthdr = (FP)sdes_ack_isr;
        ercd = tk_def_int(EIT_IRQ_SGI5, &dint);
        if (ercd == E_OK) {
            *(volatile uint32_t *)GICD_SGIR = 0x00010005u; /* SGI5 → CPU0 */
            ercd = tk_wai_flg(g_irq_flg, 2u, TWF_ORW, &ptn, 100);
        }
        kr_record(13, ercd == E_OK && (ptn & 2u),
                  2, (ptn & 2u) ? ptn : (uint32_t)ercd);
    }
}

/* --- main-задача ядра --- */
void kernel_main_task(INT stacd, void *exinf)
{
    (void)stacd; (void)exinf;

    recon_main();          /* 19 прежних контрактов [К] */
    run_kernel_tests();    /* ОС-тесты */
    recon_checkpoint();    /* паркинг (символ верификатора) */
    for (;;) {}            /* задача не должна вернуть управление */
}

/* --- дескриптор initial task для t_kernel_main() --- */
const T_CTSK init_task = {
    .exinf   = 0,
    .tskatr  = TA_HLNG | TA_RNG0,
    .task    = (FP)kernel_main_task,
    .itskpri = 5,
    .stksz   = 16384,
};
