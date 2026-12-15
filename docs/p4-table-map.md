# П4: the map of the resizer tables and the mechanics of the null stub (statics, 2026-11-08)

[Русская версия](p4-table-map.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\P4-TABLE-MAP-RU.md.

Tags (the tags of the original are given in Latin form): [CAM] — verified on the camera; [CAM+STATIC] — camera + statics (disassembly/decompiled code); [HYP] — an assumption, not verified.

Source: tools/p4_decode_null_records.py over z50-eg-stock.bin (57e834fa…).
A supplement to [hardware-evidence/camera/s112-p4-register-analysis/ANALYSIS-RU.md](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/hardware-evidence/camera/s112-p4-register-analysis/ANALYSIS-RU.md) [CAM].

## 1. The selection tables are area descriptors {base, count}

`0x1136e4dc` (T1) and `0x1136e564` (T2) are NOT entries but arrays of pairs
`{u32 base_ptr, u32 count}` (the "limit" field in resizer_stage.c = count):

| area | T1 base | count | entries (0x178) | T2 base | count |
|---|---|---|---|---|---|
| 0 | 0x1136c414 | 3 | ..0x1136c87c | 0x1136db94 | 3 |
| 3 | 0x1136c87c | 3 | ..0x1136cce4 | 0x1136dd50 | 3 |
| 4 | 0x1136cce4 | 1 | | 0x1136df0c | 1 |
| 5 | 0x1136ce5c | 1 | | 0x1136dfa0 | 1 |
| 7 | 0x1136cfd4 | 1 | | 0x1136e034 | 1 |
| 8 | 0x1136d14c | 1 | | 0x1136e0c8 | 1 |
| 9 | 0x1136d2c4 | 1 | | 0x1136e15c | 1 |
| 11 | 0x1136d43c | 1 | | 0x1136e1f0 | 1 |
| 12 | 0x1136d5b4 | 1 | | 0x1136e284 | 1 |
| 13 | 0x1136d72c | 1 | ..0x1136d8a4 | 0x1136e318 | 1 |
| 1,2,6,10 | — | 0 (empty) | | | 0 |

The selection (refined by the diff test of 2026-11-08, 90+90 cases byte by
byte): `t1_select(area, mode)`: FIRST the mode passes the TBB filter
0x10100ecc — area 0/3/0xf: mode 4→1; area 2/7/0xb/0xd/0xe/0x10: →0 ALWAYS;
area 4/5/6/8/9/0xa/0xc: mode 2→0; then `count<=m → 0` → the gate is closed.
**The areas 2/7/0xb/0xd/0xe/0x10 always select entry 0** — if playback goes
through one of them, the null mechanics must be explained by entry[0] of these
areas or by an external reset (see §3). firmware/src/lib/stage_select.c.

## 2. The null rectangles 0x0E900000 = (3728<<16)|0 — the tail words of the entries

All 9 sites are DATA (none in code): 0x11369B1A, 0x1136B29E,
0x1136B316, 0x1136C412, 0x1136D8A2, 0x1136DBA8, 0x1136DC3C, 0x1136E3C0,
0x11DCE2A2. The neighborhood pattern: `…0000 | 0E900000 | <W<<16> | 8 | 0 | 8`
(the neighbors: 1400<<16, 940<<16, 3712<<16|4, 3316<<16 — ladders of
heights/widths by mode). The П1 templates 0x11dc* are fully decoded (see the
script output): a header of src 3840×2160+2304, +0x0e dstW {3984|1024|1920},
the tail 256/257/1 (full) or 512/512/514/2 (small).

## 3. The refined mechanics of П4 [CAM+STATIC]

1. Entering playback: the player FLOODS the resizer configuration block
   (0x20069d04..efc, ~110 words) with the stub 0x0E900000 — a reset.
2. A valid configuration is NOT applied: the entry selection (area, mode)
   finds no entry (mode >= count) → t1/t2_select → 0 → the gate is closed →
   the registers remain the stub (imp_size 5→0, line counter 0).
3. The display reads the buffers after the stub → green/purple [HYP].

## 4. Patch candidates (refined by the value validator, 2026-11-08)

tools/p4_value_validator.py — a model of select+gate+rect in Python:
**9 entries live, 5 gate-dead; IN THE VALID T1 ENTRIES THERE ARE NO NULL
WORDS** (null_words=0 in all). ⇒ The stub 0x0E900000 is not an entry field:
the player floods it with a separate reset when entering playback, and a valid
configuration is not applied (the selection/gate is closed). The candidates:

- **(A) An entry edit** — applicable ONLY if the trace shows an entry
  selection with null fields (per the statics there are none) — the
  probability has decreased.
- **(B) A selector/path edit** — the priority: t1/t2_select return a
  default entry (1920-preview) instead of 0 on "not found", AND/OR blocking
  the reset-flood during playback. A code edit (Thumb), being prepared
  separately.

The tools are ready: tools/patch_p4_playback.py (the official engine
Edit+SHA+CRC16, the dry mode shows the area tables: T1[0]=3728 full,
[4]/[8]=3174 4K, [5]/[7]/[9]/[11]=1058 previews, [12]=3176, [13]=124),
tools/p4_value_validator.py (entry liveness + verdict A).

Needed from the camera: the values of msg->pad0[0]/pad0[1] (area, mode) at
playback-wide + the fact/order of the stub flooding → an unambiguous choice
of A or B.

## 5. The top of the playback path (statics)

FUN_10145ef6 (services/movie, the creation of the 0x268-channel) →
FrontEndService_c_1007d3c8 → FUN_1007b504 / FUN_10079768 →
FUN_100c95f4 (the master configurator of the stages, branches by the bits of
param_1: resizer_stage_dispatch(*param_2) / FUN_100c9214 / FUN_100c987e) →
0x100c9254 dispatch → 0x10100efa/0x10100f24 (t1/t2_select) →
0x100e3f36/0x100e3f44 (header+phases) → the registers 0x20069xxx.
