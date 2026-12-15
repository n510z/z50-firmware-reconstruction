# TKERNEL-Z50-SVC-MAP — the true system-call map of the Z50 kernel (C2.60)

[Русская версия](tkernel-z50-svc-map.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\TKERNEL-Z50-SVC-MAP-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL-Z50-SVC-MAP-RU.md), 2026-11-10.


Date: 2026-11-10. Source: a direct scan of the stock image
`emulator/firmware/extracted/z50-eg-stock.bin` (all ARM `svc #N` instructions, the opcode
taken from the `ldr ip,[pc,#..]` literal) + the official headers `third_party/tkernel_2/include`.
Table generator: `tools/tk_svc_map.py` (re-runnable, changes nothing in the tree).

Evidence classes: **[STATIC]** image bytes · **[CAM]** verified on the camera ·
**[STATIC]** decompiled-code statics · **[HYP]** hypothesis.

---

## 1. Main conclusion: the Z50 kernel numbering ≠ the T-Kernel 2.0 numbering

Before this document, the `svc #6` wrappers in the tree were named by the rule
"`fn` from the code = the number from `tkfncd.h`". This is true only for `fn ≤ 0x0d`.
For everything else the **minus-6 rule** holds:

```
fn(Z50) = fn(T-Kernel 2.0) − 6      for fn(Z50) ≥ 0x1b
fn(Z50) = fn(T-Kernel 2.0)          for fn(Z50) ≤ 0x0d
```

That is, in the Nikon kernel table six system calls between the numbers 0x0e and 0x1a are
**cut out**, and everything above has shifted down by six positions. Of the 62 `svc #6`
wrappers in the tree, **46 bear someone else's name** (marked ✏ in Table 1).

### Four independent proofs

1. **argc [STATIC].** The `argc` byte in the opcode (`0x80NNAA00`) matches, for 50 out of 50
   "shifted" wrappers, the official argument count of the `fn+6` function, and for 20 of them
   it **does not match** the `fn` function (example: `0x80300500` — five arguments; in the
   official table fn 0x30 = `tk_unl_mtx` with one, while fn 0x36 = `tk_wai_flg` with five).
2. **Link order [STATIC].** The wrappers lie in the image in alphabetical order of their
   true names (that is how `libsvc` places them): `chg_pri, chg_slt, clr_flg, cre_alm,
   cre_cyc, cre_flg, cre_mbx, cre_mpf, cre_mpl, cre_mtx, cre_sem, cre_tsk, def_int,
   del_cyc, del_tsk, dis_dsp, dly_tsk, ena_dsp, ext_tsk, …, unl_mtx, wai_flg,
   wai_sem, wup_tsk`. With the old names the order falls apart; with the minus-6 rule it is
   perfect in all three groups (0x10035e48…, 0x100521f4…, and td_* — see Table 2).
3. **Glue functions [STATIC].** `0x10173180` (the `nk_evf_set` glue) calls `0x10036338`
   (`0x802e0200` → set_flg by the minus-6 rule); `0x101731ca` (the `nk_evf_twait_or` glue)
   passes five arguments to `0x10036504` (`0x80300500` → wai_flg); `0x10173186` calls
   `0x10035e98` with an **inverted** mask `~ptn` — this is the signature of
   `tk_clr_flg(flgid, clrptn)` (`0x802f0200` → clr_flg).
4. **Camera [CAM].** Session S27: the task delay works via `0x10036094`
   (opcode `0x80520100`). By the official table 0x52 = `tk_get_mpf` (3 arguments),
   by the minus-6 rule = 0x58 `tk_dly_tsk` (1 argument) — which is exactly what was observed.
   This also explains the "hot" `0x10036000` (`0x80430200`, 40 761 calls per boot from
   `int_register_helper`): it is **`tk_def_int`**, not `tk_del_por`.

### Which six calls are cut out [HYP]

In the 0x0e–0x1a zone the image contains only one wrapper: `0x100362c0`, opcode
`0x80170200` (2 arguments); alphabetically it stands between `ref_sys` and `rel_mpf`.

- **Hypothesis A (preferred):** the task exception block is cut out — six consecutive
  calls 0x18–0x1d (`tk_def_tex, tk_ena_tex, tk_dis_tex,
  tk_ras_tex, tk_end_tex, tk_ref_tex`). Then `0x100362c0` = **`tk_ref_tsk`**
  (the name in the tree is correct). Indirect evidence for A: the image contains no
  `svc #10` at all (`SWI_RETTEX`, return from a task exception handler), although
  `svc #4/6/7/9` exist.
- **Hypothesis B:** `tk_get_tsp/set_tsp/get_rid/set_rid/get_cpr/set_cpr` are cut out
  (there are no MMU task spaces and no coprocessor registers). Then `0x100362c0` =
  `tk_ref_tex`.

**Decided 2026-11-10 in favor of A [STATIC, disassembly]:** at all four call sites of
`0x100362c0` the buffer is sized for `T_RTSK`, not for `T_RTEX` (8 bytes). `0x101b9032/42/74` pass
a `sub sp,#0x34` frame stack; `0x101d967a` passes `0xc1d44890`, and immediately after it
`td_ref_dsname(…, 0, 0xc1d44890+0x30)` places the task name **beyond** the 0x30-byte
record (`T_RTSK` of T-Kernel 2.0 = 12 words = 0x30). Hence `0x100362c0` =
**`tk_ref_tsk`**, and the task exception block `0x18–0x1d` is what was cut out (the image
also has no `svc #10` RETTEX).

### Origin of the kernel — SMP T-Kernel [SPEC]

Cross-check against the official specification **SMP T-Kernel 1.00.01** (TEF021-S002, kept at
`third_party/tron_forum/pdf/up_2015_03_TEF021-S002-01.00.01_ja.pdf`, text at
`third_party/tron_forum/txt/…S002….txt`, p. ~50):

