/*
 * Reconstruction project — Nikon Z50 C2.60.
 * kernel/tk_syscalls.c — слой системных вызовов T-Kernel.
 *
 * Честный статус: ЯДРО T-Kernel лежит ВНЕ модуля EG (другой раздел контейнера
 * или SoC). В EG присутствуют только обёртки syscall'ов: код загрузки в r0..r3
 * + svc с кодом услуги. Тела системных вызовов восстановлению из EG не подлежат.
 *
 * Этот файл — читаемая реконструкция обёрток: таблица (адрес обёртки -> svc-код).
 * 2026-11-10: таблица полная, сгенерирована из symbols/tkernel/z50-svc.json
 * (tools/name_tkernel_svcs.py: скан образа + правило −6 — нумерация ядра Z50 =
 * T-Kernel 2.0 минус 6 для fn >= 0x1b), см. docs/TKERNEL-Z50-SVC-MAP-RU.md.
 *
 * Обёртка — ARM: stmdb sp!,{r4}; add r4,sp,#4; stmdb sp!,{lr}; ldr ip,=код;
 * svc #6; ldm; ldm; bx lr (+ слово кода). Расширенные SVC: push {r0-r3};
 * mov r0,sp (пакет аргументов). 0x10035e70 = tk_chg_slt, НЕ tk_sta_tsk (урок S26).
 */
#include "tk/tkernel.h"

/* Сводная таблица syscall-интерфейса (полный список 61 обёртки —
 * symbols/symbols.json, origin="svc-wrapper"). */
typedef struct tk_svc_entry {
    uint32_t svc_code;      /* код услуги T-Kernel */
    uint32_t wrapper_addr;  /* адрес обёртки в EG */
    const char *name;
    const char *note;
} tk_svc_entry_t;

