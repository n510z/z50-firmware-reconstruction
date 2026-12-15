# Plan: cc-check strict → 100% (ARM926 and the main CPU)

[Русская версия](compile-100-plan.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\COMPILE-100-PLAN-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/COMPILE-100-PLAN-RU.md), 2026-11-09.


Date: 2026-11-09. The `strict` metric — every file of the tree individually passes
`gcc -fsyntax-only -std=gnu89` with our headers (`all_protos.h` + data declarations
from `build/data_decls*.json`). 100% strict ≠ a buildable firmware and ≠ correct
code: it is "every function is read by the compiler". Correctness is separate items
(stage 4).

## Work progress

**Stage 0 — done (2026-11-09).**
- `cc_check.py`: temporary file in UTF-8 — the full run no longer crashes.
- `tools/cc_perfile.py` — the main metric: the whole tree file by file →
  `build/cc-perfile{-arm926}.json` (errors) and `.summary.json` (totals and classes);
  `--sample N`, `--only <json>` for quick rechecks.
- Precompiled `all_protos.h` (`build/pch/<folder>/all_protos.h.gch`, ~50 MB,
  rebuilt on its own if any `.h` is newer): ×2.7 (300 files of the main tree
  52 → 19 s), the results are the same.

**Stage 1 — done (2026-11-09).** `gen_data_protos.py` (shared rules) +
`cc_check.py` (imports them — the copies no longer diverge):
a) type cast — `cast_names()`; b) `)*DAT_x` — dereference; c) `(*DAT_x)(…)` —
`extern code *DAT_x;`; d) arrays `[1]`; e) `DAT_x_N`, `_FUN_`, `_UNK_`, `_LAB_`, any
`PTR_…<address>`; f) named data from `symbols*.json` (and "functions" outside the
tree, if they are not called).

| tree | before | after stage 1 |
|---|---|---|
| ARM926 (whole tree) | 89.78% (5,709 of 6,359) | **96.15% (6,114)** — +405 files |
| main CPU (whole tree) | 93.4% (sample of 3,000) | **96.90% (36,375 of 37,539)**; after the Ghidra run 3c (+55 functions) — **96.89% (36,425 of 37,594)** |

Arity in both trees — 0 mismatches. The main tree in full — 29 min on 12 threads
(previously > 75 min and a crash).

ARM926 remainder (245): absolute addresses `uRam/iRam/bRam` ~38, stack
`register0x…`/`_uStack…`/`_local_N` ~50, vectors ~20, `switchD_`/`_default` 23,
thunks with `...` 14, types of locals ~25 — stages 2–4.

Main tree remainder (1,169, first error): undeclared (stack `_local_N`,
`uRam…`, vectors etc.) ~420, dereference of `undefined4` ~220, `conversion to
non-scalar` 77, `request for member '_N_M_'` ~117, prototype conflicts 62, assignment
of `undefined3` 37, `aggregate value` 27 — stages 2–4. Report: `build/cc-perfile.json`.

**Stages 2–3 — done (2026-11-10).**

| tree | after stage 1 | after stages 2–3 |
|---|---|---|
| ARM926 | 96.15% (6,114 of 6,359) | **99.67% (6,338 of 6,359)**, 169 s |
| main CPU | 96.89% (36,425 of 37,594) | **100% (37,594 of 37,594)**, 33 min |

Along the way, three import defects were found (`tools/import_ghidra.py`), fixed;
both trees were re-imported:
1. **Stale prototype modules.** `all_protos.h` included all `protos*/` folders, among
   them 53 (main) and 35 (ARM926) modules of past imports: the old prototype of a
   moved/renamed function conflicted with the new one. Now the import moves them into
   `build/stale-protos*/` (does not delete them).
2. **Wrapped definitions.** Ghidra wraps long definitions
   (`void Name\n   (params)`, `undefined4\nName(…\n   )`); the regex did not find them,
   and the prototype was taken from the "raw" DB signature (`undefined __stdcall …`) —
   399 in the main tree, 157 in ARM926, some conflicted with the definition. Now 0 and 1.
3. **Overridden libc signatures** (`void memcpy(undefined4, …)`) became stale after
   Parameter ID and conflicted with the definition
   `void *memcpy(void *, void *, size_t)` — removed.
