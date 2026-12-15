# RECONSTRUCTION-STATUS

[Русская версия](reconstruction-status.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\RECONSTRUCTION-STATUS.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/RECONSTRUCTION-STATUS.md), 2026-11-12.

Tags (the tags of the original are given in Latin form): [CAM] — proven on camera; [CAM Snn] — proven on camera, reference to blueprint item Snn; [CAM blob] — proven on camera (sensor blob); [CAM+STATIC] — camera/static correlation; [STATIC] — statics (decompiled code/disassembly); [QEMU] — executed in QEMU; [UNI] — Unicorn; [HYP] — assumption (source tags [ГИПОТЕЗА]/[П]/[H]); [SYNTH] — synthetic input, not camera data; [SEND] — the "sender" marker of the [MESSAGES.md](messages.md) message table (not an evidence class).

## Update 2026-11-12: kernel call audit, handlers from tables, run3l re-export

- Kernel call audit against `symbols/tkernel/z50-svc.json`: 132 names present in the spec,
  101 prototypes match the spec; the kernel console seeded; edges through thunks
  (`thunk_*`) are counted in the graph.
- `gen_type_seed.py`: 111 signatures, 17 structures (added `T_CTSK/CSEM/CFLG/CMBX/
  CMTX/CMBF/CMPF/CMPL`), 37 tk-types. **Do not add `T_MSG` into the seed as a structure** — in
  run3k the 4-byte structure gave 92 cc errors. Opaque tk-types in `tk_defs.h` under
  `RECON_CC_CHECK` — `unsigned char`, otherwise `struct`.
- Ghidra skipped handlers that are referenced only by a pointer from a table (they sit in
  the gaps between functions). `tools/gap_entries_scan.py` + `gap_entries_filter.py`
  → `symbols/main-gap-entries.txt` (13,214 entries; below `0x10053000` — the ARM code and
  data zone of the kernel — do not seed, it yields `halt_baddata`). The new entries absorb
  common tails of earlier functions, so the earlier entries are seeded explicitly:
  `symbols/main-prev-entries.txt` (360). `main-extra-arm-entries.txt`: +`0x10052ec8`.
- Ghidra run3l (`%USERPROFILE%\z50-ghidra\run3l.cmd`, export3l): 61,867 functions in the
  export, **51,615** in the main tree (was 37,609), 73 modules; ARM926 — 9,238 separately.
  Graph: 225,847 edges, 94.4% coverage. `halt_baddata`: 923 files (run3d — 959).
- `import_ghidra.py`: names on switch labels (`switchD_x::caseD_y`, `::caseD_0`,
  `default`) are flattened for main as well.
- Remnants: 3 functions absorbed by neighbors (`0x100b76fc`, `0x10115b78`, `0x102f55f6`);
  40 kernel calls from tails without an owning function.
- Trap: `Copy-Item` preserves the old mtime of a header → cc-check picks up the old PCH;
  after copying headers, update `LastWriteTime`.
- Checks: cc-check strict main — 100% (51,615/0), check_tree 51,615/0, src_check
  19/0, selftest/diff PASS, diff-funcs 2692/0 PASS, build_image OK (vector0 0xea000006).

## Update 2026-11-10 (night): English specifications from the Web Archive, G4 closed

- tron.org responds 429 to everything; the new `tools/tron_fetch_wayback.py` looks up the
  real snapshots via CDX and downloads `<ts>id_/`: 93 of the 94 missing PDFs (en: T-Kernel 2.0
  TEF020-S001-02.01.00, T-Monitor S002, μT-Kernel 2.0 S004, T2EX S009, Standard
  Extension S006, μITRON 4.0 TEF024-S001, AMP/SMP Standard Extension TEF021-S003/S004 and
  others). Text — `tron_pdf2txt.py`; useful/junk sorting (automatic, by the
  Haiku model) — `third_party/tron_forum/README.md`.
- Using the English SMP kernel spec (TEF021-S002) and the creation sites in the image,
  **G4 is closed**: `T_CSEM` (helper `0x10172d60`, oname +0x14), `T_CMTX`
  (`0x10172e9c/ede`, +0x10), `T_CFLG` (`0x10173136`, +0x10); `T_CMBX/CMBF/CMPF/CMPL`
  and `TD_RTSK` (0x44, G5) — per the spec. Structures with size checks —
  `include/tk/tkernel.h`; manual §3.3, §9, §14, §15.
- Fixed in the manual: TEF021-S004 is the SMP **Standard Extension** (`tkse_*`), not the kernel.
- Checks: src_check 19/0, build_image OK (vector0 0xea000006).

## Update 2026-11-10 (evening): kernel names fixed across the whole tree, Ghidra run3d re-export

The Z50 kernel is SMP T-Kernel 1.00.01 with `svc #6` numbering "T-Kernel 2.0 minus 6"
(docs/TKERNEL-Z50-SVC-MAP-RU.md). The old names were taken from the official table
directly — 46 of the 62 wrappers and all their signatures were foreign. Done:

- `tools/name_tkernel_svcs.py` rewritten (image scan + the −6 rule + proven exceptions) →
  `symbols/tkernel/z50-svc.json`; `verified.json`/`symbols.json`:
  53 renamed, 67 added (td_* ×35, tm_* ×4, console_out,
  _GetKernelCommonArea, seg_svc_010a/b, glue `nk_evf_*` ×11, 21 thunks
  `thunk_<address>_<wrapper>`). Backup — `build/symbols.prev-svc-z50/`.
- G1 closed (`0x100362c0` = `tk_ref_tsk`, a T_RTSK buffer at 4 call sites), G2
  (`0x10036108` = **`tk_get_cfn`**, 10 calls with "TMax*Id"), G6 (the SEG wrappers are
  not used in EG). The glue `0x10173180/86/ca` had been named `tk_set_flg/tk_set_evt/
  tk_wai_flg` — these are `nk_evf_set/clr/twait_or` over the object `{ID id; char name[8]}`.
- `gen_type_seed.py`: 109 signatures (tk_* + td_* from dbgspt.h + tm_* from tmonitor.h +
  tk_get_cfn from sysmgr.h + the glue); 66 ARM entries of the wrappers in
  `build/arm_entries.txt` (Ghidra previously did not create `tk_set_flg 0x10036338`,
  `td_hok_int`, `console_out`…; `fix_entries.py` now finds them itself).