const tk_svc_entry_t tk_svc_table[] = {
    /* --- svc #6: T-Kernel/OS (fn <= 0x0d = офиц., fn >= 0x1b — правило −6) --- */
    { 0x80090200u, 0x10035e48u, "tk_chg_pri", "svc #6 0x80090200 fn 0x09 argc 2: = офиц." },
    { 0x800a0200u, 0x10035e70u, "tk_chg_slt", "svc #6 0x800a0200 fn 0x0a argc 2: = офиц." },
    { 0x802f0200u, 0x10035e98u, "tk_clr_flg", "svc #6 0x802f0200 fn 0x2f argc 2: правило −6 (офиц. 0x80350200)" },
    { 0x80580100u, 0x10035ebcu, "tk_cre_alm", "svc #6 0x80580100 fn 0x58 argc 1: правило −6 (офиц. 0x805e0100)" },
    { 0x80530100u, 0x10035ee0u, "tk_cre_cyc", "svc #6 0x80530100 fn 0x53 argc 1: правило −6 (офиц. 0x80590100)" },
    { 0x802c0100u, 0x10035f04u, "tk_cre_flg", "svc #6 0x802c0100 fn 0x2c argc 1: правило −6 (офиц. 0x80320100)" },
    { 0x80320100u, 0x10035f28u, "tk_cre_mbx", "svc #6 0x80320100 fn 0x32 argc 1: правило −6 (офиц. 0x80380100)" },
    { 0x804a0100u, 0x10035f4cu, "tk_cre_mpf", "svc #6 0x804a0100 fn 0x4a argc 1: правило −6 (офиц. 0x80500100)" },
    { 0x80450100u, 0x10035f70u, "tk_cre_mpl", "svc #6 0x80450100 fn 0x45 argc 1: правило −6 (офиц. 0x804b0100)" },
    { 0x80270100u, 0x10035f94u, "tk_cre_mtx", "svc #6 0x80270100 fn 0x27 argc 1: правило −6 (офиц. 0x802d0100)" },
    { 0x80220100u, 0x10035fb8u, "tk_cre_sem", "svc #6 0x80220100 fn 0x22 argc 1: правило −6 (офиц. 0x80280100)" },
    { 0x80010100u, 0x10035fdcu, "tk_cre_tsk", "svc #6 0x80010100 fn 0x01 argc 1: = офиц." },
    { 0x80430200u, 0x10036000u, "tk_def_int", "svc #6 0x80430200 fn 0x43 argc 2: правило −6 (офиц. 0x80490200)" },
    { 0x80540100u, 0x10036024u, "tk_del_cyc", "svc #6 0x80540100 fn 0x54 argc 1: правило −6 (офиц. 0x805a0100)" },
    { 0x80020100u, 0x10036048u, "tk_del_tsk", "svc #6 0x80020100 fn 0x02 argc 1: = офиц." },
    { 0x80070000u, 0x1003606cu, "tk_dis_dsp", "svc #6 0x80070000 fn 0x07 argc 0: = офиц." },
    { 0x80520100u, 0x10036094u, "tk_dly_tsk", "svc #6 0x80520100 fn 0x52 argc 1: правило −6 (офиц. 0x80580100)" },
    { 0x80080000u, 0x100360bcu, "tk_ena_dsp", "svc #6 0x80080000 fn 0x08 argc 0: = офиц." },
    { 0x80040000u, 0x100360e4u, "tk_ext_tsk", "svc #6 0x80040000 fn 0x04 argc 0: = офиц." },
    { 0x807d0300u, 0x10036108u, "tk_get_cfn", "fn 0x7d: (имя SYSCONF \"TMax*Id\", INT *val, max 3) у всех 10 вызовов" },
    { 0x804c0300u, 0x1003612cu, "tk_get_mpf", "svc #6 0x804c0300 fn 0x4c argc 3: правило −6 (офиц. 0x80520300)" },
    { 0x80470400u, 0x10036150u, "tk_get_mpl", "svc #6 0x80470400 fn 0x47 argc 4: правило −6 (офиц. 0x804d0400)" },
    { 0x80510100u, 0x10036174u, "tk_get_otm", "svc #6 0x80510100 fn 0x51 argc 1: правило −6 (офиц. 0x80570100)" },
    { 0x800d0000u, 0x1003619cu, "tk_get_tid", "svc #6 0x800d0000 fn 0x0d argc 0: = офиц." },
    { 0x80500100u, 0x100361c0u, "tk_get_tim", "svc #6 0x80500100 fn 0x50 argc 1: правило −6 (офиц. 0x80560100)" },
    { 0x80290200u, 0x100361e8u, "tk_loc_mtx", "svc #6 0x80290200 fn 0x29 argc 2: правило −6 (офиц. 0x802f0200)" },
    { 0x80350300u, 0x1003620cu, "tk_rcv_mbx", "svc #6 0x80350300 fn 0x35 argc 3: правило −6 (офиц. 0x803b0300)" },
    { 0x80360200u, 0x10036230u, "tk_ref_mbx", "svc #6 0x80360200 fn 0x36 argc 2: правило −6 (офиц. 0x803c0200)" },
    { 0x804e0200u, 0x10036254u, "tk_ref_mpf", "svc #6 0x804e0200 fn 0x4e argc 2: правило −6 (офиц. 0x80540200)" },
    { 0x80490200u, 0x10036278u, "tk_ref_mpl", "svc #6 0x80490200 fn 0x49 argc 2: правило −6 (офиц. 0x804f0200)" },
    { 0x805e0100u, 0x1003629cu, "tk_ref_sys", "svc #6 0x805e0100 fn 0x5e argc 1: правило −6 (офиц. 0x80640100)" },
    { 0x80170200u, 0x100362c0u, "tk_ref_tsk", "fn 0x17: T_RTSK-буфер 0x30..0x34 у всех 4 вызовов (гипотеза A)" },
    { 0x804d0200u, 0x100362e8u, "tk_rel_mpf", "svc #6 0x804d0200 fn 0x4d argc 2: правило −6 (офиц. 0x80530200)" },
    { 0x80480200u, 0x10036310u, "tk_rel_mpl", "svc #6 0x80480200 fn 0x48 argc 2: правило −6 (офиц. 0x804e0200)" },
    { 0x802e0200u, 0x10036338u, "tk_set_flg", "svc #6 0x802e0200 fn 0x2e argc 2: правило −6 (офиц. 0x80340200)" },
    { 0x804f0100u, 0x1003635cu, "tk_set_tim", "svc #6 0x804f0100 fn 0x4f argc 1: правило −6 (офиц. 0x80550100)" },
    { 0x80240200u, 0x10036384u, "tk_sig_sem", "svc #6 0x80240200 fn 0x24 argc 2: правило −6 (офиц. 0x802a0200)" },
    { 0x801b0100u, 0x100363a8u, "tk_slp_tsk", "svc #6 0x801b0100 fn 0x1b argc 1: правило −6 (офиц. 0x80210100)" },
    { 0x80340200u, 0x100363d0u, "tk_snd_mbx", "svc #6 0x80340200 fn 0x34 argc 2: правило −6 (офиц. 0x803a0200)" },
    { 0x805a0200u, 0x100363f4u, "tk_sta_alm", "svc #6 0x805a0200 fn 0x5a argc 2: правило −6 (офиц. 0x80600200)" },
    { 0x80550100u, 0x1003641cu, "tk_sta_cyc", "svc #6 0x80550100 fn 0x55 argc 1: правило −6 (офиц. 0x805b0100)" },
    { 0x80030200u, 0x10036444u, "tk_sta_tsk", "svc #6 0x80030200 fn 0x03 argc 2: = офиц." },
    { 0x805b0100u, 0x1003646cu, "tk_stp_alm", "svc #6 0x805b0100 fn 0x5b argc 1: правило −6 (офиц. 0x80610100)" },
    { 0x80560100u, 0x10036494u, "tk_stp_cyc", "svc #6 0x80560100 fn 0x56 argc 1: правило −6 (офиц. 0x805c0100)" },
    { 0x80060100u, 0x100364b8u, "tk_ter_tsk", "svc #6 0x80060100 fn 0x06 argc 1: = офиц." },
    { 0x802a0100u, 0x100364e0u, "tk_unl_mtx", "svc #6 0x802a0100 fn 0x2a argc 1: правило −6 (офиц. 0x80300100)" },
    { 0x80300500u, 0x10036504u, "tk_wai_flg", "svc #6 0x80300500 fn 0x30 argc 5: правило −6 (офиц. 0x80360500)" },
    { 0x80250300u, 0x1003652cu, "tk_wai_sem", "svc #6 0x80250300 fn 0x25 argc 3: правило −6 (офиц. 0x802b0300)" },
    { 0x801c0100u, 0x10036550u, "tk_wup_tsk", "svc #6 0x801c0100 fn 0x1c argc 1: правило −6 (офиц. 0x80220100)" },
    { 0x80370100u, 0x100521f4u, "tk_cre_mbf", "svc #6 0x80370100 fn 0x37 argc 1: правило −6 (офиц. 0x803d0100)" },
    { 0x80380100u, 0x10052218u, "tk_del_mbf", "svc #6 0x80380100 fn 0x38 argc 1: правило −6 (офиц. 0x803e0100)" },
    { 0x80050000u, 0x1005223cu, "tk_exd_tsk", "svc #6 0x80050000 fn 0x05 argc 0: = офиц." },
    { 0x803a0300u, 0x10052260u, "tk_rcv_mbf", "svc #6 0x803a0300 fn 0x3a argc 3: правило −6 (офиц. 0x80400300)" },
    { 0x803b0200u, 0x10052284u, "tk_ref_mbf", "svc #6 0x803b0200 fn 0x3b argc 2: правило −6 (офиц. 0x80410200)" },
    { 0x80390400u, 0x100522a8u, "tk_snd_mbf", "svc #6 0x80390400 fn 0x39 argc 4: правило −6 (офиц. 0x803f0400)" },
    { 0x80230100u, 0x10052b68u, "tk_del_sem", "svc #6 0x80230100 fn 0x23 argc 1: правило −6 (офиц. 0x80290100)" },
    { 0x802d0100u, 0x10052f20u, "tk_del_flg", "svc #6 0x802d0100 fn 0x2d argc 1: правило −6 (офиц. 0x80330100)" },
    /* --- svc #6: расширенные SVC подсистем (код >= 0, младший байт = ssid) --- */
    { 0x010a0411u, 0x10035aacu, "seg_svc_010a", "SEG_SVC(17) fn 0x010a argc 4 (офиц. FlushMemCache argc 3) — сигнатура Nikon не установлена" },
    { 0x010b0211u, 0x10035ad4u, "seg_svc_010b", "SEG_SVC(17) fn 0x010b argc 2 (офиц. SetCacheMode argc 3) — сигнатура Nikon не установлена" },
    { 0x00210301u, 0x100521d0u, "console_out", "CONSIO_SVC(1) fn 0x21 argc 3 = офиц. CONSIO_CONSOLE_OUT_FN" },
    { 0x10000109u, 0x10052efcu, "_GetKernelCommonArea", "SYSTEM_SVC(9) fn 0x1000 argc 1 = офиц." },
    /* --- svc #9: T-Kernel/DS (нумерация официальная) --- */
    { 0x80220300u, 0x10035af8u, "td_flg_que", "svc #9 0x80220300 = офиц. TDFN_FLG_QUE" },
    { 0x801f0200u, 0x10035b10u, "td_get_otm", "svc #9 0x801f0200 = офиц. TDFN_GET_OTM" },
    { 0x801b0400u, 0x10035b28u, "td_get_reg", "svc #9 0x801b0400 = офиц. TDFN_GET_REG" },
    { 0x802c0100u, 0x10035b40u, "td_hok_dsp", "svc #9 0x802c0100 = офиц. TDFN_HOK_DSP" },
    { 0x802d0100u, 0x10035b5cu, "td_hok_int", "svc #9 0x802d0100 = офиц. TDFN_HOK_INT" },
    { 0x802b0100u, 0x10035b74u, "td_hok_svc", "svc #9 0x802b0100 = офиц. TDFN_HOK_SVC" },
    { 0x801a0300u, 0x10035b8cu, "td_inf_tsk", "svc #9 0x801a0300 = офиц. TDFN_INF_TSK" },
    { 0x800b0200u, 0x10035ba4u, "td_lst_alm", "svc #9 0x800b0200 = офиц. TDFN_LST_ALM" },
    { 0x800a0200u, 0x10035bbcu, "td_lst_cyc", "svc #9 0x800a0200 = офиц. TDFN_LST_CYC" },
    { 0x80030200u, 0x10035bd4u, "td_lst_flg", "svc #9 0x80030200 = офиц. TDFN_LST_FLG" },
    { 0x80060200u, 0x10035becu, "td_lst_mbf", "svc #9 0x80060200 = офиц. TDFN_LST_MBF" },
    { 0x80040200u, 0x10035c04u, "td_lst_mbx", "svc #9 0x80040200 = офиц. TDFN_LST_MBX" },
    { 0x80080200u, 0x10035c1cu, "td_lst_mpf", "svc #9 0x80080200 = офиц. TDFN_LST_MPF" },
    { 0x80090200u, 0x10035c34u, "td_lst_mpl", "svc #9 0x80090200 = офиц. TDFN_LST_MPL" },
    { 0x80050200u, 0x10035c4cu, "td_lst_mtx", "svc #9 0x80050200 = офиц. TDFN_LST_MTX" },
    { 0x80070200u, 0x10035c64u, "td_lst_por", "svc #9 0x80070200 = офиц. TDFN_LST_POR" },
    { 0x80020200u, 0x10035c7cu, "td_lst_sem", "svc #9 0x80020200 = офиц. TDFN_LST_SEM" },
    { 0x80010200u, 0x10035c94u, "td_lst_tsk", "svc #9 0x80010200 = офиц. TDFN_LST_TSK" },
    { 0x80230300u, 0x10035cacu, "td_mbx_que", "svc #9 0x80230300 = офиц. TDFN_MBX_QUE" },
    { 0x80290300u, 0x10035cc4u, "td_mpf_que", "svc #9 0x80290300 = офиц. TDFN_MPF_QUE" },
    { 0x802a0300u, 0x10035cdcu, "td_mpl_que", "svc #9 0x802a0300 = офиц. TDFN_MPL_QUE" },
    { 0x80240300u, 0x10035cf4u, "td_mtx_que", "svc #9 0x80240300 = офиц. TDFN_MTX_QUE" },
    { 0x80160200u, 0x10035d0cu, "td_ref_alm", "svc #9 0x80160200 = офиц. TDFN_REF_ALM" },
    { 0x80150200u, 0x10035d24u, "td_ref_cyc", "svc #9 0x80150200 = офиц. TDFN_REF_CYC" },
    { 0x802e0300u, 0x10035d40u, "td_ref_dsname", "svc #9 0x802e0300 = офиц. TDFN_REF_DSNAME" },
    { 0x800e0200u, 0x10035d58u, "td_ref_flg", "svc #9 0x800e0200 = офиц. TDFN_REF_FLG" },
    { 0x80110200u, 0x10035d70u, "td_ref_mbf", "svc #9 0x80110200 = офиц. TDFN_REF_MBF" },
    { 0x800f0200u, 0x10035d88u, "td_ref_mbx", "svc #9 0x800f0200 = офиц. TDFN_REF_MBX" },
    { 0x80130200u, 0x10035da0u, "td_ref_mpf", "svc #9 0x80130200 = офиц. TDFN_REF_MPF" },
    { 0x80140200u, 0x10035db8u, "td_ref_mpl", "svc #9 0x80140200 = офиц. TDFN_REF_MPL" },
    { 0x80100200u, 0x10035dd0u, "td_ref_mtx", "svc #9 0x80100200 = офиц. TDFN_REF_MTX" },
    { 0x800d0200u, 0x10035de8u, "td_ref_sem", "svc #9 0x800d0200 = офиц. TDFN_REF_SEM" },
    { 0x801d0100u, 0x10035e00u, "td_ref_sys", "svc #9 0x801d0100 = офиц. TDFN_REF_SYS" },
    { 0x80180200u, 0x10035e18u, "td_ref_tsk", "svc #9 0x80180200 = офиц. TDFN_REF_TSK" },
    { 0x80210300u, 0x10035e30u, "td_sem_que", "svc #9 0x80210300 = офиц. TDFN_SEM_QUE" },
    /* --- svc #4: T-Monitor (номер функции в ip) --- */
    { 0x00000000u, 0x10052180u, "tm_monitor", "svc #4 ip=0" },
    { 0x00000002u, 0x10052194u, "tm_putchar", "svc #4 ip=2" },
    { 0x00000004u, 0x100521a8u, "tm_putstring", "svc #4 ip=4" },
    { 0x00000009u, 0x100521bcu, "tm_exit", "svc #4 ip=9" },
    /* --- клей Nikon над флагами событий (Thumb, кода svc нет) --- */
    { 0x00000000u, 0x10173136u, "nk_evf_create", "клей Nikon (obj, iflgptn, fifo, name): T_CFLG{0, TA_WMUL|(fifo==1?TFIFO:TPRI)|TA_ONAME?, iflgptn, -, name@+0x10} -> tk_cre_flg, obj->id" },
    { 0x00000000u, 0x10173180u, "nk_evf_set", "клей Nikon (obj, ptn) -> tk_set_flg(obj->id, ptn); камерный хук S27 [U]" },
    { 0x00000000u, 0x10173186u, "nk_evf_clr", "клей Nikon (obj, ptn) -> tk_clr_flg(obj->id, ~ptn): сбросить биты ptn" },
    { 0x00000000u, 0x1017318eu, "nk_evf_wait_or", "клей Nikon (obj, ptn, p_flgptn) TWF_ORW, TMO_FEVR; return 1" },
    { 0x00000000u, 0x101731acu, "nk_evf_wait_or_clr", "клей Nikon (obj, ptn, p_flgptn) TWF_ORW|TWF_BITCLR, TMO_FEVR; return 1" },
    { 0x00000000u, 0x101731cau, "nk_evf_twait_or", "клей Nikon (obj, ptn, p_flgptn, tmout) TWF_ORW; return ercd==E_OK" },
    { 0x00000000u, 0x101731eau, "nk_evf_twait_or_clr", "клей Nikon (obj, ptn, p_flgptn, tmout) TWF_ORW|TWF_BITCLR; return ercd==E_OK" },
    { 0x00000000u, 0x1017320au, "nk_evf_wait_and", "клей Nikon (obj, ptn, p_flgptn) TWF_ANDW, TMO_FEVR; return 1" },
    { 0x00000000u, 0x10173228u, "nk_evf_wait_and_clr", "клей Nikon (obj, ptn, p_flgptn) TWF_ANDW|TWF_BITCLR, TMO_FEVR; return 1" },
    { 0x00000000u, 0x10173246u, "nk_evf_twait_and", "клей Nikon (obj, ptn, p_flgptn, tmout) TWF_ANDW; return ercd==E_OK" },
    { 0x00000000u, 0x10173266u, "nk_evf_twait_and_clr", "клей Nikon (obj, ptn, p_flgptn, tmout) TWF_ANDW|TWF_BITCLR; return ercd==E_OK" },
    /* --- Thumb-переходники `bx pc; nop` -> ARM-обёртка (+4) --- */
    { 0x00000000u, 0x10035ad0u, "thunk_10035ad0_seg_svc_010b", "Thumb `bx pc; nop` -> ARM 0x10035ad4 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10035b58u, "thunk_10035b58_td_hok_int", "Thumb `bx pc; nop` -> ARM 0x10035b5c (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10035d3cu, "thunk_10035d3c_td_ref_dsname", "Thumb `bx pc; nop` -> ARM 0x10035d40 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10035e6cu, "thunk_10035e6c_tk_chg_slt", "Thumb `bx pc; nop` -> ARM 0x10035e70 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10035e94u, "thunk_10035e94_tk_clr_flg", "Thumb `bx pc; nop` -> ARM 0x10035e98 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036090u, "thunk_10036090_tk_dly_tsk", "Thumb `bx pc; nop` -> ARM 0x10036094 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x100360b8u, "thunk_100360b8_tk_ena_dsp", "Thumb `bx pc; nop` -> ARM 0x100360bc (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x100360e0u, "thunk_100360e0_tk_ext_tsk", "Thumb `bx pc; nop` -> ARM 0x100360e4 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036198u, "thunk_10036198_tk_get_tid", "Thumb `bx pc; nop` -> ARM 0x1003619c (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x100361e4u, "thunk_100361e4_tk_loc_mtx", "Thumb `bx pc; nop` -> ARM 0x100361e8 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x100362e4u, "thunk_100362e4_tk_rel_mpf", "Thumb `bx pc; nop` -> ARM 0x100362e8 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x1003630cu, "thunk_1003630c_tk_rel_mpl", "Thumb `bx pc; nop` -> ARM 0x10036310 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036334u, "thunk_10036334_tk_set_flg", "Thumb `bx pc; nop` -> ARM 0x10036338 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036380u, "thunk_10036380_tk_sig_sem", "Thumb `bx pc; nop` -> ARM 0x10036384 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x100363ccu, "thunk_100363cc_tk_snd_mbx", "Thumb `bx pc; nop` -> ARM 0x100363d0 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036418u, "thunk_10036418_tk_sta_cyc", "Thumb `bx pc; nop` -> ARM 0x1003641c (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036440u, "thunk_10036440_tk_sta_tsk", "Thumb `bx pc; nop` -> ARM 0x10036444 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036468u, "thunk_10036468_tk_stp_alm", "Thumb `bx pc; nop` -> ARM 0x1003646c (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036490u, "thunk_10036490_tk_stp_cyc", "Thumb `bx pc; nop` -> ARM 0x10036494 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x100364dcu, "thunk_100364dc_tk_unl_mtx", "Thumb `bx pc; nop` -> ARM 0x100364e0 (вызов из Thumb через b.w)" },
    { 0x00000000u, 0x10036528u, "thunk_10036528_tk_wai_sem", "Thumb `bx pc; nop` -> ARM 0x1003652c (вызов из Thumb через b.w)" },
};

const unsigned tk_svc_table_count = sizeof(tk_svc_table) / sizeof(tk_svc_table[0]);

/* Прерывания: модульный init регистрирует диспетчер через tk_def_int(INTID, d).
 * Верифицированный пример (блок 0x2016), mod_init_def_int_0x2016 @0x102690b8:
 *   INTID 132 (0x84) -> int132_dispatcher_0x2016 @0x10268fd2
 *       читает WORD DISP_MASTER_CAUSE (0x201605c0); bit2 -> ISR 0x10268efc:
 *           читает BYTE DISP_SUB_STATUS (0x20160414)
 *           -> tk_set_flg(EVFLAG_0x2016, ...)
 *   INTID 133 (0x85) -> 0x10268e78.
 * Модель доставки подтверждена 152/152 в QEMU [Q S111]. */