| observation in Z50 | SMP T-Kernel (TEF021-S002) | T-Kernel 2.0 |
|---|---|---|
| `T_CTSK`: after `resid` (+0x24) two words, the name at +0x30 | `… resid; ID domid; UW assprc; UB oname[8]` → +0x28 / +0x2c / +0x30 ✔ | `UB dsname[8]` at +0x28 ✘ |
| `tskatr |= 0x20000` and the word at +0x2c = 1 or 2 (helper `0x10172c6a`) | `TA_ASSPRC = 0x00020000`, `assprc` = the processor mask `TP_PRC1|TP_PRC2` ✔ | absent ✘ |
| attribute `0x40` + a unique name | `TA_ONAME = 0x40` "object name, duplicate → error" ✔ | `TA_DSNAME = 0x40` (debugger only, duplicates allowed) |
| error `0xffbb0000` on duplicate creation (S26) | **`E_ONAME = ERCD(-69,0)` = `0xffbb0000`** ✔ | no −69 code ✘ |
| `_u` functions (µs), `td_*_u` | absent | present |

Additionally, SMP T-Kernel defines `E_DOMAIN −68 (0xffbc0000)`,
`E_DACV −70 (0xffba0000, access-protection violation)`, `E_IPC −71`, `E_IPCA −72`,
`E_IPCS −73` (interprocessor communication errors) — if you meet these codes in dumps,
read them this way. Also defined there: `tk_cre_dom/tk_del_dom/tk_ref_dom` (domains),
`tk_fnd_xxx` (search for an object ID by its `oname` name), `tk_get_prc` (CPU core number).

**Conclusion:** the Z50 kernel is **SMP T-Kernel** extended with the T-Kernel 2.0 API (`_u`),
i.e. the "MP T-Kernel / T-Kernel 2.0 SMP" line of a commercial vendor (probably
eSOL eT-Kernel Multi-Core Edition — [HYP]). The SMP T-Kernel specification states outright
that **the numeric function codes are "実装定義" (implementation-defined)** (§3.2.5), so
the shift by 6 is a vendor's choice, not an error. Take the semantics of each call from
the SMP spec (it is more complete than 2.0 regarding names/domains/processors), and the
`T_Cxxx` structures — with the `domid/assprc/oname[8]` fields (see [TKERNEL2-MANUAL-RU.md](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL2-MANUAL-RU.md) §3.3).

The six cut-out numbers are not explained by the specification (in SMP T-Kernel both
candidate blocks — task exceptions and `get/set_tsp/rid/cpr` — are present);
by the callers (see above) it is the task exceptions that were cut out — hypothesis A.

The SMP domain/search calls (`tk_cre_dom`, `tk_fnd_*`, `tk_get_prc`) **have no wrappers**
in EG — either they are absent from the build, or they are called only from within the
kernel. If you ever need to find a task by name, that is a candidate to search for in
the kernel part (0x1003xxxx–0x1005xxxx) by the `svc #6` opcode with `fn ≥ 0x85`.
---

## 2. What else was found in the image

| finding | addresses | significance for debugging |
|---|---|---|
| **35 T-Kernel/DS wrappers** (`svc #9`) | `0x10035af8`–`0x10035e30` | The build contains `td_lst_*`, `td_ref_*`, `td_*_que`, `td_get_reg`, `td_inf_tsk`, `td_ref_dsname` and — most importantly — **`td_hok_svc` (0x10035b74), `td_hok_dsp` (0x10035b40), `td_hok_int` (0x10035b5c)**. This closes the CAM-SVC question from CAMERA-PLAYBOOK ("is td_hok_svc in the build"): the wrapper is there. Whether the kernel side is implemented — check by calling it (it will return `E_RSFN`/`E_NOSPT` if not). |
| **T-Monitor** (`svc #4`) | `0x10052180`–`0x100521bc` | `tm_monitor 0x10052180` (0), `tm_putchar 0x10052194` (2), `tm_putstring 0x100521a8` (4), `tm_exit 0x100521bc` (9) — the wrapper step is 0x14. `FUN_100521a8`, which the decompiler "sees" inside `tk_cre_tsk`, is `tm_putstring` from the kernel's fatal-error branch (a Ghidra function merge); the "putstring → exit" pair is a halt on a fatal error (`FUN_10038a14`). Where the output goes on the Z50 — not verified. |
| **console_out** (extended SVC, CONSIO) | `0x100521d0`, opcode `0x00210301` | Matches the official `CONSIO_CONSOLE_OUT_FN` — the T-Kernel console subsystem is in place. The only call site is the kernel console task `0x1003a910` (see below). |
| **Kernel console** (ARM, outside the tree until 2026-11-10) | `0x1003a80c` entry point, `0x1003a910` task, `0x1003a9a4` start, `0x1003aa70` stop | Start: `tk_cre_mbf{exinf, mbfatr 0x80, bufsz 0x1800, maxmsz 0x100}`, `tk_cre_tsk{TA_HLNG, pri 6, stksz 0x200}`, `tk_sta_tsk(id, 1)`. Writing: `tk_snd_mbf(mbf, buf, n, 0)` if the task is alive, otherwise character by character via `tm_putchar`; waiting for the drain — `tk_dly_tsk(100)` + `tk_ref_mbf` (up to 50 times). Task: `tk_rcv_mbf(mbf, buf, TMO_FEVR)` → `console_out(port, buf, n+1)`, on error — `tm_putchar`; exit via `tk_exd_tsk`. Stop — `tk_del_mbf`. [STATIC] |
| **_GetKernelCommonArea** (extended SVC, SYSTEM) | `0x10052efc`, opcode `0x10000109` | Matches the official one. Returns `CommArea*` — the kernel common area. |
| **Cache** (extended SVC, SEG_SVC=17) | `0x10035aac` (`0x010a0411`), `0x10035ad4` (`0x010b0211`, from Thumb via `0x10035ad0`) | **Used** [STATIC]: `seg_svc_010a(addr, len, mode, 2)` — 3 calls in module 0x1052 (mode 2 before reading a DMA buffer, 1 before handing over = `CC_INVALIDATE`/`CC_FLUSH`); `seg_svc_010b(3, 2)` — the whole cache, from `lib/cache 0x101db008/044`, when the range is > 0x45000. The official 0x010a/0x010b (`FlushMemCache`/`SetCacheMode`, argc 3) do not match in the number of arguments. |
| `tk_ret_int` (`svc #7`) | `0x10038db8`, `0x10039638`, `0x10052808` | Exits from interrupt handlers written in assembly (`TA_ASM`). |
| no `svc #8`, `#10`, `#11` in EG | — | The dispatcher (`SWI_DISPATCH`) is called only from within the kernel; there are no task exceptions and no "processes". |

