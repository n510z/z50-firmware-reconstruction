# evidence/ — verification reports

[Русская версия](README.ru.md)

Frozen run reports of the 2026-11 series: manifests of the EG-RECON images, Unicorn and QEMU
verification, compilation checks of the decompiled tree, ARM926 maps and raw traces. Nothing
here was executed on a physical camera; the reports are committed as they are — including the
failed runs (they are part of the evidence too). The headline numbers are duplicated in the
root README; the code map is [../docs/code-map.md](../docs/code-map.md).

## Image manifests

| File | What it proves | Key numbers | Tag |
|---|---|---|---|
| [`EG-RECON-manifest.json`](EG-RECON-manifest.json) | composition and origin of `EG-RECON.BIN` — built only from sources, no stock bytes used | code 3 440 B; size 31 404 090 B (`0xFF` fill to the EG partition — loader contract); SHA-256 `14c370c6…`; entry `0x10020000`; symbol table; GCC 15.2.1 | [STATIC] |
| [`EG-RECON-V2-manifest.json`](EG-RECON-V2-manifest.json) | composition and origin of `EG-RECON-V2.BIN` — the T-Kernel 2.0 kernel built from sources + our main | code 85 104 B; same padded size 31 404 090 B; SHA-256 `33d9905f…`; symbols `t_kernel_main`, `kernel_results`, `recon_checkpoint` etc. | [STATIC] |

## Unicorn verification

| File | What it proves | Key numbers | Tag |
|---|---|---|---|
| [`recon-verify-selftest.json`](recon-verify-selftest.json) | code built from the reconstructed sources executes and passes the contract self-tests | 19/19 tests; checkpoint `0x1002084c` reached; verdict PASS | [UNI] |
| [`recon-verify-diff.json`](recon-verify-diff.json) | the reconstructed `memcpy`/`memset` are byte-in-byte equivalent to the original EG functions | 62/62 fuzz cases (31+31); 0 mismatches; PASS | [UNI] |
| [`recon-verify-diff-funcs.json`](recon-verify-diff-funcs.json) | 5 pure functions are equivalent to the EG originals | 2692/2692 cases: `imp_tiles_compute` 64, `stage_dims_prepare` 288, `sensor_request_type_build` 2160, `resizer_stage_t1_select` 90, `resizer_stage_t2_select` 90; PASS | [UNI] |

## QEMU runs

| File | What it proves | Key numbers | Tag |
|---|---|---|---|
| [`qemu-evidence/qemu-recon.json`](qemu-evidence/qemu-recon.json) | `EG-RECON.BIN` is loaded and executed by the `nikon-z50-display` model | checkpoint `0x1002084c`; 19/19; 0.875 s; command: `-M nikon-z50-display -smp 2` | [QEMU] |
| [`qemu-evidence/qemu-kernel.json`](qemu-evidence/qemu-kernel.json) | `EG-RECON-V2.BIN`: self-tests plus the stock T-Kernel 2.0 kernel creating and dispatching tasks | self-tests 19/19 (magic `RECO`, `0x5245434f`) + OS tests 13/13 (magic `KRN1`); checkpoint `0x10033c74`; 1.391 s | [QEMU] |
| [`qemu-evidence/diag.json`](qemu-evidence/diag.json) | early diagnostic run of v2 (before the fixes): stopped outside the checkpoint | `OTHER_STOP 0x100321d0` | [QEMU] |
| [`svc-journal-v2.json`](svc-journal-v2.json) | `svc#6` journal of the v2 image: stock kernel calls issued from our code | 12 wrappers / 12 hits: `tk_get_tid`×2, `tk_cre_flg`, `tk_cre_tsk`, `tk_sta_tsk`, `tk_wai_flg`, `tk_set_flg`, `tk_get_tim`×2, `tk_dly_tsk`, `tk_ext_tsk`, `tk_ref_tsk` | [QEMU] |
| `qemu-evidence/*.log` (`devices`, `kernel-boot`, `diag-boot`, `w2`, `w3`, `svc-journal-*`, `dbg`, `exec-trace`) | raw run logs: each prints the SHA-256 of the loaded image; [`dbg.log`](qemu-evidence/dbg.log) — GIC/CPU state at an unmodelled write, [`exec-trace.log`](qemu-evidence/exec-trace.log) — an instruction-block trace | images with SHA-256 `14c370c6…` (v1), `33d9905f…` (v2) and earlier builds | [QEMU] |
| [`qemu-trace/trace.json`](qemu-trace/trace.json) | trace of the v2 kernel svc window at call_entry `0x10031df4` / l_retsvc `0x10031ec8` / fault zone `0x10031ed4` | 12 events before the timeout (honest verdict: TIMEOUT) | [QEMU] |
| [`qemu-trace/step-trace.txt`](qemu-trace/step-trace.txt), [`step-trace.log`](qemu-trace/step-trace.log), [`step2.txt`](qemu-trace/step2.txt), [`step2.log`](qemu-trace/step2.log), [`trace-boot.log`](qemu-trace/trace-boot.log) | step traces (register dumps around l_retsvc `0x10031e84` and bp `0x10031e84`) | the lr-contract fix of the wrappers dated 2026-11-08 | [QEMU] |
| [`e04-report-targets.json`](e04-report-targets.json), [`e04-report-island.json`](e04-report-island.json) | experiment E-04 (2026-11-09): stock static-data islands — runtime bytes match the image, changes after the run are zero | checkpoint `0x100531bc` reached; 4–6 probes/points; `diff_bytes: 0` | [QEMU] |