4. **`*/` in a symbol note** (`SPP_*/IAP_*` of `WdcBtc_SubscribeEvents`) closed the
   file-header comment — now `* /`.

**Stage 2 — prototypes from definitions** (`tools/fix_thunk_protos.py`, called by
the import): a thunk is declared `T thunk_…();`, but in the definition a parameter is
`char`/`short`/`byte`/`float` or `...` — in C this is incompatible. We look at all call
sites: they match the definition in the number of arguments → full prototype (after the
re-import: main 75 of 75, ARM926 14 of 14); otherwise — no prototype (currently 0).
Functions without a definition (DECOMPILE FAILED) — `T f();` instead of `(void)`
from the DB. Ghidra types `wchar16`, `wchar32`, `BADSPACEBASE` — in `ghidra_types.h`.

**Stage 3 — normalization of Ghidra artifacts** (`cc_check.prepare_stage3`, only the
copy for gcc; the tree is not changed):

| rule | before | after |
|---|---|---|
| word at the address of a local/parameter | `_local_58`, `_uStack_44`, `_param_9` | `(*(undefined4 *)&local_58)` |
| absolute address | `uRam0152000c`, `bRamc286ac49`, `pcRam…` | `extern` with a type by prefix |
| register/stack | `register0x00000054`, `stack0xffffffb0` | `static undefined4` |
| vectors and labels | `Reset`, `_IRQ`, `H_PrefetchAbort`, `NotUsed_2`, `SUB_x`, `BYTE_x` | `extern` by usage (`(*X)()` → `code *`) |
| C++ qualification | `switchD_X::switchdataD_Y` | `switchdataD_Y` |
| `<>` in a string label | `s_<NULL>_c1096ff8` | `s__NULL__c1096ff8` |
| cast to an array | `local_20 = (undefined1 [4])0x56;` | `*(undefined4 *)&local_20 = (0x56);` |
| switch on a pointer | `switch(puVar8)`, `case (int *)0x5:` | `switch((int)(puVar8))`, `case 0x5:` |
| repeated label | `_default:` twice | the second one — `_default_dup2:` |
| subfield of an element | `local_4c[0]._2_2_` | `*(undefined2 *)((char *)&local_4c[0] + 2)` |
| function address as a number | `x & FUN_c10538e8` | `x & (uint)FUN_c10538e8` |
| `FUN_x` outside the tree (data of the ARM926 blob at a "function" address) | `FUN_119aaf0c[i]`, `p = FUN_1199ff48;` | a call → `extern code`, otherwise `extern undefined1 FUN_x[];` |
| second label of a function (address + Thumb bit) | `&imp1_running_cb_1`, `&family1_notify_cb_1` | `extern code name_1;`, if `name` is a function of the tree or of the symbol map |
| array assignment | `auVar1 = local_15c;`, `*(undefined1 (*) [4])(p + 400) = local_50;` | `__builtin_memcpy(…)` |
| pointer in the tree, number in the file | `x * _DAT_c20f3ee4` with `extern undefined4 *_DAT_c20f3ee4;` | in this file — `extern undefined4` (not for `PTR_`) |
| labels with a size/format | `BYTE_x`, `WORD_x`, `DWORD_x`, `PNG_10634214` | `extern undefinedN` |
| switch on two lines | `switch(&a +\n (uint)b * 2) {` | `switch((int)(…))` |

Data declarations (`gen_data_protos.py`): word alias `_DAT_x` with a dereference/
index → `undefined4 *` (previously always a scalar: ~230 files of the main tree with
"unary '*'"), a call `(*_DAT_x)()` → `code *`; `_name` for named data; named seed
structures — with their own type (`extern Z50SensorCtx sensor_ctx;`,
`resizer_t1_table[17]`); `PTR_x` → `undefined4 *`; `UNK_x` — a scalar (an array `[1]`
only when there is `UNK_x[i]`).