- Ghidra run3d (`%USERPROFILE%\z50-ghidra\run3d.cmd`, export3d) → the tree re-imported:
  37,609 functions (+15). `import_ghidra.py`: Z50FullSeed module labels
  (`kernel_svc_<address>`) are replaced by the name from symbols; a thunk named by
  Ghidra after the target label gets `thunk_<own>_<target>` (`0x10172d3e` =
  `thunk_10172d3e_tk_dly_tsk`, 289 calls); `Z50TypeSeed.java` renames such labels in
  the following runs.
- `repair_callgraph.py`: message senders/receivers and IRQ registrations — from the svc
  map (before: `0x10035fb8` = tk_cre_sem, `0x10036230` = tk_ref_mbx, message buffers,
  `tk_def_int` = `0x10036278` = tk_ref_mpl). 35 IRQ registrations found (was 0).
  [MESSAGES.md](messages.md), [BOOT-SEQUENCE.md](boot-sequence.md), [WRITERS-MAP.md](writers-map.md) rebuilt.
- `include/tk/tkernel.h`: prototypes of the glue `nk_evf_*`, `NK_EVF`, `TWF_*`,
  `tk_get_cfn`; `src/kernel/tk_syscalls.c`: the full table (132 entries).
- Checks: cc-check strict main — 100% (after `gen_data_protos.py`; without it
  23 files with new `DAT_*`), check_tree 37,609/0, src_check 19/0, selftest/diff/
  diff-funcs PASS, build_image OK (EG-RECON.BIN, vector0 0xea000006) — on Z:.

## Update 2026-11-09 (B1): the tree re-exported with consistent signatures

