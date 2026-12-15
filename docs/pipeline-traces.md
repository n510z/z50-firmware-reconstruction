# PIPELINE-TRACES — end-to-end scenarios of the EG Z50 ("how everything is called")

[Русская версия](pipeline-traces.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\PIPELINE-TRACES.md.

Tags (the tags of the original are given in Latin form): [CAM] — a fact from a camera session; [STATIC] — a fact from statics; [QEMU] — executed/verified in QEMU (E2 is the E2 model experiment); [HYP] — an assumption/observation without proof; v10 — the QEMU model v10.
Five main traces. The chains are assembled from: the callgraph (191,725 edges, 96.7%),
BOOT-SEQUENCE (tasks/IRQs), the camera sessions [CAM], the blueprint [STATIC]/[QEMU]. Every
link is addressable — it is corrected/extended via callgraph.json and WRITERS-MAP.

## 1. Boot (the core → the services)

```
ROM vector 0x10020000 (ARM)
  └─ the T-Kernel core (outside EG) → the EG main
      └─ the service registrar 0x102f8904 (the group selector 0x102f8a18)
          └─ the module inits (34 tasks via task_create_helper 0x10172c6a,
             35 IRQ registrations via int_register_helper 0x101aeea6):
             the tables → docs/BOOT-SEQUENCE.md
      └─ mod_init_def_int_0x2016 0x102690b8:
             int_register_helper(0x84, 0x10268fd2)  IRQ 132
             int_register_helper(0x85, 0x10268e78)  IRQ 133
             int132_dispatcher 0x10268fd2 → ISR 0x10268efc → tk_set_flg(0xc1d36c40)
```

The task start order (who is first — by the T_CTSK priorities in the inits, the full
table of 34 entries in [BOOT-SEQUENCE.md](boot-sequence.md)). Group 2 of the registrar = the PTP operations
`0x11387fe0` [STATIC/QEMU v10].

## 2. LiveView start (StartLV = 0x3)

```
PTP StartLV (0x9201) → the operation in the table 0x11387fe0
  └─ the capture service (module 101f) — the LV blocker
      └─ sensor configuration: 0x1011e0cc (request) → 0x1011b8e6 (column)
         → the table 0x119a9f2e → a copy of the 0x50 record from the blob [0xc18faf34+0x14]+0x8d0
         → 0x100e4866 → 0x100d97bc (TG)
      └─ the resizer: resizer_stage_dispatch 0x100c9254 (msg{type,area})
         → t1_select 0x10100efa / t2_select 0x10100f24
         → the gate T1[+8]==T2[+0x6e] → stage_dims_prepare 0x100cb018
         → the stubs 0x100e3f36/44 → enable 0x20069f00 (bits 0/4)
      └─ the status dispatcher 0x101165e0 (msg 0x41082800): a bit mask →
         the RAM handler table 0xc1806690..b8 (11 slots)
```

The values of the LV path — see WRITERS-MAP (stride, dims, tiles).

## 3. 4K recording (sensor → file) [CAM imp-deep]

```
frame: the sensor → ch8 0x2c0a0800 → TG 0x20061230 → RAW 0x20068500
  └─ IRQ 99 (RAW batches) → the handler → the buffers
  └─ resizer: the 4K branch of the descriptor 0x101245da-e2 hardwired 6000/4000/2268
     (descriptor_stride_wh_write 0x101244aa — the writer of stride/rows/width [CAM])
  └─ IMP (dual): imp_acquire 0x100e211a (msg 0x42180810)
     → imp_run 0x100e1718 (msg 0x42180804 start … 0x42180803 done /
        0x42180806 abort / 0x4218080b fatal)
        flag objects: IMP0 0xc1d8811c, IMP1 0xc1d88288; the masks 0xc0/0x110/0x120
        the out slots 0x82800000 step 0x11a8000, the tiles 736/736/720 [CAM]
  └─ the H.264 encoder (0x24070e00=0x8000|W, 0x24070c80 MB) — finish =
     IRQ 106 + 4 thumbnails + event 0x40 [QEMU E2]
  └─ the MOV muxer: mux_box_setter 0x102c237c (the colr/pasp/nclc/tmcd boxes,
     ctx+0x4a0..4ac), the templates 0x10645906/0x10645969
  └─ file: ftyp/moov/free/mdat@0x2c0000 → SD (write 0x102924fa)
```

The frame FSM: msg 0x4190008 per frame; the ISP status loop 0x21/0x8/0x10/0x40
(bit 6 = the end of a frame); in-flight 0xc261de14; the FE FSM 0xc18db25c.

## 4. Playback of a wide clip — the mechanics of the P4 bug [CAM]

```
the player selects the preview path → the DEBUG gate OPEN [CAM]
  └─ the 3280 frame is driven through the PREVIEW path of the resizer
      └─ NON-COORDINATION: all the resizer registers = 0xE900000 (the S43 stall),
         the IMPs are off
          └─ the display reads buffer garbage → green/purple [HYP observation]
```

The patch point (Path B): the stage dispatcher/the player — the addresses via the callgraph:
`0x100c9254` (dispatch), the `0x11dc*` family (the templates of the preview rectangles
full 3984 / 1920 — WRITERS-MAP P1).

## 5. The USB/PTP session (our debug channels)

```
USB → PTP 0x94FD/FE/FF (the table 0x11387fe0, the sub-commands 161×0x1c @0x1138a154)
  └─ 0x94FF → the session 0x10347bbc; lookup 0x10347d70 → 0x10328538
  └─ FEE0 bulk read (≤0x8000): the whitelist of RAM windows; the gate = setting 0x158e==1 (D1A6)
  └─ FEE1 identity+gate; FEE2 4 words; FEE3/FEE5/FEE6 writes
  └─ send 0x104198fc / receive 0x10419810 / reply 0x1041998a
  └─ the runtime registry of sessions 0xc29250f4 (the builder 0x1032c024)
```

Z50 specifics: the ops 90C0-90CF/9201-920F/9400-9464/9520-9533; remote recording
D1F0=1 → 0x920A/0x920B [CAM].

---

### How to check/update the traces
- the full graphs: `build/callgraph.json` (the trust classes in the edges);
- the register values: [`docs/WRITERS-MAP.md`](writers-map.md) (who writes);
- the tasks/IRQs: [`docs/BOOT-SEQUENCE.md`](boot-sequence.md); the messages: [`docs/MESSAGES.md`](messages.md);
- a regression after the edits: `verify.cmd` (ALL PASS) + `check_tree` 47,052/0.
