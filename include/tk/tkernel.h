/*
 * Reconstruction project — Nikon Z50 C2.60.
 * tk/tkernel.h — слой T-Kernel (TRON): обёртки системных вызовов EG и структуры.
 *
 * Идентификация ядра: строка "SMP T-Kernel Version 1.00.01" @0x10052F49 [Б];
 * структуры и коды ошибок — по спеке SMP T-Kernel TEF021-S002 [Spec].
 *
 * ВАЖНО: НОМЕРА svc-кодов в Z50 сдвинуты относительно T-Kernel 2.0 (правило -6,
 * 46 из 62 обёрток имели чужие имена) — таблица: docs/TKERNEL-Z50-SVC-MAP-RU.md,
 * генератор tools/tk_svc_map.py. Справочник API: docs/TKERNEL2-MANUAL-RU.md.
 */
#ifndef RECON_TKERNEL_H
#define RECON_TKERNEL_H

#include <stdint.h>

typedef int32_t  ER;        /* код ошибки T-Kernel */
typedef uint32_t ATR;       /* атрибуты объекта */
typedef uint32_t PRI;       /* приоритет */
typedef uint32_t SIZE;
typedef void    *VP;        /* generic pointer */
typedef int32_t  TMO;       /* таймаут, мс; TMO_POL=0, TMO_FEVR=-1 */
typedef void   (*FP)(int32_t, void *);  /* точка входа задачи */

#define TMO_POL  0
#define TMO_FEVR (-1)

/* Атрибуты (наблюдённые) */
#define TA_ONAME   0x00000040u  /* уникальное имя объекта [S] */
#define TA_ACT     0x00000001u

/* Коды ошибок: ERCD(mer,0) = mer<<16. Полный список — docs/TKERNEL2-MANUAL-RU.md §3.2 */
#define E_OK       ((ER)0)
#define E_NOSPT    ((ER)0xfff70000)     /* -9  */
#define E_RSFN     ((ER)0xfff60000)     /* -10 неизвестный код функции */
#define E_PAR      ((ER)0xffef0000)     /* -17 */
#define E_ID       ((ER)0xffee0000)     /* -18 */
#define E_CTX      ((ER)0xffe70000)     /* -25 */
#define E_NOMEM    ((ER)0xffdf0000)     /* -33 */
#define E_LIMIT    ((ER)0xffde0000)     /* -34 */
#define E_OBJ      ((ER)0xffd70000)     /* -41 */
#define E_NOEXS    ((ER)0xffd60000)     /* -42 */
#define E_TMOUT    ((ER)0xffce0000)     /* -50 */
#define E_ONAME    ((ER)0xffbb0000)     /* -69 SMP: имя объекта занято [К S26 + Spec TEF021-S002] */
#define ER_NAME_ALREADY_USED  E_ONAME   /* старое имя */

/* Ядро Z50 = SMP T-Kernel 1.00.01 (строка @0x10052f49) — структуры по спеке
 * TEF021-S002 (поля domid/assprc/oname вместо dsname T-Kernel 2.0).
 * Подробно: docs/TKERNEL2-MANUAL-RU.md §3.3, docs/TKERNEL-Z50-SVC-MAP-RU.md. */
#define TA_HLNG    0x00000001u  /* обработчик/задача на C */
#define TA_ASSPRC  0x00020000u  /* SMP: задать assprc (маска ядер) [Spec+S хелпер 0x10172c6a] */
#define TP_PRC1    0x00000001u  /* assprc: CPU0 */
#define TP_PRC2    0x00000002u  /* assprc: CPU1 */

/* --- T_CTSK (SMP T-Kernel), как её строит stock-хелпер 0x10172c6a [S+Spec] ---
 * хелпер: exinf, tskatr = 0x01|0x40 (+0x20000 при выборе ядра), task = трамплин
 * 0x10172c60, pri, stksz (часто 0x2000), остальное 0, assprc = 1|2, имя на +0x30. */
