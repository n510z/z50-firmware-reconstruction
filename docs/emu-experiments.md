# EMU-EXPERIMENTS — experiments in the emulator and addresses for improving the reconstruction

[Русская версия](emu-experiments.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\EMU-EXPERIMENTS-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/EMU-EXPERIMENTS-RU.md), 2026-11-09.


Date: 2026-11-09. Goal: to collect in one place those emulator runs
(`<workspace>\emulator`) and addresses that directly improve the [`firewere/`](../README.md)
tree — so that the next session (or the AI) does not look for them anew through
the 190-KB `AGENTS.md`. Classes: [CAM] camera, [QEMU] QEMU-natively, [UNI]
Unicorn, [STATIC] statics, [EMU] model.

Python launch (from the project memory):
```
py = %USERPROFILE%\Desktop\emulator\python-libs
env Z50_EMU_ROOT=<workspace>\emulator
env Z50_MSYS_BIN=%USERPROFILE%\Desktop\emulator\.toolchain\msys64\mingw64\bin   (gcc + DLL QEMU)
PYTHONPATH += %USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe ; emulator\emulator ; emulator\tools
```

---

## 1. Runs that have ALREADY given contracts in the tree

| Run / tool | What it gave firewere | Artifact |
|---|---|---|
| `imp_native_qemu_probe.py` | the IMP tiles `0x100bc20a`, applier `0x100e281a` — 9/9 matched the camera | reports/v10-imp-native-qemu.json |
| `diffexec.py` (server) | only `0x101271c4`/`0x10127b68` depend on the 4K width — the whole rest of the width contour | reports/server-research/c/diffexec-all.jsonl |
| `match.py` Z30/Z6/Z7 | the T1/T2 builders, size accessor, ch8 filler match between cameras | reports/server-research/match/*.jsonl |
| `dump_resizer_records.py` | the T1/T2 laws (phases, coefficients /128, a/b) on 39 records | reports/resizer-records.json |
| USB S70R/S76 | live IMP0/IMP1, the release cause (`0x100e17e4`, event bit 0x100 without done) | reports/usb-captures/s76-*/ |
| [`qemu_svc_journal_v2.py`](../tools/qemu_svc_journal_v2.py) | 12/12 `svc #6` wrappers, the order of the kernel calls | reports/svc-journal-v2.json |

---

## 2. Addresses useful for FURTHER improvement (by area)

### 2.1 Loader / files (for tier D)
- `0x102e3642` file_path, `0x102e3646` file_open(0x301 write [CAM], 0x101 read
  [HYP]), `0x102924fa` file_write (opcode 9 [CAM S20]), `0x102924ca`
  **file_read candidate** (opcode 8), `0x102e36d2` file_close, the opcode
  dispatcher `0x10292360`. FAT demonstration: S20…S30-diag wrote `A:\WD*.BIN`
  with the standard API — **proven on the camera that arbitrary file writing
  works**.
- malloc `0x10172348`, free `0x1017235a`, cache `0x101db010/04c/080` —
  [CAM S28].
- The T-Kernel logger task from appended code: `tk_cre_tsk 0x10035fdc`,
  **start `0x10036444`** (NOT `0x10035e70`=chg_slt!), `tk_dly_tsk 0x10036094`,
  `tk_ext_tsk 0x100360e4`, `tk_exd_tsk 0x1005223c`; the T_CTSK helper
  `0x10172c6a` — **S27 proved on the camera** that a background task from
  appended bytes lives.

### 2.2 Buttons / input (for the game)
- The external MCU, family 1 id 7 = the snapshot of buttons/switches: the
  decoder **`0x10243f32`**, the decoder buffer `0xc2554b74`, the global copy of
  the snapshot **`0xc29722cc`** (0x14 B), the callback `0x10059586`
  (msg `0x03040003`, flag 0x200).
- The family table `0x11367d8c` (read from the stock, see `fw/exmcu.h`): index
  0..0x10, receive/codec by family. The mode dial — the byte `+0x10` of the
  snapshot (0..3).
- **EXPERIMENT E-01 (needs to be captured):** over USB (FEE0/FEE2 S70R) read
  `0xc29722cc` 0x14 B while pressing one button at a time → the bit→key table.
  It is written into the `fw/exmcu.h` keymap. The base tool:
  `tools/z50_usb/z50_debug.py` (RAM reading by words).

### 2.3 Screen / rendering (for the game)
- The display controller 0x20140000 (3 instances ×0x4000); the LCD presentation
  in the model reads instance 1. The registers are in `hw/hw_map_ext.h` (the LV
  format `0x…200`, the size `0x…204`, the Y/UV addresses `0x…210/220`, the GUI
  overlay `0x…2110/2200`, the color `0x…2440`, the alpha `0x…24c0`).
- The overlay format **0x107** (YUV422 pairs + alpha of 1 B/px) — the pixel
  getter `0x104e7ef8`; the model: `nikon-z50-display.c:z50_lcd_present`,
  `nikon-z50-gpu.h`.
- The vector GPU (GpuDriver): the command channels, register 6 start a path,
  0x1a6 draw — `nikon-z50-gpu.h:z50_gpu_execute`. For Snake it is simpler to
  write directly into the overlay buffer, do not touch the GPU.
- **EXPERIMENT E-02:** `Z50_PREVIEW_PATTERN=1` + `Z50_FRAME_DIR=<dir>` in QEMU
  draws test bars into the LV buffer and dumps a PPM — a sample of how a frame
  reaches the screen; a direct reference for rendering an application.

### 2.4 Open gate (tier C)
- Post-IMP scaler candidates: `0x101271f8`, `0x10122ec0` (guards), the central
  size table `0x1136b1ac` (+4·code), the accessors `0x101e6118/0x101e6122`.
- T1 horizontal `0x10115578`, T2 vertical `0x10115704` (a copy of 24 B of
  coefficients); the tables `0x1136e4dc`/`0x1136e564`; the filter-model
  `tools/resizer_filter_model.py`.
- The player: the UV-offset hook of S120 `0x104f4426` (stride=W,
  UV=Y+0x7e9000).
- **EXPERIMENT C-next (from the memory):** a live test of the post-IMP scaler
  on S105/S106 (on the S107 line the FEE5-arm blocks REC). The size table MUST
  equal the chain (the lesson of S116).

---

## 3. How to run experiments (templates)
- **A Unicorn diff of one function** (like `imp_tiles` 64/64):
  `firewere/tools/verify_recon.py` — add a case to the registry, compare the
  RAM bytes against the stock. Only `STOCK_BIN` is needed.
- **QEMU-natively**: `emulator/*_probe.py` set breakpoints over GDB-RSP, read
  the RAM. PATH must include `MSYS_BIN` (the QEMU DLL) — otherwise a silent
  STATUS_DLL_NOT_FOUND.
- **USB on the camera** (the owner only): `emulator/tools/z50_usb/*` —
  FEE0/FEE2 RAM reading, FEE3 word writing, the S70R gate `0x158e==1` (video).
  Do not touch the photo path.

## 4. Cautions (a repeat, critical)
- Ghidra-C is a reconstruction, not a source; "dead" code looks live (example
  `0x2017f850`). Before a patch, cross-check the disassembly and the trace.
- Xref scans are candidates, not a proof.
- Never present the emulator model as the hardware; the result —
  refusal/unknown/emulation error. Any firmware for the camera — through
  `photo_safety_probe.py`.

## Provenance

- `<workspace>` — the research workspace [`Z:\proshivka`](https://github.com/n510z/z50-open-gate/blob/main/collection/README.md) (not included in the
  repository).
