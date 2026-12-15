/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/tk_wrappers.S — ОБЁРТКИ СИСТЕМНЫХ ВЫЗОВОВ.
 *
 * [S] Каркас обёртки EG-стока (проверено по байтам, напр. tk_get_tid
 *     0x1003619c): push {r4}; add r4, sp, #4; push {r4}; ldr ip; svc 6;
 *     pop {r4}; pop {r4}; bx lr — с сохранением lr СИЛАМИ ЯДРА стока
 *     (задачи стока живут в другом режиме банка).
 *
 * [Q 2026-11-08] В нашей сборке (задачи в SVC) трасса QEMU доказала:
 *     svc затирает lr (машинно), а call_entry на возврате ставит lr =
 *     адрес l_retsvc (mov lr, pc) — bx lr обёртки прыгал ОБРАТНО в ядро.
 *     Фикс: lr сохраняем/восстанавливаем сами, возврат через pop {pc}.
 *     r4-контракт тот же: r4 = база стековых аргументов вызывающего
 *     (5-й+ аргумент — call_entry: l_param_copy из [r4]).
 */
#include <machine.h>
#include <tk/sysdef.h>

	.text
	.balign	4

.macro TKWRAP name, code
	.globl	Csym(\name)
	.type	Csym(\name), %function
Csym(\name):
	push	{r4, lr}
	add	r4, sp, #8
	ldr	ip, =\code
	svc	6
	pop	{r4, pc}
	.pool
.endm

	TKWRAP tk_get_tid,  0x800d0000	/* ER tk_get_tid(void) */
	TKWRAP tk_cre_tsk,  0x80010100	/* ER tk_cre_tsk(CONST T_CTSK*) */
	TKWRAP tk_sta_tsk,  0x80030200	/* ER tk_sta_tsk(ID, INT) */
	TKWRAP tk_ext_tsk,  0x80040000	/* ER tk_ext_tsk(void) */
	TKWRAP tk_dly_tsk,  0x80580100	/* ER tk_dly_tsk(RELTIM) */
	TKWRAP tk_set_flg,  0x80340200	/* ER tk_set_flg(ID, UINT) */
	TKWRAP tk_get_tim,  0x80560100	/* ER tk_get_tim(SYSTIM*) */
	TKWRAP tk_ref_tsk,  0x80170200	/* ER tk_ref_tsk(ID, T_RTSK*) */
	TKWRAP tk_cre_flg,  0x80320100	/* ER tk_cre_flg(CONST T_CFLG*) */
	TKWRAP tk_wup_tsk,  0x80220100	/* ER tk_wup_tsk(ID) */
	TKWRAP tk_slp_tsk,  0x80210100	/* ER tk_slp_tsk(TMO) */
	TKWRAP tk_cre_mbx,  0x80380100	/* ID tk_cre_mbx(CONST T_CMBX*) [K9] */
	TKWRAP tk_snd_mbx,  0x803a0200	/* ER tk_snd_mbx(ID, T_MSG*) [K10] */
	TKWRAP tk_rcv_mbx,  0x803b0300	/* ER tk_rcv_mbx(ID, T_MSG**, TMO) */
	TKWRAP tk_def_int,  0x80490200	/* ER tk_def_int(UINT, CONST T_DINT*) [K13] */

/* 5 аргументов — тот же каркас (5-й на стеке, r4 = caller sp) */
	.globl	Csym(tk_wai_flg)
	.type	Csym(tk_wai_flg), %function
Csym(tk_wai_flg):
	push	{r4, lr}
	add	r4, sp, #8
	ldr	ip, =0x80360500
	svc	6
	pop	{r4, pc}
	.pool
