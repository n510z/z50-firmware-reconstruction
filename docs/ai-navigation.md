# AI-NAVIGATION — how to find your way around the 47k tree in minutes, not hours

[Русская версия](ai-navigation.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\AI-NAVIGATION-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/AI-NAVIGATION-RU.md), 2026-11-09.


Date: 2026-11-09. For the AI and a human: the tree `firewere/firmware/auto/` is
**not a linked program** but 51,615 separate functions laid out into 73 modules
(as of 2026-11-12, run3l). Below — how to quickly find what you need in it
without reading everything in a row.

---

## 1. The main idea of the structure

One file = one function. File name: `<addr>_<name>.c`. The address is exactly
the "coordinate" in the image: the offset in the file = `addr − 0x10020000`.
The module (directory) is determined by the address (micro-ranges → prefix →
generic) — see [TREE-MAP.md](tree-map.md).

**Do NOT** try to "link" the whole tree — it does not link (no data types,
literal pools, order). Only `firmware/src/` (curated, 19 files) and the image
`firmware/image/` (EG-RECON) are built. The `auto/` tree is an **indexed base
for reading and search**, like Ghidra, but in the form of files.

**Two processors — two trees (since 2026-11-09):**
- `firmware/auto/` + `protos/` + `INDEX.csv` — the main CPU (Cortex-A,
  T-Kernel), the addresses of the EG image 0x10020000+ and scatter-RAM; 37,539
  functions.
- `firmware/auto-arm926/` + `protos-arm926/` + `INDEX-arm926.csv` — the
  firmware of the second processor ARM926, which the main CPU copies from EG
  0x119ec030 to 0xc1000000 (task 0x102f9874). The addresses are the ARM926
  address space (0xc1xxxxxx), the offset in the EG =
  `addr − 0xc1000000 + 0x119ec030`. The modules are named after driver strings:
  `arm926/drv/*`, `bt/*`, `net/*`, `wlan/*`, `ipcu/*`…; beyond the code
  (0xc110c000+) there is the payload for the Wi-Fi/BT chip BCM43455, not
  included in the tree. Communication with the main CPU — IPCU (ARM926-RU.md
  §8, `build/ipcu-map.md`); the Wi-Fi/BT API `CAM_*` — 115 commands of service
  2 (§8.2, `build/cam-api.md`; on the main CPU — `Arm926Cam_*`).
  See [ARM926-RU.md](arm926.md). Checks: `Z50_TREE=arm926`.

---

## 2. Search entry points (in order of speed)

1. **`firmware/INDEX.csv`** — the whole index in one table:
   `addr,module,file,name,origin,evidence,size,callers,callees,status,signature,callers_resolved,callees_resolved`.
   Filtering by name/module/evidence is the fastest way to find a function.
   Example: `Select-String INDEX.csv -Pattern '102924fa'`.
2. **`symbols/verified.json`** — 349 functions + 22 RAM objects + 36 registers +
   15 messages + 3 PTP opcodes with an EVIDENCE CLASS and a note. This is "what
   we know for sure". If a function is here — it can be trusted (with the class
   as a caveat).
3. **`symbols/symbols.json`** — the merged map (2800+: verified + RTTI + svc
   wrappers).
4. **`<module>/_MODULE.md`** — the module table of contents: the table
   address→name→callers + the section "Calls (callgraph)". Read BEFORE diving
   into the individual files of the module.
5. **`build/callgraph.json`** — 191,725 edges (who calls whom), trust classes
   (static bl/blx, fp-candidates, irq, runtime).
6. **`docs/` maps by topic** (see §4) — if you are looking not for a function
   but for a mechanism.

An accelerator tool on the emulator side: [`emulator/tools/eg_query.py`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/eg_query.py)
(`func|callers|callees|xref|const|str|dis`) over the SQLite atlas
`reports/eg-atlas/` — faster than manual greps over 47k files.

---

## 3. Evidence classes (always check before use)

| Label | Meaning | Can one patch by it |
|---|---|---|
| **[CAM]** | confirmed on the camera | yes |
| **[QEMU]** | executed natively in QEMU | yes, with a caveat |
| **[UNI]** | executed in Unicorn | yes, for a block of code |
| **[STATIC]** | statics (bytes/decompiled code) | a candidate, cross-check |
| **[HYP]/[EMU]** | unverified / only a model | DO NOT present it as working |

Ghidra does not distinguish "dead" code from live code (example `0x2017f850`)
— before an edit, check the callability by the callgraph and the trace.

---

## 4. Map of documents (where to look by task)