Check mode `-DRECON_CC_CHECK` (set by `cc_check`, for `.gch` too): 3-byte Ghidra
types (`undefined3`, `uint3`, `int3`) — 32-bit scalars (Ghidra handles them as
integers; with the structure there were ~150 false errors), pointer fields of the seed
structures — `char *` (Ghidra indexes them), `sizeof` checks disabled;
`undefined5`/`undefined7` — 64-bit; T-Kernel types (`T_MSG`, `SYSTIM`, `T_DINT`,
`T_RTSK`…) — a body of 1 byte, like the empty stubs in the Ghidra database
(`T_MSG aTStack_30 [4];`); `PNG_Image` — an incomplete type. Outside the mode the
headers are the previous ones (the sizes are correct). Gaps in the seed structures
up to 0x100 bytes — byte by byte `field_0xN` (Ghidra:
`&buffer_pool_static_table[7].field_0x40`).

ARM926 remainder (21) — type errors of Ghidra itself; text edits cannot honestly fix
them: a pointer local declared as a word (`undefined4 uStack00000038;` and
`uStack00000038[1] = 0`) — 15; indexing a code pointer (`UNRECOVERED_JUMPTABLE[0xd]`,
`pcVar10[param_3]`) — 2; data at the address of a tree function
(`*FUN_c1013430 |= 3`, `FUN_c1087352 * 2`) — 2; `*uStack0000000c` — 1; the label
`_default` as a function (`c1087ec8_default.c`) — 1. That is stage 4 (types in Ghidra).

Main CPU — no remainder. Caveat: 100% strict = "every file is read by gcc with our
headers in check mode", not a buildable firmware and not correct types. In the main
tree Ghidra also did not create some functions (the handlers `imp*_cb`,
`family1_notify_cb`, `hdmi_consumer_1036` — only data references them; `FUN_119…` —
data of the ARM926 blob): the check declares them, and creating them in Ghidra is
stage 4. Arity — 0 in both trees.

## Where we actually were (before stages 0–1)

| tree | files | ok | % | how measured |
|---|---|---|---|---|
| ARM926 | 6,359 | 5,709 | **89.8%** | whole tree, file by file (`build/cc-perfile-arm926.json`) |
| main CPU | 37,539 | — | **93.4% ± 0.5** | sample of 3,000 (`build/cc-perfile.json`) |
| main CPU | — | 474/500 | 94.8% | the old sample of 500 — **overestimated** by ~1.4% |

A full run of the main tree never reached the end before: `cc_check.py` writes the
temporary file in the system encoding (cp1251) and crashes on the first file with
`×` in a comment — after 75 minutes of work. Workaround: `PYTHONUTF8=1`; the fix —
stage 0.

## Causes (by the first error of a file)

Almost every file has a single cause. Important: `cc_check` returns only the first
error — after fixing it the next one may surface, so the gain of each step is measured
by a run, not by subtraction.

**ARM926 — 650 files:**

| files | cause | whose | what to do |
|---|---|---|---|
| 221 | `expected expression before 'DAT_…'` — the call `f(DAT_x)` was taken for a cast `(DAT_x)`, the label is declared as a **type** | our tool | stage 1a — **verified: fixes 202 of 219** |
| 161 | dereference of `undefined4`: `(int)*DAT_x`, `(code *)*DAT_x` — the "deref" rule does not know `)` before `*`; plus locals with a wrong type (`uStack…[i]`, `pcVar[i]`) | tool + Ghidra | 1b; the remainder — stage 4 |
| 113 | thunks to the logger `FUN_c10913e4` with `...` conflict with the prototype; `_FUN_x` (a function address as data) is not declared | tool | stage 2 |
| 41 | other undeclared ones (`PTR_PTR_…`, …) | tool | 1e |
| 35 | absolute addresses as variables (`uRam0152000c`, `iRam…`) | Ghidra | stage 3 |
| 22 | exception vectors (`Reset`, `UndefinedInstruction`, `SupervisorCall`, `NotUsed`) | Ghidra | stage 3 |
| 21 | `switchD_…`/`caseD_…` as variables, double `_default` labels | Ghidra | stage 3/4 |
| 18 | stack artifacts (`register0x54`, `uStack0000…`, `_local_N` out of scope) | Ghidra | stage 3 |
| 16 | signature mismatches (`conflicting types`, `invalid operands`) | both | stage 2/5 |
| 6 | strange string labels (`s____`, `s_remDev_`) | tool | 1e |

**Main CPU — 197 files of the sample of 3,000 (≈ 2,460 in the whole tree):**