typedef struct t_ctsk {
    void   *exinf;      /* +0x00 расширенная информация (-> r1 задачи) */
    ATR    tskatr;      /* +0x04 атрибуты: TA_HLNG|TA_ONAME[|TA_ASSPRC] */
    FP     task;        /* +0x08 точка входа: void task(INT stacd, void *exinf) */
    PRI    itskpri;     /* +0x0c начальный приоритет */
    int32_t stksz;      /* +0x10 размер стека задачи */
    int32_t sstksz;     /* +0x14 системный стек (0 -> TSysStkSz=2048) */
    void   *stkptr;     /* +0x18 свой стек (TA_USERSTACK) */
    void   *uatb;       /* +0x1c пространство задачи (не исп.) */
    int32_t lsid;       /* +0x20 */
    int32_t resid;      /* +0x24 группа ресурсов */
    int32_t domid;      /* +0x28 домен (только с TA_DOMID) */
    uint32_t assprc;    /* +0x2c маска ядер: TP_PRC1/TP_PRC2 (с TA_ASSPRC) */
    char   oname[8];    /* +0x30 имя объекта (TA_ONAME), уникальное -> иначе E_ONAME */
} T_CTSK;               /* 0x38 */
typedef char _chk_T_CTSK[(sizeof(void *) != 4 || sizeof(T_CTSK) == 0x38) ? 1 : -1];  /* ARM32 */

/* Пакеты создания объектов — SMP T-Kernel (TEF021-S002 l.4786-7983): в конце
 * domid + oname[8] (в T-Kernel 2.0 на этом месте dsname[8] без domid).
 * Сверено по месту создания в Z50 (G4 закрыт 2026-11-10) [Spec+S]:
 *   T_CFLG — nk_evf_create 0x10173136 (oname +0x10);
 *   T_CSEM — хелпер 0x10172d60 (sematr 0x81/0xc1, maxsem 1, oname +0x14);
 *   T_CMTX — хелперы 0x10172e9c/0x10172ede (mtxatr 2|0x40, oname +0x10).
 * T_CMBX/T_CMBF/T_CMPF/T_CMPL — по спеке, в EG не сверены [Spec]. */
typedef struct t_cflg {
    void   *exinf;      /* +0x00 */
    ATR    flgatr;      /* +0x04 TA_TFIFO/TPRI | TA_WSGL/WMUL | TA_ONAME */
    uint32_t iflgptn;   /* +0x08 начальный шаблон */
    int32_t domid;      /* +0x0c */
    char   oname[8];    /* +0x10 */
} T_CFLG;

typedef struct t_csem {
    void   *exinf;      /* +0x00 */
    ATR    sematr;      /* +0x04 */
    int32_t isemcnt;    /* +0x08 */
    int32_t maxsem;     /* +0x0c */
    int32_t domid;      /* +0x10 */
    char   oname[8];    /* +0x14 */
} T_CSEM;

typedef struct t_cmtx {
    void   *exinf;      /* +0x00 */
    ATR    mtxatr;      /* +0x04 TA_INHERIT=2 / TA_CEILING=3 | TA_ONAME */
    PRI    ceilpri;     /* +0x08 */
    int32_t domid;      /* +0x0c */
    char   oname[8];    /* +0x10 */
} T_CMTX;

typedef struct t_cmbx {
    void   *exinf;      /* +0x00 */
    ATR    mbxatr;      /* +0x04 */
    int32_t domid;      /* +0x08 */
    char   oname[8];    /* +0x0c */
} T_CMBX;

typedef struct t_cmbf {
    void   *exinf;      /* +0x00 */
    ATR    mbfatr;      /* +0x04 */
    int32_t bufsz;      /* +0x08 */
    int32_t maxmsz;     /* +0x0c */
    int32_t domid;      /* +0x10 */
    char   oname[8];    /* +0x14 */
} T_CMBF;

typedef struct t_cmpf {
    void   *exinf;      /* +0x00 */
    ATR    mpfatr;      /* +0x04 */
    int32_t mpfcnt;     /* +0x08 */
    int32_t blfsz;      /* +0x0c */
    int32_t domid;      /* +0x10 */
    char   oname[8];    /* +0x14 */
} T_CMPF;