- **cc-check strict: 52.2% → 92.2%** (500 files, seed 42). Argument count errors
  ("too few/many arguments"), formerly ~3/4 of all, are **0**. Of the 188,244
  call sites with a definition in the tree, 122 disagree with it (0.1%).
  Details and how to reproduce: [TYPING-B1-RU.md](https://github.com/n510z/z50-firmware-re/blob/main/z50-ghidra/docs/references/typing-b1.md).
- What was done:
  1. the `code` type in `ghidra_types.h` = a function type, not a pointer;
  2. the type seed: the resizer tables 0x1136e4dc/564/828 = 17 descriptors `{base,count}`;
  3. Ghidra with **Decompiler Parameter ID** (previously not enabled) → signatures in the DB;
  4. **129 ARM functions** (the T-Kernel kernel, the library 0x11ab–0x11bf) are analyzed in
     ARM mode (`fix_entries.py`, `Z50FullSeed.java`); DECOMPILE FAILED 136 → 46;
  5. **28 variadic functions** (log printf 0x11a04a80, sprintf 0x10172e70 and others,
     `detect_varargs.py`, `Z50VarArgs.java`): call sites with the real number
     of arguments;
  6. header generators: `size_t`, the seed structures in `tk_defs.h`, the ambiguous
     `caseD_*` names, unknown return = `undefined4`.
- The `firmware/auto` tree (47,791 functions) and `firmware/protos` replaced; the previous
  ones — `firmware/auto.prev-2026-11-07`, `firmware/protos.prev-2026-11-07`,
  `build/INDEX.prev-2026-11-07.csv`.
- **E-04 closed:** 0x119ec030–0x11c32ef0 (2.3 MB, ~10,900 tree functions) — the firmware
  of the second processor **ARM926**, linked at 0xc1000000; the main CPU only
  copies it (task 0x102f9874). This is where the ~960 `halt_baddata` and "calls into
  data" came from.
- **ARM926 split out (2026-11-09):** a separate Ghidra program (base 0xc1000000,
  language v7) → `firmware/auto-arm926/` (9,558 functions, strict 77.6%, arity 0),
  `INDEX-arm926.csv`, `protos-arm926/`; checks with `Z50_TREE=arm926`. Inside the blob
  a Thumb-2 section of yet another kernel was found (~0x11af8000–0x11bfffff, base unknown).
  The main CPU tree is now **37,539 functions, strict 94.6%, arity 0,
  `halt_baddata` 18**. Details: [ARM926-RU.md](arm926.md).
- **ARM926 analyzed (2026-11-09, evening):** it is the communication processor (the
  Wi-Fi/BT of the Murata 1MW chip = BCM43455). The Thumb-2 section is not the camera
  kernel but a payload for the chip: the BT patch `.hcd` (BCM4345C0) and two Wi-Fi
  7.45.244 images with base **0x198000** + NVRAM (`tools/arm926/extract_payloads.py`).
  The ARM926 tree — **6,262 functions, 73 modules by driver strings**
  (`symbols/modules-arm926.json`), 36 names (`symbols/symbols-arm926.json`), strict
  **89.6%**, arity 0. The **IPCU** protocol of main CPU ↔ ARM926 is described from both
  sides, the call map — `tools/arm926/ipcu_map.py` (ARM926-RU.md §8). The main tree after
  the common declaration fixes — strict **94.8%**.
- **Open ARM926 sources downloaded:** `third_party/iperf-2.0.2` (exactly the camera
  version) and `third_party/wifi-test-suite-linux-dut`; `tools/arm926/name_from_sources.py`
  gave 65 names by string matches, `tools/arm926/name_by_callgraph.py` — 12 more by the
  call graph (113 in ARM926 in total).
- **IPCU commands analyzed (ARM926-RU.md §8.1):** 8 services; service 2 — 115 camera
  API commands `CAM_*`, service 6 — BSD sockets (socket…select, FD_*), 5 — mDNS and
  aborting blocking sockets, 4 — data transfer over TCP, 7 — DHCP leases.
  Conclusion [HYP]: the main CPU has no network of its own — everything goes through
  the ARM926 sockets. Names on both sides (`Arm926Ipcu_*`, `Arm926Sock_*` in
  `symbols.json` — the main tree rebuilt, strict 94.8%, arity 0). An ARM926 v8 Ghidra
  run with entries from the tables added 97 handlers: ARM926 — 6,359 functions, 309 names,
  strict 89.8% across all files. All 6,262 ARM926 files:
  strict 89.6% (the names break nothing — the same count without them).
- **All 115 `CAM_*` commands of service 2 named (ARM926-RU.md §8.2, `build/cam-api.md`):**
  BT 0x00–0x1e, SPP, FTP, BLE, GATT client/server, iAP, Wi-Fi 0x5b–0x69, WPS 0x6a–0x72.
  `tools/arm926/name_cam_api.py` cross-checks every name against the event table
  (Unicorn), the logs and the expectations of the Nikon tests and the class/subcode of
  the message to the stack — 0 conflicts, 3 without signs (0x1f, 0x20, 0x40 — [HYP]).
  ARM926 — 528 names (`CAM_*`, `CamCore_*`, `Ipcu2_Cmd*_CAM_*`), the main CPU — 115
  `Arm926Cam_*` wrappers (`symbols.json` 2,939). Both trees rebuilt: strict 89.8% /
  94.8%, arity 0.
- **The main CPU above `Arm926Cam_*` named (ARM926-RU.md §8.3):** 62 `Arm926CamReq_*`
  requests (each waits for its own `CAM_*_ACCEPT` — cross-checked, 0 conflicts),
  `Arm926CamReq_Begin/End`, `Arm926Cam_SubscribeEvent`, 25 connection-control functions
  `Wdc*` (the sources WdcBleCtrl.c/WdcBtcCtrl.c/WdcCtrl.c; LifeShare*.c — apparently,
  SnapBridge). `symbols.json` 3,027.
- **2026-11-10: stages 0–1 of the plan done.** The metric — the whole tree per file
  (`tools/cc_perfile.py`, UTF-8, a precompiled header ×2.7): ARM926
  **89.8 → 96.15%**, the main CPU **93.4 (sample) → 96.89%** (whole, 37,594 files),
  arity 0. A main CPU Ghidra run 3c (+55 functions from
  `symbols/main-extra-entries.txt`): 39 more `Arm926CamReq_*` requests (101 in total)
  and 15 `Wdc*` functions; thunks are named after the target
  (`thunk_102fa5ec_Arm926Cam_GetDDBPtr`); the modules `services/wdc` (314) and
  `services/lifeshare` (+LifeShare*.c); the call graph rebuilt from export3c
  (ARM926-RU.md §8.3).
- **2026-11-10: stages 2–3 of the plan done** ([COMPILE-100-PLAN-RU.md](compile-100-plan.md)):
  cc-check strict — the main CPU **96.89 → 100%** (37,594 of 37,594), ARM926
  **96.15 → 99.67%** (the remaining 21 — Ghidra type errors, stage 4); arity 0.
  Stage 2 — `tools/fix_thunk_protos.py` (thunk prototypes from the definitions: 75 and 14);
  stage 3 — normalization of the Ghidra artifacts in the copy for gcc
  (`cc_check.prepare_stage3`, the tree is not touched) and the header mode
  `-DRECON_CC_CHECK`. Fixed in the import: stale prototype modules
  (→ `build/stale-protos*`), moved definitions, a stale libc signature substitution,
  `*/` in a note.
- **The plan to 100% strict — [COMPILE-100-PLAN-RU.md](compile-100-plan.md).** Metric
  correction: the main tree on a 3,000 sample — **93.4%** (the 500 sample gave 94.8%).
  Most errors are defects of our data declarations (`f(DAT_x)` taken for a type cast —
  a verified fix repairs 202 of 219 ARM926 files).

## Update 2026-11-09: path hygiene, the MCU/display map, loader+Snake, navigation for AI

- **The verify pipeline FIXED on this machine (2 path defects):**
  1. `tools/paths.py` rewritten to auto-detect EMU (env Z50_EMU_ROOT → the neighboring
     `../emulator` → Desktop → admin) and gcc (env Z50_MSYS_BIN → the real mingw64);
     13 tools taken off the `%USERPROFILE%` and `E:/new` hardcoding.
  2. `qemu_recon_evidence.py` took the QEMU DLL from an empty junction `EMU/.toolchain`
     → now `paths.MSYS_BIN`. **QEMU boot PASS again (16/16, 0.84 s).**
  Regressions: verify.cmd ALL PASS (selftest 19/19, diff, diff-funcs 2692/2692,
  QEMU 16/16), src_check 19/19.
- **The MCU and display map put into the headers** (previously it lived only in the
  model/reports):
  - `include/fw/exmcu.h` — the external MCU: SPI transport, the family table
    `0x11367d8c` (read from the stock bytes), the button decoder id7 `0x10243f32`,
    the button-snapshot polling point `0xc29722cc`, the mode dial (byte +0x10).
  - `include/hw/hw_map_ext.h` — the display controller 0x20140000 (LCD/overlay 0x107),
    the resizer output channel (DMA progress, the stopper signature 0x0e900000),
    the IMP0/IMP1 extra registers, SD, MCU-GPIO.
- **The program loader from SD + the Snake game (a project + a verified core):**
  - `include/fw/app_api.h` — the NKA1 format (CRC-16/XMODEM) and the portable service
    table `app_api_t` (malloc/free/mem/cache, tk_*, files, settings, buttons,
    LCD, keymap, log, stop_request).
  - `src/apps/snake/snake_core.c` — the game core, **verified with the host gcc**
    (`tools/test_snake_host.py`: movement/food/wall/self-intersection/180-turn/
    pause/determinism — all PASS, the demo frame `build/snake-frame.ppm`).
  - `src/apps/snake/snake_app.c` — the camera glue code [HYP]; **both files compile
    cleanly for ARM Cortex-A15 Thumb** and on the host (src_check 19/19).
  - Theory and the tiers D1–D5: [`docs/LOADER-AND-APPS-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/LOADER-AND-APPS-RU.md).
- **Documents for the future AI/sessions:**
  - [`docs/AI-NAVIGATION-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/AI-NAVIGATION-RU.md) — how to find one's way in the 47k tree (INDEX.csv,
    verified.json, _MODULE.md, callgraph, the evidence classes, the document map).
  - [`docs/GAPS-AND-IMPROVEMENT-PLAN-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/GAPS-AND-IMPROVEMENT-PLAN-RU.md) — the gaps (G1–G7) + the maximal plan
    (tiers A–D with acceptance criteria).
  - [`docs/EMU-EXPERIMENTS-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/EMU-EXPERIMENTS-RU.md) — the emulator runs and the addresses for further
    reconstruction (loader, buttons, screen, open gate), experiments E-01…E-03, C-next.

## Update 2026-11-08 (night 2): Stages 1/3/4 of the "Recreate and improve" plan

- **Stage 1 — the service layer v2 — DONE: K1–K13 13/13 PASS** (+ selftest
  19/19, verify ALL PASS): K9 cre_mbx (the first use of mailbox.c), K10
  snd_mbx, K11 the imp protocol acquire→READY, K12 the full cycle → DONE, K13
  the full IRQ round SGI5→GICD_SGIR→irq_entry→inthdr_startup→C-ISR→flag.
  kernel_main.c: imp_server_task = the first service task on rcv_mbx (like
  the stock event tasks). NEW wrappers: cre/snd/rcv_mbx, def_int.
- **PORT BUG FIX (the 4th root one)**: vectors.S irq_entry `ldr lr,[ip],#4`
  — the post-increment moved ip to slot+4 → inthdr_startup got dintno+1
  → hll_inthdr[N+1]=NULL → blx into nowhere. The stock has the writeback ON the slot.
  The timer did not catch the bug (the raw handler does not read the ip argument).
