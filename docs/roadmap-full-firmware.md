# ROADMAP-FULL-FIRMWARE — gap map and firmware completeness tiers for the Z50

[Русская версия](roadmap-full-firmware.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\ROADMAP-FULL-FIRMWARE.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/ROADMAP-FULL-FIRMWARE.md), 2026-11-07.

Tags (the tags of the original are given in Latin form): [CAM] — data from the camera; [SYNTH] — synthetic input, not camera data; [HYP] — assumption ([П]) or hypothesis ([Г]); [EMU] — model/emulator only.
Date: 2026-11-07. Basis: reconnaissance of three directions (camera procedures,
emulator fronts, the state of Hydra/the atlas) + the achieved baseline
([PROOF-OF-WORKING](proof-of-working.md): the source-only image is executed
by the QEMU model, diff-equivalence of memcpy/bzero 62/62).

---

## 1. What is missing for a "maximally complete firmware" and why

| # | Gap | Where it lives | Why it is inaccessible from EG | How it is closed |
|---|---|---|---|---|
| 1 | T-Kernel core (scheduler, objects) | outside EG — another partition of the container/SoC | in EG only 61 wrappers of `svc #6` | stays native (path B); optionally an svc#6 log in QEMU + name attribution from the headers of SMP T-Kernel 1.00.01 (tron.org, free registration) |
| 2 | Sensor driver blob (modes, 0x50 records at +0x8d0) | NOR (memory-mapped 0x10000000–0x1001ffff, 0x12020000–0x13ffffff) | in EG only pointers [0xc18faf34+0x14] | **NOR dump via the read-only FEE7 sub-command** (plain word reads, no command-write) or extending the S46-diag interception (166 KB of RAM copies already captured) |
| 3 | blob2 calibrations (per-column black level, blocks +0xae3c0..+0xd4e60) | NOR | in EG the selector 0x1011b69a, the data itself is in NOR | the same FEE7; a CFI NOR QEMU model already exists (OPEN-GATE-RU) |
| 4 | Decompiled-code data types (DAT_* without types → cc-check 29%) | Hydra DB (never set — the seed laid down only labels/entries) | the Z50FullExport.java export did not dump DataTypeManager | re-export with Z50TypeSeed.java (labels+structures+atlas) → cc-check >50% |
| 5 | Early boot (SoC initialization) | outside EG, "not visible to us" | — | not critical for path B |
| 6 | Hardware IP blocks: H.264 encoder, ISP/IMP, TG, LUT 0x2404, detection 0x2010 | physical blocks | the "code" = register contracts (partially captured) | the T3–T9 models in QEMU already cover TG/RAW/resizer/encoder-geometry/IMP registers; what is missing — live frames (LV) and codec-finish |
| 7 | Live view in emulation | module 101f | StartLV=0x3; IRQ infrastructure is ready (T10: 152/152) | injection of service events (step-43: `c1809004=1` + `tk_set_flg(0xc1d53788,2)`), then hunting for the real blocker in 101f |
| 8 | codec-finish in live QEMU | frame chain → encoder → closing the MOV | frame transport does not flow without capture (S109 §5) | depends on item 7 |

## 2. Completeness tiers

- **Tier 1 — source-only boot** ✅ ACHIEVED: EG-RECON.BIN (1912 B of code from the sources) is executed by the QEMU model; 16/16 contracts; diff 62/62.
- **Tier 2 — source-only growth**: Hydra typing (item 4) → compiling an ever larger part of the tree; curation with diff tests; T1/T2 table generators from the laws; an svc#6 shim layer for autonomous execution of services. Metrics: verified labels, cc-check %, the number of functions with a PASS diff.
- **Tier 3 — camera-complete functionality** (path B, stock baseline+patches): fronts P1–P8 (see below), a live recording stream, open gate.
- **Tier 4 — "100% of the sources"**: blocked by items 1–3; unlocked by camera data (NOR dump) + (optionally) replacing the core with open-source T-Kernel — the documents' position is "the core remains native".

## 3. Fronts P1–P8 (open gate) — status and what is needed

| Front | Status | What is missing |
|---|---|---|
| P1 final scale 2236→2160 | the register not found; candidates 0x11dc1c3e/0x11dc8416/0x11dc8d06/0x11dc9f2e | camera: full read of IMP +0x400..+0x7ff, 0x2020, 0x2407 at recording 3840 vs 3280; statics deeper (diffexec postponed — multi-hour) |
| P2 3:2 grid (beats ~1.3%) | the period rule modeled (≤0.02 rows); the cause of the remainder unknown | camera: encoder sweep 3280..3840 at T1 3446/4000 (on S108 the mode table is hardwired); if P1 is closed — horizontal scaling at T1 4000 |
| P3 remainder of 12 rows | the mechanism proven in the emulator ([SYNTH]); the camera path (candidate: channel 1/4) open | camera: comparison of S99/S102 over the correction block; the meaning of hw20 |
| P4 wide playback on the camera | doubling/green tint [CAM]; the 128 divisibility refuted | camera: reverting the width edits one by one + reading the playback registers |
| P5 100% height | not started, high risk | T2 output ≈2284, buffer 0x1b larger, pool, consumers |
| P6 frame larger than 4K | blocked by P1; 3840×2560 outside H.264 level 5.1 | P1 |
| P7 fps | for 4K CLOSED ([CAM] S111, 551 frames); 1080p/100/120 not captured | camera: S48-diag sessions 1080p/60/100/120 (returning WSN20.BIN) |
| P8 100% preview | 6/12 taps stall the resizer (0x0e900000) | model/camera: allowed taps and step at P∈{1,3,4,5} |

Other open frontiers: LV emulation (item 7), codec-finish (item 8), LUT 0x2404xxxx and detection 0x2010xxxx — no models; service blocks 0x2a10/0x2a20/0x2a25/0x2a28 — semantics incomplete.

## 4. Camera data that needs to be captured (priority)

| Priority | Data | Method | Closes |
|---|---|---|---|
| 1 | NOR dump (sensor blob + blob2) | FEE7 read-only or S46-diag interception | items 2/3 → Tier 4, emulation of sensor programming |
| 2 | IMP +0x400..+0x7ff, 0x2020, encoder 0x2407 at 3840 vs 3280 | `z50_debug.py capture --profile` (a new profile) | P1, P6 |
| 3 | WSN20.BIN for 1080p60/100/120 | S48-diag scenarios | P7 fully |
| 4 | Playback registers when playing back wide | a read profile in playback | P4 |
| 5 | svc#6 trace of the scheduler at boot | QEMU log (opt-in) + verification of td_hok_svc | item 1 name attribution, LV diagnostics |

## 5. Rules (unchanged)

- Pyramid: Unicorn → QEMU → photo_safety_probe + recording_lab (0 rejected / 0 errors) → camera.
- Bitrate ≤160 Mbit/s (UHS-I cards); do not touch 0x2016/0x2017/0x202c on the camera; one edit per build; the video-mode gate 0x158e is mandatory; NVRAM/F001/F02E forbidden.
- The owner's hardware reports — separate from the model's predictions; classes [CAM]/[HYP]/[EMU]/[HYP].

The owner's scenarios: [CAMERA-PLAYBOOK-RU.md](camera-playbook.md).
