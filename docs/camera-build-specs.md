# CAMERA-BUILD-SPECS — debug build specifications for camera sessions

[Русская версия](camera-build-specs.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\CAMERA-BUILD-SPECS.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/CAMERA-BUILD-SPECS.md), 2026-11-07.

Tags (the tags of the original are given in Latin form): [CAM] — data captured from the camera; [CAM S22] — the same, from camera session S22.
Date: 2026-11-07. Each build = one edit on an S70R-class base (USB debug +
the 0x158e gate). Before release: photo_safety_probe + recording_lab = 0 rejected /
0 errors. The owner's scenarios — [CAMERA-PLAYBOOK-RU.md](camera-playbook.md).

---

## SPEC-FEE7 (priority 1) — read-only NOR dump

**Goal:** capture the sensor driver blob (mode records, +0x8d0) and the calibrations
blob2 (+0xae3c0..+0xd4e60) — the main missing link of Tier 4/sensor emulation.

**Edit (one):** in the sub-command table 0x1138a154 add an entry for code 0xFEE7
with the 0x94FF semantics (data from the camera). Handler:
```
begin:  gate 0x158e==1 (otherwise refusal 0x2006); parameters: addr, len
data:   for (a = addr; a < addr+len; a += 4) {
            w = *(volatile uint32_t*)a;      // plain word read
            ptp_send_data(ctx, &w, 4, 5000); // no cache invalidate needed: NOR is not DMA
        }
end:    reply ok
```
- READ ONLY: no writes into 0x10000000-0x1001ffff / 0x12020000-0x13ffffff
  (do not take the chip out of read-array mode — a risk recorded in the CFI model).
- Extend the read whitelist with POINTS: 0x10000000–0x10020000 and 0x12020000–0x14000000
  (in this build only).
- Expected volume: 2×0x20000 + 0x1fe0000 ≈ 32.5 MB → chunks of FEE0 semantics of
  0x8000 each, ~4000 sessions — NOT AFFORDABLE over USB. Reduction: dump not everything, but
  (a) 0x10000000–0x1001ffff entirely (128 KB), (b) the blob2 blocks at the offsets
  of the selector (+0xae3c0..+0xd4e60, ~166 KB), (c) the mode records: the address from
  [0xc18faf34+0x14] (read the FEE2 pointer → dump +0x8d0..+0x8d0+24×0x50).
  In total ~300 KB ≈ 38 bulk chunks — one session.

**Alternative without new firmware:** the S46-diag interception has already captured 166 KB of RAM copies
of blob2 at a 4K stop; an extension = adding a dump of [0xc18faf34+0x14]+0x8d0
(the mode records). Lower risks, but the blob is incomplete.

**Checks before release:** photo_safety_probe (the photo gate is mandatory), recording_lab.
**Expected artifacts:** dump chunks + a SHA manifest; then — "nand/nor.bin" in
`hardware-evidence/`, validation: a signature search for " Nico"/mode records,
a cross-check of the 0x50 records against the mode map [CAM S22].

## SPEC-P1 (priority 2) — the imp-deep profile for the final scaler

**Goal:** front P1 — find the register/block of the final scale 2236→2160.

**Edit:** NONE (we use the existing FEE0/FEE2). New — only a profile in
`z50_debug.py capture`:
- the `imp-deep` profile: IMP0/IMP1 blocks +0x000..+0x7ff (currently up to +0x400), the
  0x2020 block entirely 0x0000..0x0fff, the encoder 0x24070000..0x24070fff, the LUT region
  0x24040000..0x24040100 (word reads only, a pointwise whitelist).
- Run: a paired capture — a 4K 3840-recording vs an open-gate 3280-recording (an S108-class
  base), a word-level diff report (as in the s93 methodology).
**Risk:** low (reads only; the encoder region for the first time — start with FEE2
item by item, not bulk; by the "one edit per build" rule count this as a NEW
build when extending the whitelist).

## SPEC-P7 (priority 3) — 1080p60/100/120 fps

**Goal:** close P7 fully (for 4K already [CAM]).

**Edit:** NONE — S48-diag (the existing sensor-log build).
**Scenario:** as S111-run1, for each mode: power on into photo → 3 s → mode
(1080p60 / 1080p100 / 1080p120) → recording ~3 s → stop → 15 s → power off.
**Artifacts:** WSN20-s112-runN.bin in `hardware-evidence/camera/`; the analysis — by the
fps-timing-cross-mode-s111 methodology (register 0x0802 fields 315/603, 0x042a, 0x0251).

## SPEC-P4 (priority 4) — playback registers

**Goal:** front P4 (doubling/green tint when viewing wide).

**Edit:** NONE. **Scenario:** flash S48-diag → play back the wide file on the camera
(an S108 recording captured) → in a pause, FEE2 reads of the `playback` profile:
0x20069xxx (the resizer), the T1/T2 selection, the descriptor widths. Compare with
the recording profile: the player must show a SEPARATE path (the hypothesis of the
S60 class of width edits touches a shared register — find which one).

## SPEC-SVC (priority 5) — kernel tracing

**Goal:** attributing the 61 svc#6 wrappers with exact names + LV-blocker diagnostics.

**Step 1 (no camera):** statically — download the SMP T-Kernel 1.00.01 headers
(tron.org, smp-tk-sc01, free registration) → in `include/sys/svc/tkfncd.h` match the service
codes (the 0x80NNAA00 format) → auto-attribution into verified.json
(to replace the manual cross-check of audit_tkernel_abi.py).
**Step 2 (QEMU, opt-in):** intercept `svc #6` in the CPU model: a log
(the wrapper address → the service code → the r0-r3 arguments) into a RAM ring; the goal — a map
of "who waits for which flag" at boot, feed for the LV injection.
**Step 3 (camera, only if the build has td_hok_svc):** scheduler tracing with
T-Kernel/DS hooks — first a FEE1/statics check for the presence of hooks.

---

**Order of camera sessions (recommendation):** SPEC-FEE7 (narrow ranges) →
SPEC-P7 (no edits, clean logs) → SPEC-P1 (a paired capture) → SPEC-P4 →
SPEC-SVC (when the QEMU log is ready and indicates what to look for).