- **[docs/TASK-ATLAS.md](task-atlas.md)**: all 34 stock tasks (19 with names from the registry
  FUN_101730f4: PTPIP/DisSvD00/GuiAfEv1/WDC*/IPUDREV1/AM926EF/FILSVEV3...)
  + 35 IRQ registrations. Semantic hypotheses per module.
- **Stage 3.5 — the diff registry of 2692 cases PASS**: t1/t2_select (90+90)
  byte-for-byte. DISCOVERY: the **mode filter 0x10100ecc (TBB)** before the entry
  selection — area 2/7/0xb/0xd/0xe/0x10 → ALWAYS mode 0; area 0/3/0xf: 4→1;
  area 4/5/6/8/9/0xa/0xc: 2→0. firmware/src/lib/stage_select.c (the 15th src
  file). Important for P4: if the playback path goes through the "zero" areas —
  the selection of entry[0] is guaranteed by the filter. P4-TABLE-MAP extended.
- **Stage 4.1 — tools/paths.py**: a single EMU path entry point (env Z50_EMU_ROOT),
  9 tools moved off hardcoding, the import resistant to python -I.
- **Stage 2 — the A2 specification ready** (the S112 doc of the emulator): the producer =
  a guest call of the bridge 0x101b4038 (→ the completion setter 0x10193908 with the tag
  0x42E0nnn) on a kick of point 0x102b02ee; the criterion — mode2ack brings
  StartLV to an honest return. The implementation = lv_step46 in the emulator repo
  (the next unit). The model already has samples: the SYSTEM-peer (family 1),
  image-control (family 10 = the SDES class, length 151) behind the env gates
  Z50_EXMCU_TEST_DEVICE/IMAGE_CONTROL_TEST.
- Regressions: verify.cmd ALL PASS, v2 K1–K13 PASS, diff-funcs 2692 PASS.

## Update 2026-11-08 (evening): svc journal v2 + honest cc-check growth

- **The svc#6 journal v2** (tools/qemu_svc_journal_v2.py): 12/12 wrappers
  recognized, the call sequence exactly per the K1–K8 logic:
  `get_tid → cre_flg → cre_tsk → sta_tsk → wai_flg(block) → get_tid(worker)
  → set_flg → get_tim → dly_tsk → ext_tsk → get_tim → ref_tsk`. The stock
  journal (40,761 hits) now has a pair for comparison. Pitfall:
  gdbstub re-trap requires an 's' step-over after EVERY stop, in the journal too.
- **Honest cc-check growth: strict 45.0 → 52.2%, relaxed 65.6 → 74.4%**:
  1. tools/proto_sync_defs.py — synchronization of the prototypes with the DEFINITIONS
     (the correct consensus: the prototype↔definition pair must be
     compatible; 2,228 prototypes lagged behind the definitions updated by the
     decompiler — mostly void thunks). Voting BY CALLS
     (proto_consensus) is NOT applicable — it breaks the pair (strict fell to 40).
  2. FIX cc_check.check_one: the prepare_text fixes (the ._N_M_ subfields, the dummy
     labels) were NOT applied at all — the stub included the source from disk instead
     of writing the prepared text. It worked purely by chance (the data_decls
     injection was separate). Now — the text directly.
- **[MESSAGES.md](messages.md)**: 429 rows marked ([SEND] 427 + [CAM] anchors), 59 honestly
  marked "dark zone: FUN_… outside the decompiled code" (all — functions from
  the non-decompiled areas, 0 callers).
- **The P4 tools ready for a camera session**: tools/patch_p4_playback.py
  (the official Edit+SHA-256+CRC16 engine, a dry run shows the area tables),
  tools/p4_value_validator.py (9 live entries / 5 gate-dead;
  **there are NO null-words in the valid T1 entries** → the stub is a separate reset
  of the player → priority to candidate B (selector/path), A — only if the trace
  shows an entry with null).
- Regressions: verify.cmd ALL PASS, QEMU v2 PASS (both), src_check 14/14.

## Update 2026-11-08: **Ya2 CLOSED — the T-Kernel 2.0 kernel works in full**

- **selftest 19/19 PASS + the OS tests K1–K8 8/8 PASS** in QEMU
  (EG-RECON-V2.BIN, the checkpoint is reached, elapsed 2.7 s) +
  the v1 regression `VERIFY: ALL PASS`. The official kernel built from the sources
  creates tasks, flags, waits/wakes on the timer tick via the standard svc#6.
- **Three root bugs found by the step trace of QEMU**
  (tools/qemu_kernel_trace.py / qemu_kernel_step2.py — new):
  1. **The tk_* wrappers lost lr**: svc (by machine) clobbers lr_svc, and call_entry
     on return leaves lr=l_retsvc (mov lr,pc) → the wrapper's `bx lr` jumped
     BACK into the kernel → re-walking the return path over a consumed frame →
     r9=0 → abort `str r2,[r9,#220]`. The stock EG wrappers with the same frame
     work because the stock tasks live in a contract where the kernel saves lr.
     FIX: `push {r4,lr}; add r4,sp,#8; …; pop {r4,pc}`
     (firmware/image/tk_wrappers.S) — the r4 contract (the base of the stack arguments)
     preserved.
  2. **GIC EOI + one-shot CNTP**: (a) vectors.S read IAR destructively,
     and end_of_hw_timer_interrupt read IAR AGAIN (spurious 1023, PPI29 not
     deactivated) → fix: vectors.S stashes INTID in gic_ack_id, EOI takes
     it from there; (b) the CNTP TVAL mode is ONE-SHOT — after firing ISTATUS
     stays set → interrupt storm (the CPU spun on ldrex in IRQ) → fix:
     re-arming write_cntp_tval in end_of_hw_timer_interrupt.
  3. **Return from a task**: setup_context did not initialize the frame's lr_svc —
     a worker_task that returned from the start function jumped via a garbage lr →
     pc=0. A double FIX: worker_task calls tk_ext_tsk() explicitly + setup_context
     sets ssp->lr_svc = tk_ext_tsk (protection for any task).
- Other fixes of the session: swp→ldrex/strex in TK_RET_INT_FIQ and TEXHDR_ENTRY
  (asm_depend.h; the third and fourth replacements — both SWP removed), kr→
  kernel_results (VERIFY_SYMS now sees the real 0xc18022xx),
  EIT_DABORT → z50_dabort_park (vectors.S) writes dabort_info {DFAR, DFSR,
  lr_abt} — the aborts are no longer silent.