In total the image contains 108 ARM `svc` sites, all of them in the kernel area
`0x10035a00–0x10053000` (two outliers `0x11ab8af4`, `0x11af02d4` lie in the library
block 0x11ab–0x11bf and are not analyzed). Thumb-`svc` were not searched for.

---

## 3. Consequences for the tree (what to rename) — DONE 2026-11-10

1. ✔ `symbols/verified.json`, `symbols/symbols.json`: all kernel-layer names have been
   re-assigned by `tools/name_tkernel_svcs.py` (rewritten: image scan + the minus-6 rule +
   the proven exceptions; map `symbols/tkernel/z50-svc.json`). 53 renamed,
   67 added (td_*/tm_*/extended SVC wrappers, glue, thunks).
2. ✔ Signatures: `tools/gen_type_seed.py` takes the prototypes of `tk_*` (syscall.h),
   `td_*` (dbgspt.h), `tm_*` (tmonitor.h), `tk_get_cfn` (sysmgr.h) and the glue signatures —
   109 signatures; the ARM entries of all 100 wrappers have been added to
   `build/arm_entries.txt` (previously Ghidra did not create `tk_set_flg 0x10036338`,
   `td_hok_int`, `console_out`, `_GetKernelCommonArea`, `seg_svc_010b`). The Ghidra
   run3d re-export → re-imported into the tree (see RECONSTRUCTION-STATUS 2026-11-10).
3. ✔ [`docs/MESSAGES.md`](messages.md): `tools/repair_callgraph.py` takes the senders/receivers from the
   map (`tk_set_flg/sig_sem/wup_tsk/snd_mbx/snd_mbf, nk_evf_set` against
   `tk_wai_flg/wai_sem/slp_tsk/rcv_mbx/rcv_mbf, nk_evf_*wait*`); previously there were
   `0x10035fb8` (= `tk_cre_sem`), `0x10036230` (= `tk_ref_mbx`) and the message buffers
   `0x10052260/84` (= `tk_rcv_mbf/tk_ref_mbf`). IRQ registrations — `tk_def_int
   0x10036000` (previously `0x10036278` = `tk_ref_mpl`).
4. `include/tk/tkernel.h`, `include/fw/app_api.h`: the addresses `tk_cre_tsk
   0x10035fdc`, `tk_sta_tsk 0x10036444`, `tk_dly_tsk 0x10036094`, `tk_ext_tsk
   0x100360e4`, `tk_exd_tsk 0x1005223c` and the glue `0x10173180/0x101731ca` — **correct**
   (these are exactly the ones verified on the camera). `tk_chg_slt 0x10035e70` — correct. The
   glue has been renamed to `nk_evf_*` (§6), the prototypes in tkernel.h fixed.
5. EG-RECON v2 (the kernel built from the official sources) uses
   the official numbering and its own wrappers — it is self-consistent and is not affected
   by this. But **stock** functions called under the v2 kernel will land in the wrong
   calls: for mixed runs, the `_svctbl` table of the z50a15 port must be rearranged by
   the minus-6 rule.

A quick cheat sheet of the "correct" addresses for your own tasks/patches:

| needed | wrapper address | opcode |
|---|---|---|
| create/start/delete a task | `tk_cre_tsk 0x10035fdc` · `tk_sta_tsk 0x10036444` · `tk_del_tsk 0x10036048` | 0x80010100 · 0x80030200 · 0x80020100 |
| exit a task | `tk_ext_tsk 0x100360e4` · `tk_exd_tsk 0x1005223c` · `tk_ter_tsk 0x100364b8` | 0x80040000 · 0x80050000 · 0x80060100 |
| wait/sleep/wake up | `tk_dly_tsk 0x10036094` · `tk_slp_tsk 0x100363a8` · `tk_wup_tsk 0x10036550` | 0x80520100 · 0x801b0100 · 0x801c0100 |
| event flags | `tk_cre_flg 0x10035f04` · `tk_set_flg 0x10036338` · `tk_clr_flg 0x10035e98` · `tk_wai_flg 0x10036504` · `tk_del_flg 0x10052f20` | 0x802c0100 · 0x802e0200 · 0x802f0200 · 0x80300500 · 0x802d0100 |
| semaphores | `tk_cre_sem 0x10035fb8` · `tk_sig_sem 0x10036384` · `tk_wai_sem 0x1003652c` · `tk_del_sem 0x10052b68` | 0x80220100 · 0x80240200 · 0x80250300 · 0x80230100 |
| mutexes | `tk_cre_mtx 0x10035f94` · `tk_loc_mtx 0x100361e8` · `tk_unl_mtx 0x100364e0` | 0x80270100 · 0x80290200 · 0x802a0100 |
| mailboxes | `tk_cre_mbx 0x10035f28` · `tk_snd_mbx 0x100363d0` · `tk_rcv_mbx 0x1003620c` · `tk_ref_mbx 0x10036230` | 0x80320100 · 0x80340200 · 0x80350300 · 0x80360200 |
| message buffers | `tk_cre_mbf 0x100521f4` · `tk_snd_mbf 0x100522a8` · `tk_rcv_mbf 0x10052260` · `tk_ref_mbf 0x10052284` · `tk_del_mbf 0x10052218` | 0x80370100 · 0x80390400 · 0x803a0300 · 0x803b0200 · 0x80380100 |
| memory pools | `tk_cre_mpl 0x10035f70` · `tk_get_mpl 0x10036150` · `tk_rel_mpl 0x10036310` · `tk_cre_mpf 0x10035f4c` · `tk_get_mpf 0x1003612c` · `tk_rel_mpf 0x100362e8` | 0x80450100 · 0x80470400 · 0x80480200 · 0x804a0100 · 0x804c0300 · 0x804d0200 |
| time | `tk_get_tim 0x100361c0` · `tk_set_tim 0x1003635c` · `tk_get_otm 0x10036174` | 0x80500100 · 0x804f0100 · 0x80510100 |
| cyclic timers/alarms | `tk_cre_cyc 0x10035ee0` · `tk_sta_cyc 0x1003641c` · `tk_stp_cyc 0x10036494` · `tk_del_cyc 0x10036024` · `tk_cre_alm 0x10035ebc` · `tk_sta_alm 0x100363f4` · `tk_stp_alm 0x1003646c` | 0x80530100 · 0x80550100 · 0x80560100 · 0x80540100 · 0x80580100 · 0x805a0200 · 0x805b0100 |
| interrupts | `tk_def_int 0x10036000` | 0x80430200 |
| dispatching | `tk_dis_dsp 0x1003606c` · `tk_ena_dsp 0x100360bc` · `tk_chg_pri 0x10035e48` · `tk_get_tid 0x1003619c` · `tk_ref_sys 0x1003629c` | 0x80070000 · 0x80080000 · 0x80090200 · 0x800d0000 · 0x805e0100 |
| debugging (DS) | `td_lst_tsk 0x10035c94` · `td_ref_tsk 0x10035e18` · `td_get_reg 0x10035b28` · `td_ref_dsname 0x10035d40` · `td_hok_svc 0x10035b74` | svc #9 |

Calling from your own ARM code — through these wrappers with a plain `blx`
(AAPCS, r0–r3 + stack). The wrappers are ARM code (not Thumb). Directly:
`ip = opcode`; for 5+ arguments `r4 = address of the fifth argument`; `svc #6` —
see [TKERNEL2-MANUAL-RU.md](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL2-MANUAL-RU.md) §4.

---

## 4. Full tables (generated from the image)

### Table 1. `svc #6` — T-Kernel/OS and extended SVCs