typedef struct t_cmpl {
    void   *exinf;      /* +0x00 */
    ATR    mplatr;      /* +0x04 */
    int32_t mplsz;      /* +0x08 */
    int32_t domid;      /* +0x0c */
    char   oname[8];    /* +0x10 */
} T_CMPL;

/* td_ref_tsk (SMP, TEF021-S002 l.13458): поля T_RTSK + стек; без domid/oname.
 * По спеке 0x44 байта; в Z50 сверить по td_ref_tsk / FUN_101ab474 (G5) [Spec]. */
typedef struct td_rtsk {
    void   *exinf;      /* +0x00 */
    PRI    tskpri;      /* +0x04 */
    PRI    tskbpri;     /* +0x08 */
    uint32_t tskstat;   /* +0x0c */
    uint32_t tskwait;   /* +0x10 */
    int32_t wid;        /* +0x14 */
    int32_t wupcnt;     /* +0x18 */
    int32_t suscnt;     /* +0x1c */
    int32_t slicetime;  /* +0x20 RELTIM, мс */
    uint32_t waitmask;  /* +0x24 */
    uint32_t texmask;   /* +0x28 */
    uint32_t tskevent;  /* +0x2c */
    FP     task;        /* +0x30 */
    int32_t stksz;      /* +0x34 */
    int32_t sstksz;     /* +0x38 */
    void   *istack;     /* +0x3c */
    void   *isstack;    /* +0x40 */
} TD_RTSK;              /* 0x44 */
typedef char _chk_T_CSEM[(sizeof(void *) != 4 || sizeof(T_CSEM) == 0x1c) ? 1 : -1];
typedef char _chk_TD_RTSK[(sizeof(void *) != 4 || sizeof(TD_RTSK) == 0x44) ? 1 : -1];

/* --- Верифицированные обёртки syscall'ов (адрес = функция в EG) --- */
/* Таблица полная (57 tk_* + 35 td_* + 4 tm_* + 4 расш. SVC + клей + переходники):
 * symbols/tkernel/z50-svc.json, генератор tools/name_tkernel_svcs.py (правило −6).
 * Обёртки — ARM-код; из Thumb их зовут blx либо b.w на переходник `bx pc; nop`
 * за 4 байта до обёртки (0x10036334 -> tk_set_flg 0x10036338 и т.п.). */

extern ER tk_cre_tsk(const T_CTSK *pk_ctsk);            /* 0x10035fdc [U] svc 0x80010100 */
extern ER tk_sta_tsk(uint32_t tskid, int32_t stacd);    /* 0x10036444 [U] svc 0x80030200
                                                         * ВНИМАНИЕ: 0x10035e70 — tk_chg_slt, НЕ sta */
extern void tk_ext_tsk(void);                           /* 0x100360e4 svc 0x80040000 */
extern void tk_exd_tsk(void);                           /* 0x1005223c svc 0x80050000 */
extern ER tk_dly_tsk(int32_t dlytim);                   /* 0x10036094 [К S27] svc 0x80520100 */
extern ER tk_chg_slt(int32_t tskid, int32_t slicetime); /* 0x10035e70 svc 0x800a0200 */
extern ER tk_set_flg(uint32_t flgid, uint32_t setptn);  /* 0x10036338 svc 0x802e0200 */
extern ER tk_clr_flg(uint32_t flgid, uint32_t clrptn);  /* 0x10035e98 svc 0x802f0200 (оставить биты clrptn) */
extern ER tk_wai_flg(uint32_t flgid, uint32_t waiptn, uint32_t wfmode, uint32_t *p_flgptn, TMO tmout);
                                                        /* 0x10036504 svc 0x80300500 */
extern int32_t tk_get_cfn(const char *name, int32_t *val, int32_t max);
                                                        /* 0x10036108 svc 0x807d0300: SYSCONF ("TMaxTskId"…) [S] */