- Tools: qemu_kernel_trace.py (a bp trace of the first svc window),
  qemu_kernel_step2.py (a step-by-step run from a given point),
  qemu_kernel_diag.py (catching dabort_park/the timer/the checkpoint).
- **P4 (statics, no camera) — docs/P4-TABLE-MAP-RU.md**: the tables
  0x1136e4dc/0x1136e564 = the area descriptors {base, count} (not entries!);
  all 9 sites of 0x0E900000 are DATA (the tail words of the T1/T2 area entries
  and of the 0x11dc templates); the mechanics: entry into playback fills the
  resizer block with a stub, the valid configuration is not applied
  (mode≥count → t1/t2_select → 0 → the gate is closed). Patch candidates
  A (editing the 1920 entry) / B (editing the selector) — to be chosen by a
  runtime trace of msg->pad0[] from the camera (the final stage).
- **Phase 3**: [docs/MESSAGES.md](messages.md) — 427/489 messages marked [SEND]
  (the domain by the callgraph modules; the [CAM] anchors preserved; 59 without
  a module) — tools/msg_autoname.py. tools/proto_consensus.py — a map of the 6,676
  arity mismatches of Ghidra; CONCLUSION: voting by calls is NOT applicable to strict
  (the definitions are fixed — conflicting types; strict fell 45→40,
  rolled back) — the arity mismatch is a Ghidra artifact, the honest metric
  of progress = relaxed (65.6%). P1: pinning the base of 0x11dc statically is
  impossible (0 xref literals, the top-reader FUN_1018067c is a comparator, not
  a reader): diffexec is needed (postponed) or a camera trace.
- cc-check strict 45.0% / relaxed 65.6% (unchanged).