| wrapper | opcode in `ip` | fn·argc | name in the tree (before 2026-11-10) | **true function** | official T-Kernel 2.0 prototype | status |
|---|---|---|---|---|---|---|
| `0x10035aac` | `0x010a0411` | ext | tk_svc_0x10a0411 | **seg_svc_010a** ✏ | `INT seg_svc_010a(void *addr, INT len, UINT mode, INT 2)` | SEG_SVC(17) fn 0x010a; cache by range, 3 calls |
| `0x10035ad4` | `0x010b0211` | ext | — | **seg_svc_010b** ✏ | `INT seg_svc_010b(UINT mode, INT 2)` | SEG_SVC(17) fn 0x010b; the whole cache, 2 calls via `0x10035ad0` |
| `0x10035e48` | `0x80090200` | 0x09·2 | tk_chg_pri | **tk_chg_pri** | `ER tk_chg_pri( ID tskid, PRI tskpri )` | matches the official numbering |
| `0x10035e70` | `0x800a0200` | 0x0a·2 | tk_chg_slt | **tk_chg_slt** | `ER tk_chg_slt( ID tskid, RELTIM slicetime )` | matches the official numbering |
| `0x10035e98` | `0x802f0200` | 0x2f·2 | tk_loc_mtx | **tk_clr_flg** ✏ | `ER tk_clr_flg( ID flgid, UINT clrptn )` | minus-6 rule |
| `0x10035ebc` | `0x80580100` | 0x58·1 | tk_dly_tsk | **tk_cre_alm** ✏ | `ID tk_cre_alm( CONST T_CALM *pk_calm )` | minus-6 rule |
| `0x10035ee0` | `0x80530100` | 0x53·1 | tk_rel_mpf | **tk_cre_cyc** ✏ | `ID tk_cre_cyc( CONST T_CCYC *pk_ccyc )` | minus-6 rule |
| `0x10035f04` | `0x802c0100` | 0x2c·1 | tk_ref_sem | **tk_cre_flg** ✏ | `ID tk_cre_flg( CONST T_CFLG *pk_cflg )` | minus-6 rule |
| `0x10035f28` | `0x80320100` | 0x32·1 | tk_cre_flg | **tk_cre_mbx** ✏ | `ID tk_cre_mbx( CONST T_CMBX* pk_cmbx )` | minus-6 rule |
| `0x10035f4c` | `0x804a0100` | 0x4a·1 | tk_ret_int | **tk_cre_mpf** ✏ | `ID tk_cre_mpf( CONST T_CMPF *pk_cmpf )` | minus-6 rule |
| `0x10035f70` | `0x80450100` | 0x45·1 | tk_acp_por | **tk_cre_mpl** ✏ | `ID tk_cre_mpl( CONST T_CMPL *pk_cmpl )` | minus-6 rule |
| `0x10035f94` | `0x80270100` | 0x27·1 | tk_ena_wai | **tk_cre_mtx** ✏ | `ID tk_cre_mtx( CONST T_CMTX *pk_cmtx )` | minus-6 rule |
| `0x10035fb8` | `0x80220100` | 0x22·1 | tk_wup_tsk | **tk_cre_sem** ✏ | `ID tk_cre_sem( CONST T_CSEM *pk_csem )` | minus-6 rule |
| `0x10035fdc` | `0x80010100` | 0x01·1 | tk_cre_tsk | **tk_cre_tsk** | `ID tk_cre_tsk( CONST T_CTSK *pk_ctsk )` | matches the official numbering |
| `0x10036000` | `0x80430200` | 0x43·2 | tk_svc_0x80430200 | **tk_def_int** ✏ | `ER tk_def_int( UINT dintno, CONST T_DINT *pk_dint )` | minus-6 rule |
| `0x10036024` | `0x80540100` | 0x54·1 | tk_ref_mpf | **tk_del_cyc** ✏ | `ER tk_del_cyc( ID cycid )` | minus-6 rule |
| `0x10036048` | `0x80020100` | 0x02·1 | tk_svc_0x80020100 | **tk_del_tsk** ✏ | `ER tk_del_tsk( ID tskid )` | matches the official numbering |
| `0x1003606c` | `0x80070000` | 0x07·0 | tk_dis_dsp | **tk_dis_dsp** | `ER tk_dis_dsp( void )` | matches the official numbering |
| `0x10036094` | `0x80520100` | 0x52·1 | tk_dly_tsk | **tk_dly_tsk** | `ER tk_dly_tsk( RELTIM dlytim )` | minus-6 rule |
| `0x100360bc` | `0x80080000` | 0x08·0 | tk_ena_dsp | **tk_ena_dsp** | `ER tk_ena_dsp( void )` | matches the official numbering |
| `0x100360e4` | `0x80040000` | 0x04·0 | tk_ext_tsk | **tk_ext_tsk** | `void tk_ext_tsk( void )` | matches the official numbering |
| `0x10036108` | `0x807d0300` | 0x7d·3 | tk_get_mpf_u | **tk_get_cfn** ✏ | `INT tk_get_cfn( CONST UB *name, INT *val, INT max )` | exception to the minus-6 rule [STATIC]: all 10 call sites (0x10053204…0x1005333a) = `(adr "TMaxTskId"…"TMaxMplId", sp, 3)`, then `td_lst_*` and `max − n`; alphabetically — between `ext_tsk` and `get_mpf` ✓ |
| `0x1003612c` | `0x804c0300` | 0x4c·3 | tk_del_mpl | **tk_get_mpf** ✏ | `ER tk_get_mpf( ID mpfid, void **p_blf, TMO tmout )` | minus-6 rule |
| `0x10036150` | `0x80470400` | 0x47·4 | tk_rpl_rdv | **tk_get_mpl** ✏ | `ER tk_get_mpl( ID mplid, INT blksz, void **p_blk, TMO tmout )` | minus-6 rule |
| `0x10036174` | `0x80510100` | 0x51·1 | tk_del_mpf | **tk_get_otm** ✏ | `ER tk_get_otm( SYSTIM *pk_tim )` | minus-6 rule |
| `0x1003619c` | `0x800d0000` | 0x0d·0 | tk_get_tid | **tk_get_tid** | `ID tk_get_tid( void )` | matches the official numbering |
| `0x100361c0` | `0x80500100` | 0x50·1 | tk_cre_mpf | **tk_get_tim** ✏ | `ER tk_get_tim( SYSTIM *pk_tim )` | minus-6 rule |
| `0x100361e8` | `0x80290200` | 0x29·2 | tk_del_sem | **tk_loc_mtx** ✏ | `ER tk_loc_mtx( ID mtxid, TMO tmout )` | minus-6 rule |
| `0x1003620c` | `0x80350300` | 0x35·3 | tk_clr_flg | **tk_rcv_mbx** ✏ | `ER tk_rcv_mbx( ID mbxid, T_MSG **ppk_msg, TMO tmout )` | minus-6 rule |
| `0x10036230` | `0x80360200` | 0x36·2 | tk_wai_flg | **tk_ref_mbx** ✏ | `ER tk_ref_mbx( ID mbxid, T_RMBX *pk_rmbx )` | minus-6 rule |
| `0x10036254` | `0x804e0200` | 0x4e·2 | tk_rel_mpl | **tk_ref_mpf** ✏ | `ER tk_ref_mpf( ID mpfid, T_RMPF *pk_rmpf )` | minus-6 rule |
| `0x10036278` | `0x80490200` | 0x49·2 | tk_def_int | **tk_ref_mpl** ✏ | `ER tk_ref_mpl( ID mplid, T_RMPL *pk_rmpl )` | minus-6 rule |
| `0x1003629c` | `0x805e0100` | 0x5e·1 | tk_cre_alm | **tk_ref_sys** ✏ | `ER tk_ref_sys( T_RSYS *pk_rsys )` | minus-6 rule |
| `0x100362c0` | `0x80170200` | 0x17·2 | tk_ref_tsk | **tk_ref_tsk** | `ER tk_ref_tsk( ID tskid, T_RTSK *pk_rtsk )` | 0x0e–0x1a zone: judging by the 0x30–0x34-byte buffer at 4 call sites — hypothesis A [STATIC] |
| `0x100362e8` | `0x804d0200` | 0x4d·2 | tk_get_mpl | **tk_rel_mpf** ✏ | `ER tk_rel_mpf( ID mpfid, void *blf )` | minus-6 rule |
| `0x10036310` | `0x80480200` | 0x48·2 | tk_ref_por | **tk_rel_mpl** ✏ | `ER tk_rel_mpl( ID mplid, void *blk )` | minus-6 rule |
| `0x10036338` | `0x802e0200` | 0x2e·2 | — | **tk_set_flg** ✏ | `ER tk_set_flg( ID flgid, UINT setptn )` | minus-6 rule |
| `0x1003635c` | `0x804f0100` | 0x4f·1 | tk_ref_mpl | **tk_set_tim** ✏ | `ER tk_set_tim( CONST SYSTIM *pk_tim )` | minus-6 rule |
| `0x10036384` | `0x80240200` | 0x24·2 | tk_sig_tev | **tk_sig_sem** ✏ | `ER tk_sig_sem( ID semid, INT cnt )` | minus-6 rule |
| `0x100363a8` | `0x801b0100` | 0x1b·1 | tk_ras_tex | **tk_slp_tsk** ✏ | `ER tk_slp_tsk( TMO tmout )` | minus-6 rule |
| `0x100363d0` | `0x80340200` | 0x34·2 | tk_set_flg | **tk_snd_mbx** ✏ | `ER tk_snd_mbx( ID mbxid, T_MSG *pk_msg )` | minus-6 rule |
| `0x100363f4` | `0x805a0200` | 0x5a·2 | tk_del_cyc | **tk_sta_alm** ✏ | `ER tk_sta_alm( ID almid, RELTIM almtim )` | minus-6 rule |
| `0x1003641c` | `0x80550100` | 0x55·1 | tk_set_tim | **tk_sta_cyc** ✏ | `ER tk_sta_cyc( ID cycid )` | minus-6 rule |
| `0x10036444` | `0x80030200` | 0x03·2 | tk_sta_tsk | **tk_sta_tsk** | `ER tk_sta_tsk( ID tskid, INT stacd )` | matches the official numbering |
| `0x1003646c` | `0x805b0100` | 0x5b·1 | tk_sta_cyc | **tk_stp_alm** ✏ | `ER tk_stp_alm( ID almid )` | minus-6 rule |
| `0x10036494` | `0x80560100` | 0x56·1 | tk_get_tim | **tk_stp_cyc** ✏ | `ER tk_stp_cyc( ID cycid )` | minus-6 rule |
| `0x100364b8` | `0x80060100` | 0x06·1 | tk_ter_tsk | **tk_ter_tsk** | `ER tk_ter_tsk( ID tskid )` | matches the official numbering |
| `0x100364e0` | `0x802a0100` | 0x2a·1 | tk_sig_sem | **tk_unl_mtx** ✏ | `ER tk_unl_mtx( ID mtxid )` | minus-6 rule |
| `0x10036504` | `0x80300500` | 0x30·5 | tk_unl_mtx | **tk_wai_flg** ✏ | `ER tk_wai_flg( ID flgid, UINT waiptn, UINT wfmode, UINT *p_flgptn, TMO tmout )` | minus-6 rule |
| `0x1003652c` | `0x80250300` | 0x25·3 | tk_wai_tev | **tk_wai_sem** ✏ | `ER tk_wai_sem( ID semid, INT cnt, TMO tmout )` | minus-6 rule |
| `0x10036550` | `0x801c0100` | 0x1c·1 | tk_end_tex | **tk_wup_tsk** ✏ | `ER tk_wup_tsk( ID tskid )` | minus-6 rule |
| `0x100521d0` | `0x00210301` | ext | — | **console_out** | `ER console_out(W port, B *buf, UW len)` | CONSIO_SVC(1) fn 0x21 argc 3 — matches the official CONSIO_CONSOLE_OUT_FN |
| `0x100521f4` | `0x80370100` | 0x37·1 | tk_ref_flg | **tk_cre_mbf** ✏ | `ID tk_cre_mbf( CONST T_CMBF *pk_cmbf )` | minus-6 rule |
| `0x10052218` | `0x80380100` | 0x38·1 | tk_cre_mbx | **tk_del_mbf** ✏ | `ER tk_del_mbf( ID mbfid )` | minus-6 rule |
| `0x1005223c` | `0x80050000` | 0x05·0 | tk_exd_tsk | **tk_exd_tsk** | `void tk_exd_tsk( void )` | matches the official numbering |
| `0x10052260` | `0x803a0300` | 0x3a·3 | tk_snd_mbx | **tk_rcv_mbf** ✏ | `INT tk_rcv_mbf( ID mbfid, void *msg, TMO tmout )` | minus-6 rule |
| `0x10052284` | `0x803b0200` | 0x3b·2 | tk_rcv_mbx | **tk_ref_mbf** ✏ | `ER tk_ref_mbf( ID mbfid, T_RMBF *pk_rmbf )` | minus-6 rule |
| `0x100522a8` | `0x80390400` | 0x39·4 | tk_del_mbx | **tk_snd_mbf** ✏ | `ER tk_snd_mbf( ID mbfid, CONST void *msg, INT msgsz, TMO tmout )` | minus-6 rule |
| `0x10052b68` | `0x80230100` | 0x23·1 | tk_can_wup | **tk_del_sem** ✏ | `ER tk_del_sem( ID semid )` | minus-6 rule |
| `0x10052efc` | `0x10000109` | ext | — | **_GetKernelCommonArea** | `ER _GetKernelCommonArea( CommArea **area )` | SYSTEM_SVC(9) fn 0x1000 argc 1 — matches the official one |
| `0x10052f20` | `0x802d0100` | 0x2d·1 | tk_cre_mtx | **tk_del_flg** ✏ | `ER tk_del_flg( ID flgid )` | minus-6 rule |