| of 197 | cause | what to do |
|---|---|---|
| 43 | the same "cast" error: `f(DAT_x)`, `switch(DAT_x)`, `if (_DAT_x …)` → the label is declared as a type | 1a |
| 30 | a call via a pointer `(*DAT_x)(…)`, but the label is declared as a word | 1c |
| 21 | `&UNK_x + i`, `(&UNK_x)[i]` with `extern undefined1 UNK_x[]` (an unsized array) | 1d |
| ~25 | our data names without declarations: `sensor_ctx`, `sensor_req_ctx`, `buffer_pool_static_table`, `DAT_x_1/_2`, `PTR_LAB_…` | 1f |
| ~23 | dereference of `undefined4`, `aggregate value`, `request for member '_2_2_'` | 1b, stage 4 |
| ~17 | `_local_N`, `uRam…`, `UndefinedInstruction`, `_NotUsed` | stage 3 |
| ~7 | thunk prototype conflicts, `undefined3` | stage 2 |

## Stages

**Stage 0 — an honest and fast metric.**
- `cc_check.py`: temporary file in UTF-8 (currently cp1251 — a full run crashes).
- Per-file report (`cc-perfile*.json`) — into the tools; the main tree metric —
  all files, not the sample of 500.
- Speeding up the full run of the main tree (currently > 75 min): a precompiled
  `all_protos.h` (`.gch`) — each file currently re-parses the header with 37 thousand
  prototypes.

**Stage 1 — data declarations (`gen_data_protos.py`, `cc_check.py`).** Expected:
ARM926 → ~95–96%, main → ~97.5–98%.
- a) a "cast" only if there is no name/keyword before `(` (`f(`, `switch(`,
  `if (`, `while (`, `return (`) and an operand follows after `)` — in both tools;
- b) a "deref" after `)`: `(int)*DAT_x`, `(code *)*DAT_x` → a pointer;
- c) `(*DAT_x)(` → `extern code *DAT_x;`;
- d) unsized arrays → `[1]` (or a scalar if there is no index);
- e) `_FUN_x`, `_UNK_x`, `PTR_PTR_…`, `PTR_LAB_…`, suffixes `_1/_2`, strange `s_…`;
- f) data with names from `symbols/symbols.json` (`sensor_ctx`…) → declarations.

**Stage 2 — prototypes from definitions.** Thunks (`thunk_…`) and variadic functions:
the prototype in `all_protos.h` is built from the definition itself (with `...`),
conflicting ones — without a prototype. ARM926 ~+1.5–2%, main ~+0.3%.

**Stage 3 — normalization of Ghidra artifacts in the copy for gcc (`prepare_text`).**
Only in the check copy, the tree sources are not changed, every rule — in the docs:
exception vectors → external code labels; `uRamXXXXXXXX` → `(*(T *)0xXXXXXXXX)`;
`register0x54`/`uStack…`/`_local_N` out of scope → declarations; `switchD_`/`caseD_`/
a double `_default` → labels. ARM926 ~+1.5%, main ~+0.5%.

**Stage 4 — repeated Ghidra runs (correctness, not only %).**
- ARM926 v9: remove the false noreturn from `0xc1025ca8` (it cuts off the Nikon
  tests) and from `0xc1101324` (memcpy — it cuts off, for example, `IpcuQueue_Put`);
  find the other functions like that (a call without return, after which there is code);
- restoration of switch tables; types of local arrays;
- main CPU — the same search for false noreturns.

**Stage 5 — the tail by hand.** The remaining dozens of files — targeted edits in
`symbols/` (types, signatures) with a note in the docs. After that — 100%.

**Stage 6 — holding the line.** A per-file check of both trees in the regression
(`verify`): any file that stops compiling is a failure.

## Order and expectations

| after stage | ARM926 | main CPU |
|---|---|---|
| now | 89.8% | 93.4% |
| 0 + 1 | ~95–96% | ~97.5–98% |
| 2 | ~97–98% | ~98% |
| 3 | ~98.5–99% | ~98.5–99% |
| 4 + 5 | 100% | 100% |

The expectations for stages 1–3 are an estimate based on the first error of a file;
the exact gain is shown by a run after each step (as for 1a: 202 of 219).
