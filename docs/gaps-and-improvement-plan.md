# GAPS-AND-IMPROVEMENT-PLAN — the gaps of the reconstruction and the maximal plan

[Русская версия](gaps-and-improvement-plan.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\GAPS-AND-IMPROVEMENT-PLAN-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/GAPS-AND-IMPROVEMENT-PLAN-RU.md), 2026-11-09.


Date: 2026-11-09. Basis: a full walk of the [`firewere/`](../README.md) tree (47,065 functions,
19 curated modules, 125 `auto/` modules), of the [`emulator/`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) emulator and of the
source documentation in `%USERPROFILE%/…`. It complements
[GAPS-AND-ANSWERS.md](gaps-and-answers.md) and [ROADMAP-FULL-FIRMWARE.md](roadmap-full-firmware.md),
cancelling nothing in them.

> **Honest frame (unchanged):** a byte-exact rebuild of the EG from C is impossible
> (decompiled code does not keep literal pools, function order, alignment, data).
> "A full working firmware" = path B (a stock base + a patch layer). Everything
> below is either the growth of the provable source-only kernel, or a map/patches
> on top of the stock.

---

## 1. What was done incompletely or wrongly (found in this session)

| # | Gap / defect | Where | Class | What was done now |
|---|---|---|---|---|
| G1 | **Path hardcodes `%USERPROFILE%\Desktop\ori\work\nikon-z50` and `E:/new/…`** in 14 [`tools/`](../tools/) scripts — on this machine the whole `make verify` failed (`FileNotFoundError`, QEMU timeout). | tools/*.py | defect | `tools/paths.py` rewritten to auto-discovery (env → `../emulator` → Desktop → admin); 13 tools moved to `EMU`/`MSYS_BIN`. **verify.cmd ALL PASS restored.** |
| G2 | **The QEMU DLL path pointed hard at an empty junction** `EMU/.toolchain/msys64` → [`qemu_recon_evidence.py`](../tools/qemu_recon_evidence.py) timed out (STATUS_DLL_NOT_FOUND). | tools/qemu_recon_evidence.py:64 | defect | `paths.MSYS_BIN` is taken (the real gcc/DLL). **QEMU boot PASS 0.84 s, 16/16.** |
| G3 | **The external MCU (buttons/dial/switches) was not in the header tree** — although the parsing of family 1 and the id7 decoder have long been in [`emulator/README-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/README-RU.md) and `ori/reports/ghidra-mcu-*`. Without this it is unclear where a key press comes from at all. | include | gap | New [`include/fw/exmcu.h`](../include/fw/exmcu.h): SPI transport, the family table `0x11367d8c` (read from the stock bytes), the button decoder `0x10243f32`, the polling point `0xc29722cc`. |
| G4 | **The display controller / GUI overlay was not described** in [`include/`](../include/), although the QEMU model `nikon-z50-display.c` knows the LCD registers (0x20140000), the overlay format 0x107 and the presentation. Without this there is nowhere to draw. | include | gap | New [`include/hw/hw_map_ext.h`](../include/hw/hw_map_ext.h): LCD/overlay registers, IMP extras, the resizer output channel, SD, MCU-GPIO. |
| G5 | **`file_read` was missing** from the curated [`fileapi.c`](../src/lib/fileapi.c) and from `verified.json` — there was only `file_write` (opcode 9). The loader needs exactly a reader. | src/lib/fileapi.c | gap | Candidate found: `0x102924ca` (opcode 8, dispatcher `0x10292360`) — marked `[ГИПОТЕЗА, E-03]` in [`app_api.h`](../include/fw/app_api.h); a run in QEMU/on the camera is needed. |
| G6 | **cc-check of the auto tree 52% strict** (the rest — untyped `DAT_*`). Not a defect but a known ceiling without the Ghidra type export. | firmware/auto | gap | The plan in §3 (re-export of types). |
| G7 | **44,677 functions remain `FUN_*`** (the name is not established). | firmware/auto | honest | The plan in §3 (callgraph clustering + signatures). |

Regressions after the fixes: `verify.cmd` ALL PASS (selftest 19/19, mem-diff,
diff-funcs **2692/2692**, QEMU 16/16), `src_check` **19/19** (including 2 new
snake files), `test_snake_host.py` all checks PASS.

---

## 2. What is NOT reconstructed (fundamental gaps; the map is in ROADMAP §1)

A brief repeat, so that the AI sees the boundaries in one place:

1. **The T-Kernel kernel** — outside the EG; in the tree only 61 `svc #6`
   wrappers. A separate source-only kernel was built (EG-RECON-V2, Я2 closed),
   but it is NOT the stock kernel.
2. **The sensor driver blob and calibrations** — in NOR
   (`[0xc18faf34+0x14]+0x8d0`), not in the EG. Captured from the camera over
   USB (S112), but they are not part of the image itself.
3. **Hardware IP** (H.264, ISP/IMP, TG, the encoder) — "code" = register
   contracts; the pixel transformations are models/assumptions.
4. **Early SoC boot** — outside the EG.
5. **Ghidra data types** — in the Ghidra DB, not in the C export (hence
   cc-check 52%).

---

## 3. The maximal improvement plan (in tiers, with acceptance criteria)

### Tier A — hygiene and provability (fast, without the camera)
- **A1 ✅ paths**: `paths.py` auto-discovery; verify restored.
  *Criterion: verify.cmd ALL PASS* — done.
- **A2 ✅ MCU/display in the tree**: `fw/exmcu.h`, `hw/hw_map_ext.h`.
  *Criterion: src_check compiles the consumers* — done (snake_app).
- **A3 check the patched tools**: run
  `build_symbols`/`repair_callgraph`/`merge_atlas_symbols` on the new paths
  (currently only the verify chain and src_check are verified).
  *Criterion: `make symbols import check` without hardcode errors.*
- **A4 finalize `file_read`**: run `0x102924ca` in Unicorn (like `imp_tiles`),
  check the ABI (h,buf,len,&n ↔ opcode 8). *Criterion: the reader diff-case
  PASS → move into `verified.json` and `fileapi.c`.*

### Tier B — the growth of source-only (without the camera)
- **B1 typed re-export**: `reexport_typed.py` + `Z50TypeSeed.java` — dump the
  Ghidra `DataTypeManager`, type the `DAT_*`. *Criterion: cc-check strict
  52% → >65%.*
- **B2 auto-naming by callgraph**: 2,800 fp-edges + the name registry
  `0x101730f4` → remove part of the `FUN_*`. *Criterion: −N thousand `FUN_*`,
  every name with a class.*
- **B3 curation by module**: move the contract out of `_MODULE.md` into
  `firmware/src/` + a test in `selftest.c`. Priority: `services/imp`,
  `drivers/videopipe`, `services/muxer`. *Criterion: every new test passes
  QEMU.*

### Tier C — open gate 3:2 (camera; the rules unchanged)
Current state (the memory s122): S120 working (full 3:2, clean player,
stretches), S122 writes 3248 but is not camera-verified, S121-r3 not ready
(a size table of 3840, quoter 3446, photo_safety). The next step from the
memory: a post-IMP scaler via `0x101271f8`/`0x10122ec0`, a live test only on
S105/S106. *Criterion: 3:2 square pixel, 0 grid, 0 right band, a working
player, photo_safety 0 rejected.* Details —
[TZ-S121](https://github.com/n510z/z50-qemu-emulator/blob/main/docs/archive/docs/TZ-S121.md),
the memory `z50-open-gate-s122-facts`.

### Tier D — the loader and user programs (new, plan)
See [LOADER-AND-APPS-RU.md](loader-and-apps.md). Tiers D1–D5: the host core
of Snake (✅ done), the keymap experiment E-01, a mini-loader from appended
code, starting a task, rendering into the overlay. The riskiest item —
capturing the GUI overlay; the safe path — a separate application screen,
without touching the recording/photo path.

### Acceptance rules (unchanged)
The pyramid Unicorn → QEMU → `photo_safety_probe` + `recording_lab`
(0 rejected / 0 errors) → the camera (the owner only). Bitrate ≤160 Mbit/s;
the blocks `0x2016/0x2017/0x202c` are not to be touched on the camera; one
edit per build; the video-mode gate `0x158e`; NVRAM/F001/F02E are forbidden.

---

## 4. Priority (what gives the most at a lower risk)

1. **A3/A4** — finish the hygiene: all tools on the new paths + `file_read`
   proven (needed for D).
2. **B1** — typing: one lever raises cc-check and the readability of the whole
   tree for the AI.
3. **D2 (E-01)** — capture the button keymap over USB: cheap (reading
   `0xc29722cc`), unlocks the whole game branch.
4. **C** — open gate: valuable for the owner, but expensive in blind firmwares;
   only following the pyramid.