### Table 2. `svc #9` — T-Kernel/DS (debugging support), official numbering

| wrapper | opcode | name in the tree | **function** | prototype |
|---|---|---|---|---|
| `0x10035af8` | `0x80220300` | FUN_10035af8 | **td_flg_que** | `INT td_flg_que( ID flgid, ID list[], INT nent )` |
| `0x10035b10` | `0x801f0200` | FUN_10035b10 | **td_get_otm** | `ER td_get_otm( SYSTIM *tim, UINT *ofs )` |
| `0x10035b28` | `0x801b0400` | FUN_10035b28 | **td_get_reg** | `ER td_get_reg( ID tskid, T_REGS *regs, T_EIT *eit, T_CREGS *cregs )` |
| `0x10035b40` | `0x802c0100` | FUN_10035b40 | **td_hok_dsp** | `ER td_hok_dsp( CONST TD_HDSP *hdsp )` |
| `0x10035b5c` | `0x802d0100` | — | **td_hok_int** | `ER td_hok_int( CONST TD_HINT *hint )` |
| `0x10035b74` | `0x802b0100` | FUN_10035b74 | **td_hok_svc** | `ER td_hok_svc( CONST TD_HSVC *hsvc )` |
| `0x10035b8c` | `0x801a0300` | FUN_10035b8c | **td_inf_tsk** | `ER td_inf_tsk( ID tskid, TD_ITSK *itsk, BOOL clr )` |
| `0x10035ba4` | `0x800b0200` | FUN_10035ba4 | **td_lst_alm** | `INT td_lst_alm( ID list[], INT nent )` |
| `0x10035bbc` | `0x800a0200` | FUN_10035bbc | **td_lst_cyc** | `INT td_lst_cyc( ID list[], INT nent )` |
| `0x10035bd4` | `0x80030200` | FUN_10035bd4 | **td_lst_flg** | `INT td_lst_flg( ID list[], INT nent )` |
| `0x10035bec` | `0x80060200` | FUN_10035bec | **td_lst_mbf** | `INT td_lst_mbf( ID list[], INT nent )` |
| `0x10035c04` | `0x80040200` | FUN_10035c04 | **td_lst_mbx** | `INT td_lst_mbx( ID list[], INT nent )` |
| `0x10035c1c` | `0x80080200` | FUN_10035c1c | **td_lst_mpf** | `INT td_lst_mpf( ID list[], INT nent )` |
| `0x10035c34` | `0x80090200` | FUN_10035c34 | **td_lst_mpl** | `INT td_lst_mpl( ID list[], INT nent )` |
| `0x10035c4c` | `0x80050200` | FUN_10035c4c | **td_lst_mtx** | `INT td_lst_mtx( ID list[], INT nent )` |
| `0x10035c64` | `0x80070200` | FUN_10035c64 | **td_lst_por** | `INT td_lst_por( ID list[], INT nent )` |
| `0x10035c7c` | `0x80020200` | FUN_10035c7c | **td_lst_sem** | `INT td_lst_sem( ID list[], INT nent )` |
| `0x10035c94` | `0x80010200` | FUN_10035c94 | **td_lst_tsk** | `INT td_lst_tsk( ID list[], INT nent )` |
| `0x10035cac` | `0x80230300` | FUN_10035cac | **td_mbx_que** | `INT td_mbx_que( ID mbxid, ID list[], INT nent )` |
| `0x10035cc4` | `0x80290300` | FUN_10035cc4 | **td_mpf_que** | `INT td_mpf_que( ID mpfid, ID list[], INT nent )` |
| `0x10035cdc` | `0x802a0300` | FUN_10035cdc | **td_mpl_que** | `INT td_mpl_que( ID mplid, ID list[], INT nent )` |
| `0x10035cf4` | `0x80240300` | FUN_10035cf4 | **td_mtx_que** | `INT td_mtx_que( ID mtxid, ID list[], INT nent )` |
| `0x10035d0c` | `0x80160200` | FUN_10035d0c | **td_ref_alm** | `ER td_ref_alm( ID almid, TD_RALM *ralm )` |
| `0x10035d24` | `0x80150200` | FUN_10035d24 | **td_ref_cyc** | `ER td_ref_cyc( ID cycid, TD_RCYC *rcyc )` |
| `0x10035d40` | `0x802e0300` | FUN_10035d40 | **td_ref_dsname** | `ER td_ref_dsname( UINT type, ID id, UB *dsname )` |
| `0x10035d58` | `0x800e0200` | FUN_10035d58 | **td_ref_flg** | `ER td_ref_flg( ID flgid, TD_RFLG *rflg )` |
| `0x10035d70` | `0x80110200` | FUN_10035d70 | **td_ref_mbf** | `ER td_ref_mbf( ID mbfid, TD_RMBF *rmbf )` |
| `0x10035d88` | `0x800f0200` | FUN_10035d88 | **td_ref_mbx** | `ER td_ref_mbx( ID mbxid, TD_RMBX *rmbx )` |
| `0x10035da0` | `0x80130200` | FUN_10035da0 | **td_ref_mpf** | `ER td_ref_mpf( ID mpfid, TD_RMPF *rmpf )` |
| `0x10035db8` | `0x80140200` | FUN_10035db8 | **td_ref_mpl** | `ER td_ref_mpl( ID mplid, TD_RMPL *rmpl )` |
| `0x10035dd0` | `0x80100200` | FUN_10035dd0 | **td_ref_mtx** | `ER td_ref_mtx( ID mtxid, TD_RMTX *rmtx )` |
| `0x10035de8` | `0x800d0200` | FUN_10035de8 | **td_ref_sem** | `ER td_ref_sem( ID semid, TD_RSEM *rsem )` |
| `0x10035e00` | `0x801d0100` | FUN_10035e00 | **td_ref_sys** | `ER td_ref_sys( TD_RSYS *rsys )` |
| `0x10035e18` | `0x80180200` | FUN_10035e18 | **td_ref_tsk** | `ER td_ref_tsk( ID tskid, TD_RTSK *rtsk )` |
| `0x10035e30` | `0x80210300` | FUN_10035e30 | **td_sem_que** | `INT td_sem_que( ID semid, ID list[], INT nent )` |