## Compilation checks of the decompiled tree

| File | What it proves | Key numbers | Tag |
|---|---|---|---|
| [`cc-perfile.summary.json`](cc-perfile.summary.json) | the whole main-CPU decompiled tree compiles with gcc "as is" | 51 615/51 615 files, 100.0 % | [STATIC] |
| [`cc-perfile.json`](cc-perfile.json) | per-file errors of the main tree | empty (no errors — the file is 2 bytes) | [STATIC] |
| [`cc-perfile-arm926.summary.json`](cc-perfile-arm926.summary.json) | the ARM926 tree compiles | 6338/6359, 99.67 %; 6 residual error classes | [STATIC] |
| [`cc-perfile-arm926.json`](cc-perfile-arm926.json) | the list of ARM926 files with errors | 21 files (SdDriver etc.) | [STATIC] |
| [`cc-error-audit.json`](cc-error-audit.json) | audit of the residual errors of the typed sample of the main CPU | ok 474 / bad 26; main classes: undeclared (9) | [STATIC] |
| [`cc-error-audit.run2.json`](cc-error-audit.run2.json) | audit repeat after the fixes | ok 463 / bad 37 | [STATIC] |
| [`cc-error-audit-arm926.json`](cc-error-audit-arm926.json) | audit of the ARM926 tree errors | ok 5709 / bad 650; 21 classes; top: expected expression 219, undeclared 221 | [STATIC] |
| [`cccheck_typed.log`](cccheck_typed.log) | early typed sample (before the prototype fixes) | 400 files: ok 120 (30.0 %) — the progress baseline | [STATIC] |
| [`ccstr-full.log`](ccstr-full.log), [`diff-funcs-run.log`](diff-funcs-run.log), [`verify-stages12.log`](verify-stages12.log) | raw logs of the corresponding runs | — | [STATIC] |
| [`verify.log`](verify.log) | a failed `make` run in MSYS (`make: command not found`) — the reason [`verify.cmd`](../verify.cmd) exists | 2 lines | [STATIC] |

## Ghidra export (the pipeline feedstock)

| File | What it proves | Key numbers | Tag |
|---|---|---|---|
| [`import-typed-final.log`](import-typed-final.log) | the final typed import: export coverage | 47 065 functions written, 125 modules, missing src: 0 | [STATIC] |
| [`reexport-final.log`](reexport-final.log), [`reexport-resume.log`](reexport-resume.log), [`reexport-resume2.log`](reexport-resume2.log), [`reexport-sigs.log`](reexport-sigs.log) | re-export with signatures; the type seed | type_seed 2772 entries (2692 func, 80 data/reg), 57 `tk_*` signatures, 6 structures | [STATIC] |
| [`varargs.tsv`](varargs.tsv) | variadic-function candidates (spill r1–r3) | 29 records | [STATIC] |

## ARM926 maps

| File | What it proves | Key numbers | Tag |
|---|---|---|---|
| [`cam-api.json`](cam-api.json), [`cam-api.md`](cam-api.md) | the names of the 115 `CAM_*` commands of IPCU service 2 (the ARM926 Bluetooth stack) in the stock image; generated by [`tools/arm926/name_cam_api.py`](../tools/arm926/name_cam_api.py) | 115 commands + 190 events; L/T/C signs from test-log strings | [STATIC] |
| [`ipcu-map.json`](ipcu-map.json), [`ipcu-map.md`](ipcu-map.md) | the IPCU service map between the main CPU and ARM926 (calls, handlers, wrappers) | 150 ARM926 command wrappers; generated by `tools/arm926/ipcu_map.py` | [STATIC] |
| [`arm926-source-match.json`](arm926-source-match.json) | ARM926 function names by string matches against open-source trees (iperf 2.0.2, WFA DUT) | 30+ matches; every record carries its own evidence class | [STATIC] |
| [`arm926-callgraph-match.json`](arm926-callgraph-match.json) | names via the call graph of the open-source trees | 6 wfa_dut functions | [STATIC] |
| [`task-atlas-raw.json`](task-atlas-raw.json) | the raw atlas of stock tasks: entries, creators, task names | boot tasks: AM926EF, PTPIP, PTPPOS, PTPSIC etc. | [STATIC] |
| [`arm_entries.txt`](arm_entries.txt) | ARM-mode entry points of the stock image | 196 addresses | [STATIC] |
| [`thumb_svc_entries.txt`](thumb_svc_entries.txt) | svc entry points in Thumb | 33 addresses | [STATIC] |

## Notes

- The tags in the tables are the collection-wide tags (legend in the root
  [README](../README.md)); the JSON records may carry their own local words
  (`evidence: "S"`, `"H"` — static / hypothesis by the map authors).
- The raw logs are the logs of the authors' workspace (including local build-machine paths);
  they are kept unedited as the primary records of the runs.
- The reports `diag.json`, `trace.json` (TIMEOUT), `verify.log` and the early logs are kept
  deliberately: negative results are part of the evidence base too.

## Provenance

workspace: Z:\proshivka\firewere\build (local only) — the JSON verification reports and manifests, series 2026-11-07…2026-11-12
workspace: [`emulator`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) — the nikon-z50-display QEMU runs (qemu-evidence/, qemu-trace/)