Update 2026-11-07 night, Phase 1 of the plan "T-Kernel 2.0 from sources → EG-RECON v2":
- **THE MAIN DISCOVERY**: svc#6 with code 0x80NNAA00 is a **standard T-Kernel 2.0
  mechanism** (`SWI_SVC=6` in include/tk/sysdepend/*/sysdef_depend.h; the call_entry
  handler in em1d/cpu_support.S: a negative code → _svctbl[fn], the argc byte → a
  copy of the 5+ arguments from [r4]). The ABI of the Nikon stock = the native ABI
  of the official kernel → the kernel builds from the official sources WITHOUT
  reworking the wrappers.
- **The kernel builds and boots**: EG-RECON-V2.BIN = **84,320 bytes of code**
  (the official sources kernel/tkernel/src + our z50a15 port; versus 3108 in v1).
  Bring-up progress (each step proven in QEMU): boot ✓ → VBAR/vectors ✓ →
  cpu_init ✓ → tkdev_init (GIC-400 @0x2c001000/0x2c002000) ✓ → the SYSCONF parser ✓ →
  all modules init ✓ → the first dispatch ✓ → the main task starts ✓ → **the first
  svc#6 from a task works ✓** → the current failure: the return from call_entry
  (abort on str svc_ssp→TCB) — one step away from a fully working OS.
- **The z50a15 port** (in third_party/tkernel_2, T-License, the derivatives marked):
  include/tk+sys/sysdepend/z50a15 (machine/memory/SCArea@0xc3700000),
  cpu/{vectors.S — VBAR+GIC IAR, cpu_init.c — SCTLR A15, cpu_support.S — swp→ldrex},
  device/{GIC, the CNTP timer PPI 29 @48 MHz, UART 0x2c090000}, SYSCONF/DEVCONF.
- **New tools**: tools/build_kernel_image.py (the v2 build without make/perl,
  gnu89 for the kernel + gnu11 for ours, -mno-unaligned-access — Cortex-A15
  requires it under U semantics), tools/qemu_kernel_evidence.py (the v2 boot + reading
  recon_results + kernel_results, a step-over for gdbstub re-trap),
  tools/gen_kernel_conf.py (SYSCONF→C, a replacement of the perl generator),
  tools/gen_tk_offsets.py (**offset.h from offsetof(TCB,…) of the current configuration** —
  the em1d offsets do not fit, the layout depends on SYSCONF).
- **Bring-up pitfalls (for the next sessions)**: (1) the inverted data-copy/bss-zero
  loops in start_v2.S — the data did not land in RAM;
  (2) TMaxPorId/ResId/SsyId=0 break the unconditional InitModule → at least 1;
  (3) unaligned strh in TCB → abort → -mno-unaligned-access;
  (4) the em1d offset.h ≠ our TCB layout → always generate;
  (5) `TEF_EM1D 1` left in a copy of machine_depend.h → a conflict of the header
  branches;
  (6) GDB re-trap on a breakpoint after 'c' — an 's' step-over is needed;
  (7) GICD_IPRIORITYR — the banking alignment (intid/4*4).
- The v1 regression is green: selftest PASS, diff-funcs 2512/2512 PASS, QEMU PASS,
  check_tree 47,065/0, src_check 14/14.
- Next: (a) finish the return from call_entry (diagnosing the abort address via
  Z1@dabort_entry + lr_abt), (b) the OS tests of kernel_main (K1–K8), (c) the camera
  phase P4 (the playback profile), (d) Phase 3 auto-naming.

Update 2026-11-07, a continuation of Stages 3/5 (the sensor, P1, the svc#6 journal):
- **sensor_request_type_build 2160/2160 byte-for-byte** against 0x1011e0cc:
  the map of the classes 0..8 → request types 0..11 (the msg[3] slot is not read;
  the 6-arg call — the stack convention added to verify_recon.call()).
  The diff registry in total: **2512 cases** (imp_tiles 64 + stage_dims 288 + sensor 2160).
- **P1: the structure of the 0x11dc* rectangle table established**: entries with
  stride 0x40, a u16 header **src 3840×2160 (4K UHD) + 2304**, +0x0a=1,
  then u32 pairs of dst W. 6 entries: **3984** (full open-gate) ×2, **1024**
  (the small preview) ×2, **1920** (the 1080p preview), **290** (a thumbnail?) —
  "entry + preview" pairs per scenario. **CORRELATION [CAM+STATIC]: imp0+0x4c8 at
  4K→3280 recording = 3984 = the dst W of the full template.** Raw xrefs to the
  entries are 0 — the access is by base+index (to pin the base — candidates are the
  0x11dc0042 family, the top-reader 0x101806xx). In [WRITERS-MAP.md](writers-map.md).
- **Stage 5: the svc#6 journal works** (`tools/qemu_svc_journal.py`): all
  the tk_* wrappers are ARM with the push/add/push layout, `ldr ip,[pc,#0xc]`,
  `svc #6` at +0x10; GDB-RSP breakpoints on the svc sites, a log of the code+arguments.
  The first run: **40,761 hits / 40 s** (one hot site of the boot loop,
  r0=0, r1=0xc29b7fd8). **FINDING: the family-match name tk_del_por for
  0x10036000 is REFUTED** (a hot loop of the boot, argc=2 vs the official 1, the caller
  int_register_helper) → renamed to the neutral tk_svc_0x80430200;
  family-match of the tk_* names — be careful, cross-check against the journals.
- The tools are E:-independent: import_ghidra.py/build_symbols.py take
  the local typed export (fallback E:).
- Regression: check_tree **47,065/0**, src_check **14/14**, selftest PASS,
  QEMU PASS, cc-check strict 45.0% / relaxed 65.6%.

Update 2026-11-07, the typed re-export COMPLETED (the full cycle on C:):
- **57/57 tk_* signatures applied BEFORE the decompilation** (the official ABI from
  the tron-forum syscall.h): kernel/syscalls in the tree reads
  `int tk_cre_tsk(T_CTSK * pk_ctsk)`, `int tk_wai_flg(int flgid, uint waiptn,
  uint wfmode, uint * p_flgptn, int tmout)`; **2692 names** in the bodies.
- **Structures**: 5 address-based ones (Z50BufferPoolEntry MOVED to the correct
  table 0x1136a958) + Z50SensorModeRecord (0x50: h@0x18/w@0x38 [CAM blob])
  as a definition. **functions: 47,065** (+13 from the signatures), missing src: 0.
- Ghidra 12.2 APIs fixed (the local scripts tools/ghidra-server/, a control
  javac compilation before each run): FunctionDefinitionDataType(String),
  ParameterDefinitionImpl(String,DataType,Program,SourceType),
  Function.FunctionUpdateType (nested!), setReturnType+replaceParameters.
- **The new export → the whole chain on it**: callgraph 191,726 edges (96.7%,
  49,179/50,880), MESSAGES/BOOT-SEQUENCE regenerated, data_decls 48,336,
  `firmware/include/tk_defs.h` (16 T-Kernel forward types, generated by
  gen_type_seed.py, included in all_protos.h).
- **The libc overrides** (import_ghidra KNOWN_SIGS + a patch of the protos):
  memcpy 0x10172fb4 / memcpy_arm 0x1017306c — 3 arguments (the decompiler
  attributed a garbage r4), bzero/malloc/free.
- **cc-check on the new tree: strict 47.4% / relaxed 65.6%** (was 49.8/73.0
  on the old one). The drop is the PRICE of the honest ABIs: the official return types
  (ER=int, void) are stricter than the old def_sig; "invalid use of void"
  (~111/400) — the wrappers actually return r0 (the svc error code), formally void per
  T-Kernel. Not an artifact of the tree but the pickiness of the metric.
- Regression: selftest 19/19, mem-diff 62/62, diff-funcs **352/352**
  (imp_tiles 64 + stage_dims_prepare 288), QEMU PASS, check_tree **47,065/0**,
  src_check 13/13.
- Incident: the E: drive detached → Ghidra 12.2+JDK 25 reinstalled on C:
  (%USERPROFILE%/.toolchain/reverse), reexport_typed.py/repair_callgraph.py
  take the local export/toolchain with a fallback to E:. REA CLI (morluto/rea,
  an MCP wrapper over ready-made Ghidra/IDA) tried out — v6.8.0 works
  (Node 24.14 is below the declared minimum, but it starts); it is not in the
  critical path — our full decompiled code and the diff harness are already local.

Update 2026-11-07, Stage 3 (curated mechanics, Unicorn diffs):
- **stage_dims_prepare 288/288 byte-for-byte** against the original 0x100cb018
  (the two-mode cc-check registry diff-funcs generalized: imp_tiles 64/64 + dims 288;
  352 cases in total). NB: the EG-RECON build is ARM, the originals are Thumb (the ISA
  flags are separate in the registry).
- **firmware/src +2 files (src_check 12/12)**:
  - `drivers/resizer_stage.c` — the dispatcher of stage 0x100c9254: the gate
    T1[+8]==T2[+0x6e], the T1/T2 selection by the area descriptors {limit, base},
    the stubs 0x100e3f36/44, enable 0x20069f00 (bits 0/4); mux_box_setter
    0x102c237c (ctx+0x4a0..4ac, validation n≤0x40/n2≤0x10);
  - `services/imp_job.c` — the IMP task protocol: acquire 0x100e211a /
    run 0x100e1718 / wait 0x100e1512; the messages **0x42180810 acquire /
    0x42180804 start / 0x42180803 done / 0x42180806 abort / 0x4218080b fatal**
    [STATIC] (2 new ids in verified.json); the flag objects 0xc1d8811c/0xc1d88288,
    the masks 0xc0/0x110/0x120, the bits 0x01/0x10 normal / 0x80 error / 0x100
    idle-ack; **the status dispatcher 0x101165e0 fully uncovered**: the
    FUN_10116eca mask → the RAM handler table 0xc1806690..b8
    (bits 0/1/2|3/4/5/6/7/9/10/11/28) — the mechanism of the "invisible" indirect calls.
- Regression: selftest 19/19, mem-diff 62/62, diff-funcs 352/352, QEMU PASS.
- Environment: the E: drive detached → Ghidra 12.2 + JDK 25 reinstalled on C:
  (.toolchain/reverse), the Ghidra scripts restored locally
  (tools/ghidra-server/: Z50TypeSeed with the Ghidra 12.2 API fixes —
  FunctionDefinitionDataType(name), ParameterDefinitionImpl(name,type,comment);
  Z50FullExport rewritten, the format compatible with import_ghidra.py);
  reexport_typed.py: toolchain()/script_dir() with a fallback, an import-done
  marker (the 616 s analysis preserved, the seed applied in -process).

Update 2026-11-07, Stages 1–2 of the "Understand and resume" plan (the call map + data):
- **THE CALL MAP IS READY**: `tools/repair_callgraph.py` → `build/callgraph.json`:
  **191,725 edges** over 50,866 functions (Ghidra 47,052 ∪ the atlas 41,394), coverage
  **96.7%**. The confidence classes: static 241,569 bl/blx + 11,986 tail-b.w,
  **fp 2,800** (a function address taken as data — indirect call candidates),
  irq/runtime — facts. A data-driven breakthrough: **int_register_helper 0x101aeea6
  (INTID, dispatcher)** — 35 interrupt registrations (IRQ 49–64, 101, 110, 114,
  132/133, 186–191, 227/228, 230/233/236, 247/248); **task_create_helper
  0x10172c6a** — 34 tasks with entry resolution (&LAB_xxx). Documents:
  [`docs/BOOT-SEQUENCE.md`](boot-sequence.md) (tasks+IRQ), [`docs/MESSAGES.md`](messages.md) (489 ids 0x41xxxxxx
  with sender/waiter candidates). tk-names: **57/61** wrappers
  (family-matching by code>>16 — in Nikon the low field diverges from the official spec).
- **INTEGRATION INTO THE TREE**: 99 `_MODULE.md` files got a "Calls (callgraph)"
  section (who calls/is called, with the confidence class); `INDEX.csv` +the
  callers/callees_resolved columns; `apply_callgraph.py` is invoked from import_ghidra.py.
- **CC-CHECK: 30% → strict 49.8% / relaxed 73.0%** (a sample of 500, seed 42):
  - `tools/gen_data_protos.py`: **48,342 extern data declarations** (word 27,575,
    _DAT_ aliases 19,083, arrays 971, typedef casts 713); a per-file injection into
    cc_check via `build/data_decls.json` (the main/cast/object variants);
  - cc_check is now TWO-MODE: strict = the prototypes as they are; relaxed = the same
    prototypes with `()` (the return type preserved) — a divergence of 23.2% of files =
    a mismatch of the decompiler argument count (an artifact, not a defect of the files);
  - fixed in a COPY of the text (the tree is not touched): the sub-fields `local._0_2_`,
    `&LAB_x` → `(void*)&&LAB_x`, the labels without a definition → dummy objects,
    the thunk prototypes → unprototyped (1,735 of them).
- Regression: `check_tree` 47,052/0 after all the tree patches.

Update 2026-11-07, camera session S108 (live USB, the build confirmed by the ROM windows):
- **THE SENSOR BLOB CAPTURED IN FULL [CAM]** (without a NOR dump and new firmware!):
  24 mode entries (a validation of 11/13 against [CAM S22]; findings: the real modes —
  the odd entries, the even ones — stubs; 22/23: the height 124 ✓, the width outside
  the entry) + **all 8 blob2 blocks** (LE16 595–611 = [CAM S46]; req6≡req7). Artifacts:
  emulator/hardware-evidence/camera/s112-sensor-blob/ (+ANALYSIS-RU.md).
  → The reconstruction of the sensor programming is complete: the QEMU model T2 can
  load the real modes and calibrations — the main missing block of Ya4 is closed.
- **P1: the imp-deep captured** (idle + DURING a remote 4K recording; a USB recording
  by the button is not needed — 0x920A/0x920B): a diff of 83 (imp0) / 181
  (imp1 — dual active); confirmed [CAM]: stride 6000, the slots 0x82800000, 2268 rows,
  out 3446/5600, the tiles 736/736/720; the deep zone +0x400..7ff: the output
  rectangles +0x400/0x40c (the S88 mechanics), the buffer pairs 0xf2../0xf3.. —
  raw material for finding the final scaler (a cross-check with the 0x11dc*
  templates). Report: s112-imp-deep-diff.json.
- **P4: the mechanics of the bug found [CAM]**: the gate is OPEN in playback; when
  playing back a wide clip ALL the resizer registers = 0xE900000 (the stopper
  signature S43), the IMPs are switched off → the display shows the buffer garbage
  (green/purple [HYP]). The player pushes the 3280 frame through the preview path.
  Report: s112-p4-playback-probe.json.
- Infrastructure: z50_debug.py + the imp-deep profile + a full calibration;
  the recovery scenario after the FEE0 hangs (post_hang + retry) — worked out.

Update 2026-11-07, Phase 2 (the Ghidra typing):
- **The local typed re-export done**: Ghidra 12.2 + JDK 25
  (E:/new/.toolchain/reverse), the tools/reexport_typed.py pipeline
  (Z50FullSeed: scatter-RAM + 31,327 entries → Z50TypeSeed: **2688 function names
  + 35 data + 5 structures** → analysis → the decompilation of 47,052);
  the tree rebuilt from build/ghidra-typed/out4/export (--export-dir).
- The result in the tree: the calls read by the real names (tk_chg_pri,
  imp_run, sensor_*, ...), the kernel/syscalls module labeled with the official
  T-Kernel names. Files: firmware/auto/**/10036444_tk_sta_tsk.c and the like.
- **cc-check: 30.0%** (a base of 29.0%). An honest analysis: the names do not affect
  the compilation (FUN_xxx is a valid identifier); the main blocker is the absence
  of the data DECLARATIONS: DAT_xxx in the bodies is declared nowhere. The next lever
  (fixed): tools/gen_data_protos.py — a generator of extern declarations for all the
  referenced DAT_/UNK_ from the existing export (a scalar/array by the usage pattern)
  + inclusion into the cc_check stub; then — the typing of the data xrefs of the atlas
  (127k literals) in Z50TypeSeed BEFORE the analysis.
- The pipeline lessons (for reproducibility): the Ghidra scripts — absolute paths
  and Gson (a regex over json is unreliable); suppress the ContextChangeException
  when changing TMode on already analyzed code; Z50FullExport requires TWO arguments
  (work, threads) and writes to work/export; Ghidra returns 0 on a script error —
  watch the log.

Update 2026-11-07 (the "gap map and the path to full firmware" session):
- **The verified labels: 168 → 322** (+128 from the emulator atlas.json, +27 kernel
  names tk_* per the official T-Kernel 2.0 spec `tkfncd.h` — 32/61 svc wrappers matched);
- **The curated layer: 10 files, 10/10 compile**; the diff equivalence with
  the original: memcpy 31/31, bzero↔memset 31/31, **imp_tiles_compute 64/64**
  (incl. the finding: the original writes only the low byte of out[4]);
- **The image selftest: 19/19** (the tile examples 4000/3446/1866 [CAM S88] added);
- **resizer_gen**: the T2 laws confirmed on the 39/39 extracted entries (0 violations,
  15 extraction gaps); a generator of skeletons of new steps [SYNTH];
- **The completeness roadmap**: [docs/ROADMAP-FULL-FIRMWARE.md](roadmap-full-firmware.md) (the tiers Ya1–Ya4);
- **The camera scenarios and the build specs**: docs/CAMERA-PLAYBOOK-RU.md,
  [docs/CAMERA-BUILD-SPECS.md](camera-build-specs.md) (the FEE7 NOR dump, P1, P7, P4, SVC);
- **The typing infrastructure**: tools/gen_type_seed.py + E:/new/tools/ghidra-server/
  Z50TypeSeed.java + tools/reexport_typed.py (Ghidra 12.2 + JDK 25 in
  E:/new/.toolchain/reverse) — a re-export with types/names before the analysis.

Date: 2026-11-06. Data source: the Ghidra export `E:/new/reports/ghidra-full/export`
(47,052 functions), the map of the verified blueprint labels S0–S111, the RTTI names,
`tkernel-svc-wrappers.json`, `open-gate-symbols.json`.

## What was done

0. **PROOF OF WORKING (2026-11-06):** the image `build/EG-RECON.BIN`,
   built only from the sources (ARM GCC 15.2.1, not a byte of stock), was executed
   by the native QEMU model of the Nikon project: checkpoint_reached=true, the
   self-tests **16/16 PASS** (a GDB-RSP reading of recon_results); the differential
   equivalence of memcpy/bzero with the original EG — **62/62 PASS** (Unicorn).
   Details: [docs/PROOF-OF-WORKING.md](proof-of-working.md); an analysis of the omissions: [docs/GAPS-AND-ANSWERS.md](gaps-and-answers.md).

1. **The symbol map** (`symbols/symbols.json`, 2,647 entries):
   - 225 verified addresses (the blueprint: the kernel, libc, the cache, the sensor,
     TG/RAW, the resizer, IMP, the encoder, the muxer, PTP, the capture FSM, the
     display, the geometry);
   - 2,372 RTTI names (the UEFI/service classes: `CaptureStateControlService`,
     `SettingDataService`, `NetworkApplicationService`, `SdDriver`,
     `IpcuDriver`, `I2cDriver`, `wlanapi`, `wfa`, …);
   - 50 T-Kernel svc wrappers by the service codes;
   - 22 RAM objects, 36 registers, 13 messages.

2. **The tree** (`firmware/auto/`): all 47,052 functions laid out into 125 modules;
   end-to-end renames of FUN_/DAT_/PTR_ by the symbol map; a header on each
   file: address, size, module, name, evidence, signature, callers/callees,
   the source path. Index: `firmware/INDEX.csv`. Tables of contents: `_MODULE.md`
   in each module. Prototypes: `firmware/protos/`.

3. **The headers** (`firmware/include/`): the Ghidra types, the MMIO map (GIC, the
   sensor ch8, capture/SDES/TG/RAW, the resizer, the out-channel, IMP0/1, the encoder,
   LUT, the 0x2016 block), the T-Kernel API + T_CTSK/T_CFLG, the messages, the sensor
   modes (request types 0–9, modes 0–23), the resizer tables T1/T2, the buffer pools,
   PTP (94FD/FE/FF, the sub-commands 0x1c), the RAM objects/scratch.

4. **The curated layer** (`firmware/src/`, 9 files, compiles cleanly):
   tk_syscalls, mem, fileapi, sensor_mode, resizer, ptp_debug, movie_rec,
   capture_fsm, boot. Each reconstruction is marked with an evidence class;
   the places where the contract is not restored are explicitly marked [HYP]/TODO.

5. **The checks**:
   - `tools/check_tree.py` — a structural check: 47,052 files, 0 problems;
   - `tools/src_check.py` — the curated modules compile cleanly with gcc (9/9);
   - `tools/cc_check.py` — a compilation sample of the auto tree (see the section below).

6. **The platform**: `firmware/platform/linker.ld` — the target memory map of EG
   (0x10020000, the code regions, data, RAM), `make elf` — an attempt to link the
   curated modules when arm-none-eabi-gcc is present.

### Notes on the prototypes

- The signatures in `functions.jsonl` are unreliable (often the default
  `undefined FUN_x(void)`), so the prototypes for the cc-checks are taken from the
  DEFINITION line in the decompiled code itself (`def_sig`) — they are guaranteed to
  match the bodies.
- The names that clash with the C keywords (example: the RTTI name `default`)
  are renamed to `_default` throughout the text (in the bodies and signatures);
  the replacement is safe: local variables cannot be keywords.
- `thunk_FUN_<target>` (one per call site) get the unique names
  `thunk_<own>_FUN_<target>`; the references in other files point to the canonical
  one (the minimal own address).

### The check results (2026-11-06)

- `tools/check_tree.py`: **47,052 / 47,052 files — 0 structural problems**.
- `tools/src_check.py`: **the curated modules 9/9 compile cleanly** (gcc, -Wall).
- `tools/cc_check.py` (a sample of 300 files, gcc -fsyntax-only, gnu89,
  all the prototypes): **29.0% compile in full**. The rest — two known
  classes of decompilation artifacts:
  1) the untyped `DAT_*`/`UNK_*` references — Ghidra keeps the data types in its
     own DB, not in the C export (cured by exporting the datatypes from Ghidra);
  2) a mismatch of the argument count of a call against the definition — a decompiler
     artifact.
  This is an integrity metric, not "link readiness".

