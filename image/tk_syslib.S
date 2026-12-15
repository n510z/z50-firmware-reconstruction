/*
 * Reconstruction project — Nikon Z50 C2.60.
 * image/tk_syslib.S — syslib для порта z50a15 (disint/enaint).
 * Производный от lib/libtk/src/sysdepend/tef_em1d/disint.S (T-License 2.0),
 * ARM32-родной — без изменений логики.
 */
#include <machine.h>
#include <tk/sysdef.h>

	.text
	.balign	4
	.globl	Csym(disint)
	.type	Csym(disint), %function
Csym(disint):
	mrs	r0, cpsr
	orr	ip, r0, #PSR_DI
	msr	cpsr_xc, ip
	bx	lr

	.text
	.balign	4
	.globl	Csym(enaint)
	.type	Csym(enaint), %function
Csym(enaint):
	and	r3, r0, #PSR_DI
	mrs	r0, cpsr
	bic	r2, r0, #PSR_DI
	orr	r2, r2, r3
	msr	cpsr_xc, r2
	bx	lr