/* Режим ожидания флага (wfmode) */
#define TWF_ANDW   0x00u
#define TWF_ORW    0x01u
#define TWF_CLR    0x10u
#define TWF_BITCLR 0x20u

/* --- Клей Nikon над флагами событий (Thumb, 0x10173136..0x10173284) [S, дизасм] ---
 * Объект флага Nikon: { ID id; char name[8]; }; функции берут УКАЗАТЕЛЬ на него.
 * До 2026-11-10 в дереве назывались tk_set_flg/tk_set_evt/tk_wai_flg (имена
 * системных вызовов на чужих адресах; у «tk_wai_flg» было 5 аргументов вместо 4). */
typedef struct nk_evf {
    int32_t id;          /* +0x00 ID флага (tk_cre_flg) */
    char    name[8];     /* +0x04 копия oname */
} NK_EVF;
extern ER nk_evf_create(NK_EVF *evf, uint32_t iflgptn, int32_t fifo, const char *name);
                         /* 0x10173136: T_CFLG{0, TA_WMUL|(fifo==1 ? TA_TFIFO : TA_TPRI)|(name ? TA_ONAME : 0),
                          * iflgptn, -, oname} -> tk_cre_flg; evf->id = результат */
extern ER nk_evf_set(NK_EVF *evf, uint32_t ptn);        /* 0x10173180 -> tk_set_flg(evf->id, ptn) [U S27] */
extern ER nk_evf_clr(NK_EVF *evf, uint32_t ptn);        /* 0x10173186 -> tk_clr_flg(evf->id, ~ptn): СБРОСИТЬ биты ptn */
/* ожидание: p_flgptn может быть NULL; без таймаута — TMO_FEVR, всегда 1;
 * с таймаутом — 1 при E_OK, иначе 0 (типичный таймаут 0xbb8) */
extern int nk_evf_wait_or(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn);              /* 0x1017318e TWF_ORW */
extern int nk_evf_wait_or_clr(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn);          /* 0x101731ac TWF_ORW|TWF_BITCLR */
extern int nk_evf_twait_or(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn, TMO tmout);  /* 0x101731ca TWF_ORW */
extern int nk_evf_twait_or_clr(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn, TMO tmout); /* 0x101731ea */
extern int nk_evf_wait_and(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn);             /* 0x1017320a TWF_ANDW */
extern int nk_evf_wait_and_clr(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn);         /* 0x10173228 TWF_ANDW|TWF_BITCLR */
extern int nk_evf_twait_and(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn, TMO tmout); /* 0x10173246 */
extern int nk_evf_twait_and_clr(NK_EVF *evf, uint32_t ptn, uint32_t *p_flgptn, TMO tmout); /* 0x10173266 */

/* Регистрация прерываний: модульный init -> tk_def_int(INTID, dispatcher);
 * dispatcher читает cause-регистр блока, вызывает ISR; ISR делает tk_set_flg [S/Q].
 * Пример (блок 0x2016): mod_init_def_int_0x2016 0x102690b8:
 *   0x84(132) -> dispatcher 0x10268fd2; 0x85(133) -> 0x10268e78.
 * enable ставит ядро (ISER; пример ISER4=0x7fffc03e, биты 132/133 [Q шаг-40]). */
typedef void (*INT_DISPATCHER)(uint32_t intno);

/* Прерывания GIC: см. hw/hw_map.h (IRQ_SDES_*, IRQ_DISP_*). */

/* SMP-правила (2 ядра Cortex-A, общие объекты):
 *  - хук не должен писать разделяемое состояние из случайного контекста (урок S19);
 *  - после заблокированного хендлера PTP настройки-сервис проигрывает гонку всегда —
 *    рассчитывать на ОДИН надёжный 94FD-хендлер на бут [Q S110/S111]. */

/* Настройки/состояние: accessor по id [S].
 * 0x158e = movie-гейт (PTP D1A6); 0x2100 — не верифицирован (S69). */
extern uint32_t settings_get_u32(uint32_t id);          /* 0x10172412 */

#endif /* RECON_TKERNEL_H */