### Table 3. `svc #4` — T-Monitor

| `svc` site | function number (`ip`) | **function** | prototype |
|---|---|---|---|
| `0x10052188` | 0 | **tm_monitor** | `void tm_monitor( void )` |
| `0x1005219c` | 2 | **tm_putchar** | `INT tm_putchar( INT c )` |
| `0x100521b0` | 4 | **tm_putstring** | `INT tm_putstring( const UB *buff )` |
| `0x100521c4` | 9 | **tm_exit** | `void tm_exit( INT mode )` |
| `0x11af02d4` | None | **?** | `` |

### Table 4. `svc #7` — `tk_ret_int` (exit from a TA_ASM interrupt handler)

| `svc` site |
|---|
| `0x10038db8` |
| `0x10039638` |
| `0x10052808` |
| `0x11ab8af4` |

---

## 5. Confirmations from the firmware itself (2026-11-10)

- **The kernel SYSCONF text** is embedded in the image @ `0x10552080` (read from
  `0x10038a7c`):
  `TSysPrNum 2, TKerPrNum 2, TMaxTskId 512, TMaxDomId 100, TTimPeriod 1,
  TSVCLimit 3, TInitTskPri 250, TSmpcallIpiIrq 1 …` — analysis in
  [TKERNEL2-MANUAL-RU.md](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL2-MANUAL-RU.md) §1.1.