| Task | Document |
|---|---|
| Project boundaries, what is impossible | [`README.md`](README.md), [`docs/RECONSTRUCTION-STATUS.md`](reconstruction-status.md) |
| Gaps + improvement plan | [`docs/GAPS-AND-IMPROVEMENT-PLAN-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/GAPS-AND-IMPROVEMENT-PLAN-RU.md) (new), [`docs/ROADMAP-FULL-FIRMWARE.md`](roadmap-full-firmware.md) |
| The address→module map | [`docs/TREE-MAP.md`](tree-map.md) |
| MMIO registers | [`include/hw/hw_map.h`](../include/hw/hw_map.h) + [`hw/hw_map_ext.h`](../include/hw/hw_map_ext.h) (new: LCD/overlay/MCU/IMP) |
| Tasks and interrupts of the stock | [`docs/TASK-ATLAS.md`](task-atlas.md), [`docs/BOOT-SEQUENCE.md`](boot-sequence.md) |
| Messages (0x41/0x42) | [`docs/MESSAGES.md`](messages.md) |
| The T1/T2/resizer writers | [`docs/WRITERS-MAP.md`](writers-map.md), [`docs/PIPELINE-TRACES.md`](pipeline-traces.md) |
| Buttons/MCU/input | [`include/fw/exmcu.h`](../include/fw/exmcu.h) (new) |
| The camera OS: kernel calls, SMP, pitfalls | [`docs/TKERNEL2-MANUAL-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL2-MANUAL-RU.md) (§16 SMP, §18 lessons of the courses), [`docs/TKERNEL-Z50-SVC-MAP-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL-Z50-SVC-MAP-RU.md) |
| **How to write applications: what works, what does not** | [`docs/TKERNEL2-MANUAL-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL2-MANUAL-RU.md) §17, [`emulator/docs/research/APPS-PLATFORM-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/APPS-PLATFORM-RU.md) |
| The TRON Forum library (300 PDFs, what has been read) | `third_party/tron_forum/COVERAGE-2026-11-12.md`, [`README.md`](README.md) there |
| The loader + Snake (the original plan) | [`docs/LOADER-AND-APPS-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/LOADER-AND-APPS-RU.md), [`include/fw/app_api.h`](../include/fw/app_api.h) |
| Emulator experiments + addresses | [`docs/EMU-EXPERIMENTS-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/EMU-EXPERIMENTS-RU.md) (new) |
| open gate 3:2 | [`emulator/docs/TZ-S121-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/TZ-S121-RU.md), the memory `z50-open-gate-s122-facts` |
| The full chronology of builds S0–S122 | [`emulator/docs/AGENTS.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/AGENTS.md) (190 KB — search by `Sxx`) |

---

## 5. Working commands (the environment is already described in EMU-EXPERIMENTS §0)

```powershell
# verification of the whole reconstruction (restored in this session)
$env:Z50_EMU_ROOT='<workspace>\emulator'
$env:Z50_MSYS_BIN='%USERPROFILE%\Desktop\emulator\.toolchain\msys64\mingw64\bin'
python tools\build_image.py          # build EG-RECON from the sources
python tools\verify_recon.py selftest # Unicorn 19/19
python tools\verify_recon.py diff      # memcpy/bzero diff
python tools\verify_recon.py diff-funcs # 2692 cases
python tools\qemu_recon_evidence.py    # QEMU boot 16/16
python tools\src_check.py              # curated modules (19/19)
python tools\test_snake_host.py        # the snake core
python tools\check_tree.py             # the structure of 47k
python tools\stats.py                  # statistics
```

The paths are NO longer hardcoded: `tools/paths.py` finds `../emulator` (or the
env `Z50_EMU_ROOT`) and a working gcc (env `Z50_MSYS_BIN`) on its own. If a
script complains about a path — that is a regression; fix it in `paths.py`,
not in the script.

---

## 6. The rule for future edits of the tree
- A new function name → `symbols/verified.json` (+ a class) →
  `make symbols import` — it will re-lay out the tree and `INDEX.csv`.
- A new curated module → `firmware/src/<module>.c` + a test in
  `firmware/image/selftest.c`, `[HYP]` separately from
  `[CAM/QEMU/UNI/STATIC]`.
- The actually changed firmware — only via the patch layer (path B,
  `emulator/tools/build_*`).

## Provenance

- `<workspace>` — the research workspace [`Z:\proshivka`](https://github.com/n510z/z50-open-gate/blob/main/collection/README.md) (not included in the
  repository).