## Honest limitations (do NOT lie to yourself)

- **Rebuilding the image from C is impossible**: the decompiled C does not preserve
  the literal pools, the function order, the alignment, the tail-calls and the data.
  A "full working firmware" today = Path B (the binary base + the patch layer);
  the build scripts are in `emulator/tools/build_*.py`, the base is `z50-eg-stock.bin`
  (sha256 `57e834fa…`).
- **What is not in EG** (and will not appear from Ghidra): the T-Kernel kernel (outside
  EG), the sensor driver blob and the calibrations (NOR), the hardware IP (H.264/ISP/TG —
  the register contracts only), the SPS/VUI templates, NVRAM, early boot.
- **"Dead" code**: Ghidra does not distinguish live code from dead code (example:
  command 0x11 @0x2017f850 — full correct C, but never called).
  Before use, check that it is actually called.
- **Unknown names**: 44,677 functions remained `FUN_*` — this is honest;
  renaming = editing `symbols/verified.json` (+ `make symbols import`).
- **The cc-check of the auto tree** is limited: Ghidra keeps the data types in its
  own DB; in the export the DAT_ symbols are untyped. The compilation check gives an
  estimate of the share of syntactically coherent files, not "link readiness".

## How to continue (the order of work)

1. Names: take from the session reports (reports/server-research, work_match) and
   add to `symbols/verified.json` with an evidence class.
2. Curate one module at a time: read the `_MODULE.md` of the module, move the contract
   into `firmware/src/`, mark [HYP] separately from [CAM]/[QEMU]/[UNI]/[STATIC].
3. For a firmware that is actually modifiable — only via the patch layer (Path B);
   use the curated modules as the specification of the patches.
4. The verification pyramid: a Unicorn block → QEMU natively → photo_safety_probe
   → the camera (the camera owner only).