- **Nikon DebugTool** (`services/settings`, the `FUN_101ab474` Task Monitor) calls
  `td_ref_tsk 0x10035e18`, `td_inf_tsk 0x10035b8c`, `td_ref_dsname 0x10035d40` —
  exactly the functions Table 2 gives → the DS numbering is confirmed by Nikon's code;
  the DS implementation in the kernel is, apparently, enabled. See MANUAL §11.
- No Thumb-`svc` with `ldr.w ip` was found in the image — all kernel calls go through
  the ARM wrappers from Tables 1–3.
- There is no T2EX (neither the `So*/Fs*/Pm*` configuration lines nor the subsystem
  codes 12/14/15/18); the DEVICE (8) subsystem has no wrapper.

---

## 6. Nikon glue, thunks and SYSCONF counters (2026-11-10) [STATIC, disassembly]

**Glue over the event flags** (Thumb, `0x10173136–0x10173284`). The Nikon flag object is
`{ ID id; char name[8]; }`, the functions take a **pointer** to it. Until 2026-11-10 three of
them bore system-call names (`tk_set_flg`, `tk_set_evt`, `tk_wai_flg` with
5 arguments) — this broke both the names and the types of ~300 callers.

| address | name | what it does |
|---|---|---|
| `0x10173136` | `nk_evf_create(evf, iflgptn, fifo, name)` | `T_CFLG{exinf 0, TA_WMUL \| (fifo==1 ? TA_TFIFO : TA_TPRI) \| (name ? TA_ONAME), iflgptn, —, oname@+0x10}` → `tk_cre_flg`; `evf->id` = the result, the name is copied into `evf->name`. Confirms the SMP layout of `T_CFLG` (`oname` at +0x10) |
| `0x10173180` | `nk_evf_set(evf, ptn)` | `tk_set_flg(evf->id, ptn)` (a tail `b.w` to the thunk `0x10036334`) [UNI S27] |
| `0x10173186` | `nk_evf_clr(evf, ptn)` | `tk_clr_flg(evf->id, ~ptn)` — **clear** the `ptn` bits |
| `0x1017318e` / `0x101731ac` | `nk_evf_wait_or[_clr](evf, ptn, p)` | `tk_wai_flg(id, ptn, TWF_ORW[\|TWF_BITCLR], p ?: &tmp, TMO_FEVR)`, returns 1 |
| `0x101731ca` / `0x101731ea` | `nk_evf_twait_or[_clr](evf, ptn, p, tmo)` | the same with a timeout; returns 1 on `E_OK`, otherwise 0 |
| `0x1017320a` / `0x10173228` | `nk_evf_wait_and[_clr](evf, ptn, p)` | `TWF_ANDW[\|TWF_BITCLR]`, `TMO_FEVR` |
| `0x10173246` / `0x10173266` | `nk_evf_twait_and[_clr](evf, ptn, p, tmo)` | the same with a timeout |

**Thumb→ARM thunks.** In front of 21 wrappers lies the word `0x46c04778` = Thumb
`bx pc; nop`: Thumb code does a `b.w` to it and lands in the ARM wrapper at +4
(`0x10036334 → tk_set_flg 0x10036338`, `0x10035e94 → tk_clr_flg`, …). In the tree they
are named `thunk_<address>_<wrapper>` (like the other thunks).

**`tk_get_cfn` instead of a `_u` function.** `0x10036108` (`0x807d0300`) is neither
`tk_sta_alm_u` nor `tk_get_mpf_u`: ten functions `0x10053204…0x1005333a` call it as
`tk_get_cfn("TMaxTskId"…"TMaxMplId", &max, 3)`, then `td_lst_xxx(buf, 1)` and
return `max − n` — "how many object IDs are free". This is an exception to the minus-6
rule (at the vendor, `tk_get_cfn` is a system call). Conclusion for G3: the `_u` functions
are most likely absent from the Z50 kernel altogether.

---

To regenerate the tables of this document and the name map:

```bash
python -I tools/tk_svc_map.py ../emulator/firmware/extracted/z50-eg-stock.bin third_party/tkernel_2 firmware/auto/kernel build/tk-svc-map.md
```

```bash
python tools/name_tkernel_svcs.py --dry-run
```
