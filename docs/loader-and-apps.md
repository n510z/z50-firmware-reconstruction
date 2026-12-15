# LOADER-AND-APPS — a program loader from SD and the Snake game

[Русская версия](loader-and-apps.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\LOADER-AND-APPS-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/LOADER-AND-APPS-RU.md), 2026-11-09.

Tags (the tags of the original are given in Latin form): [CAM] — verified on the camera; [HYP] — hypothesis, not yet verified; [STATIC] — from statics (disassembly/decompiled code); [QEMU] — executed in QEMU on the real firmware kernel.

Date: 2026-11-09, status updated 2026-11-13.

> **STATUS 2026-11-13: done and working on the camera.** The NKA1 loader is flashed
> in build S138 and newer; Snake runs on the camera (S138/S139). "Snake without a
> camera" and the NES emulator run on the camera according to the owner's word
> (2026-11-12). The current reference is
> [`emulator/docs/research/APPS-PLATFORM-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/APPS-PLATFORM-RU.md); the summary "what works, what does
> not" and the rules for applications —
> [TKERNEL2-MANUAL-RU.md](tkernel2-manual.md) §17.
>
> Below is the original plan of 2026-11-09. What is outdated in it:
> - launching — **the "Apps" row in the video-mode menu**, not a PTP command or
>   a button combination (§2);
> - the file — **`A:\SNAKE.NKA`** (one fixed name), not `A:\NKAPPS\…` (§3);
> - file reading — the verified call **`0x102e37b8`** via the context (open
>   mode 0), not "candidate `0x102924ca`" (§3, blocker D removed);
> - the application task — `NKAAPP`, priority 0x26, stack 16 KB;
> - tiers D1–D5 (§5) passed;
> - the kernel — SMP T-Kernel 1.00.01, not "T-Kernel 2.0" (§1).

The owner's goal: "add a loader to the monolithic firmware and load Snake or
other programs from the flash card".

---

## 1. Theory: how the Z50 OS makes this possible

Z50 runs on **T-Kernel 2.0** (the ITRON family, SMP). Three facts follow from
this that make the loader possible **without replacing the kernel**:

1. **Standard task creation exists.** `tk_cre_tsk`/`tk_sta_tsk` (svc #6) are
   proven on the camera: session **S27** started a background task from **bytes
   appended to the end of the EG** and it lived through a full cycle (creation →
   delay → work → exit). So one's own program is just another T-Kernel task.
2. **A standard file system exists.** FAT on SD (the letter `A:`), the
   open/read/write/close API is proven on the camera (S20…S30: the firmware
   itself wrote `A:\WD*.BIN`). So the program code can be **read from the flash
   card**.
3. **The firmware is patched by path B** (stock + appended code + a hook),
   verified many times (S20–S122). So a small loader is added to the
   "monolithic firmware", rather than rewriting the image.

Architecturally this is thus like **CHDK / Magic Lantern / Fujihack**, but on
T-Kernel: the firmware stays native; on top of it — a loader and portable
applications.

---

## 2. How to add the loader to the monolithic firmware (path B)

The loader is NOT linked into the image from C (this is impossible byte by
byte). It is installed the same way as the diagnostic builds S20/S27/S36/S70R:

1. Take a working stock base (`z50-eg-stock.bin`, sha `57e834fa…`) or a working
   build (S120 for open gate).
2. **Append** the loader machine code to the end of the first module (appended
   bytes — it is verified that the camera loads them).
3. Place **one hook** at a point that executes in the needed mode, via an
   `ldr.w pc,[pc]` trampoline (the S36/S73 technique): the hook decides when to
   launch the loader.
4. Assemble via the patch engine (`emulator/tools/build_*.py`), run
   `photo_safety_probe.py`, then QEMU, then (the owner) the camera.

**Launch trigger (2 safe options):**
- **A PTP sub-command** (like FEE0/FEE3 of S70R): own code `FEExx` on channel
  `0x94FD`, gate `0x158e==1` — launches the loader over USB from a PC. The
  safest one: it does not touch the photo path, is easy to debug, no button
  combination needed.
- **A button combination** in playback mode: a hook on the button-snapshot
  handler (`0x10059586`/copy `0xc29722cc`) catches a rare combination (e.g.
  OK+DEL). Requires first capturing the keymap (experiment E-01).

**Loader safety rules (strict):**
- Run ONLY when `settings_get(0x158e)==1` (video / a non-critical path) or in
  playback — NEVER in the photo path (risk of a brick).
- Do not touch NVRAM, the blocks `0x2016/0x2017/0x202c`, F001/F02E.
- The application is a task of LOWER priority than the services; cooperative
  exit on `stop_request`.

---

## 3. File format and ABI (`firmware/include/fw/app_api.h`)

- The file `A:\NKAPPS\SNAKE.NKA`: a header `nka_header_t` (magic `NKA1`, sizes,
  entry, relocations, CRC-16/XMODEM — the same as in the Z50 module trailers) +
  a code/data image + bss.
- The loader: checks the magic and CRC → `malloc(image+bss)` → copies → applies
  relocations → `cache_clean_invalidate` (important: otherwise the CPU cache
  and execution will diverge) → `tk_cre_tsk`+`tk_sta_tsk` on `entry`.
- The application is handed the **`app_api_t` table** (firmware pointers ready
  for `blx`: malloc/free/mem/cache, tk_*, files, settings, button and LCD
  addresses, keymap, log, stop_request). Thanks to the table the application is
  **portable between firmware versions** — when the version changes, only the
  table in the loader changes, not the application.

**Open item (blocker D):** `file_read` (`0x102924ca`, opcode 8) — a candidate
by symmetry with write (opcode 9); the ABI needs to be confirmed in
Unicorn/QEMU (experiment E-03). Until confirmed, the loader can read the file
alternatively — the same way the diag builds received data (but reading is more
reliable via the standard opcode 8).

---

## 4. Snake (`firmware/src/apps/snake/`, `include/apps/snake.h`)

- **`snake_core.c` — the game core, already verified on the host**
  (`tools/test_snake_host.py`, gcc): field 36×24, movement, food (never on the
  body), wall, self-crossing, ban on a 180° turn, pause/restart/exit,
  determinism by seed, acceleration. All checks PASS; it draws a demo frame
  `build/snake-frame.ppm`. The core **knows nothing about the camera** — the
  input is a `KEY_*` mask, the output is the field and rendering into an
  overlay buffer.
- **`snake_app.c` — the camera wrapper [HYP]**: reads the buttons
  (`api->buttons` 0x14 B per the keymap), takes the overlay size/addresses from
  the LCD registers, the loop `tk_dly_tsk(33)` → `snake_tick` → `snake_render`
  → `cache_clean`. Two modes:
  - **A (safer)**: we draw into the current GUI overlay buffer;
  - **B**: own buffers + replacing the overlay addresses, restoring on exit.
- Rendering into format **0x107** (YUV422 pairs [Y0,Y1,U,V] + alpha) — the same
  one the camera GUI draws with; so the game lays on top of the live screen as
  a semi-transparent layer.

**Other programs** are written the same way: one's own `*_core.c` (portable,
host test) + a wrapper via `app_api_t`. Snake is the template sample.

---

## 5. Execution tiers D1–D5

| Tier | What | Status | Acceptance criterion |
|---|---|---|---|
| D1 | Snake core + host test | ✅ done | gcc test PASS, PPM frame |
| D2 | button keymap (experiment E-01) via USB | ✅ done: 6 buttons [CAM], the rest [STATIC] | the bit→key table in [`exmcu.h`](../include/fw/exmcu.h), [`emulator/tools/nka/z50.h`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/nka/z50.h) |
| D3 | confirm `file_read` (E-03) | ✅ done: `0x102e37b8` [QEMU]+[CAM] | the loader reads the application from the card |
| D4 | mini-loader (appended + a menu row) | ✅ done: S138 [CAM] | reads NKA, starts the task; photo_safe |
| D5 | rendering into the overlay on the camera | ✅ done: S138/S139 [CAM] | the game frame on the LCD, clean exit |

The riskiest is D5 (overlay capture); start with mode A and a short session,
following the pyramid. D2/D3 are cheap and unlock everything else.

---

## 6. Related documents
- ABI and addresses: `include/fw/app_api.h`, `include/fw/exmcu.h`,
  `include/hw/hw_map_ext.h`.
- Address experiments: [EMU-EXPERIMENTS-RU.md](emu-experiments.md).
- Proven task/file mechanics: [`emulator/docs/AGENTS.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/AGENTS.md) (S20–S31),
  [`docs/TASK-ATLAS.md`](task-atlas.md).
- The general plan and boundaries:
  [GAPS-AND-IMPROVEMENT-PLAN-RU.md](gaps-and-improvement-plan.md).
