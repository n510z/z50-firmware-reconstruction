# A2-LV-RUNBOOK: lv_step46 (producer of completions) — a ready-made specification

[Русская версия](a2-lv-runbook.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\A2-LV-RUNBOOK.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/A2-LV-RUNBOOK.md), 2026-11-08.

Date: 2026-11-08. Context: Stage 2 of the "Recreation and improvement" plan.
Goal: to bring StartLV to an honest return in emulation (live LV — the Tier 3 metric).

## What has been proven so far

- mode2ack2: the order registrar → completions → StartLV works; the transition
  moved up to the SPI0-ACK and stalled (the machine is ALIVE: 3068 orchestrator iterations).
- Step orchestrator: 0x10193600 (module gen/0x1019), waiter task
  0x101935d0 (flag 0xc2188840, mask 7; bit0=dequeue+start, bit1=advance,
  bit2=completion→next), the queue of step messages **0xc2188874**.
- APPCTL dispatcher 0x1005c8a8; the killer — a message {op=0, err=5} in
  0xc1f99ca4 (LR 0x1005cab1).

## The setter contract (decompiled code of FUN_10193966 @0x101938fc, 0x10193966 entry)

`FUN_10193966(undefined1 *msg, undefined4 param_2)` — switch over `msg[0]`:

| msg[0] | action | flag 0xc2188840 |
|---|---|---|
| 0/1/2 | return 0 | — |
| 3/4/5/7/8/9/0xb/0xd | enqueue of a copy (100 B) into 0xc2188874 (FUN_101933d2) + DAT_c188f32c==1 → +0x20 | 1 |
| 6 | if FUN_10193a78()!=1 → msg[0]=3 (retry class) | 1 |
| **0xa** | **uVar2=4 → flag 5 (completion→next)** | **5** |
| 0xc | dequeue loop FUN_10193412 until 0 | 1 |
| 0xe | FUN_101b44ca(param_2) | 1 |
| default (0x39 = tag 0x42E0039 etc.) | enqueue + flag 1 | 1 |

In the stock it is called via the bridge 0x101b4038 (notify 0xc188f308+8 (0x42e0039) +
tail; the function is NOT decompiled — between the files services/system
0x101b3fec(+0x4a) and the next file).

## The lv_step46 plan (modeled on lv_step45_probe/runner)

1. Copy the FIXTURES/POINTS of step45 (the mode2ack set: replace_startlv,
   Z50_EXMCU_TEST_DEVICE=1, Z50_EXMCU_SYSTEM=1, Z50_NOR_FLASH=1,
   Z50_CAPTURE_TRACE=1, Z50_V6_ALL_MODELS=1, Z50_IMP_COMPLETION_BRIDGE=1,
   Z50_FRAME_PERIOD_NS=33333333).
2. Producer (guest calls via record_probe.call_on on thread '01'):
   - `MALLOC(0x10172348)(0x100)` → buf;
   - `record_probe.write(session, buf, b'\x0a' + b'\x00'*99)`;  # msg[0]=0xa
   - `call_on('01', 0x101938fc, (buf, 0))` → flag 0xc2188840 = 5.
   Repeat AFTER each hit of the dispatcher point 0x1005c8a8
   (completion→next → the next step → ACK-waiting again).
3. Kick detector (optional, phase 2): a bp at 0x102b02ee (the evt setter
   0xC2011C48/4c/50) — post a completion when it fires.
4. PASS criterion: StartLV (0x10535f2c via call_with_watches, sentinel
   0x100200ac) **completed=true**, in 0xc1f99ca4 there is NO {0,5} entry, the waiter
   0x101935d0 has advanced ≥2 steps (the dequeue counter 0xc2188874).
5. Report: reports/lv-step46-producer.json (+ the prefix fixtures of step45).

## Risks

- intermittent boot stalls (~50%): 3 attempts, as in the step45 runner;
- the semantics of param_2 (in the default branch it goes into the message tail) — start with 0;
- if flag 5 does not move the step — post msg[0]=0x39 (the notify class of the stock).

## Status

- [x] the setter contract decoded (this table);
- [x] the producer addresses/criteria collected;
- [x] the runner implemented: [`emulator/emulator/lv_step46_probe.py`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/emulator/lv_step46_probe.py) +
      `lv_step46_runner.py` (2026-11-08). Deviation from plan item 2: the message
      buffer lives in the stack scratch of the call (Session.input payload — the path
      proven by mode2ack for 0x10193908), MALLOC is not needed: branch 0xa
      sets the flag synchronously and makes no copy. Boot fixtures = mode2ack base
      (43 entries without StartLV), registrar → N×producer → StartLV; watches
      on the killer words 0xc1f99c98/0xc1f99ca4 via call_with_watches;
      verdict.pass criteria = completed ∧ ¬{0,5} ∧ waiter_steps≥2.
- [x] run 1 (2026-11-08): **the setter entry refined by disassembly** — the table
      above referenced 0x101938fc, but 0x10193964 = `bx lr` (the tail
      of the previous one), while FUN_10193966 starts at **0x10193966**
      (`push {r4,r5,r6,lr}` + a TBB over msg[0]). 0x101938fc is another
      tiny function: `[0xc188f328] = r0` (a pointer-field setter).
      Additional proof of the wrappers: 0x10172e60 starts with
      `adds r0,#0x20` → set_flg(literal 0xc2188840) = the flag ID
      **0xc2188860** — exactly the one on which the waiter 0x101935d0 hangs
      (the wai wrapper 0x101731ca dereferences the cell 0xc2188860);
      the queue = ctx+0x34 = 0xc2188874 ✓. The setter tail: memcpy 100B →
      enqueue → set_flg(ID, 4|1=5) — case 0xa also enqueues the message.
      Result of run 1 (with the wrong entry): the killer {0,5} DISAPPEARED,
      waiter 531×handler / 529×orchestrator, but the setter was not called
      (0 hits at 0x10193966) and StartLV hung in wai_flg(0xc2188860, 7).
      Report: reports/lv-step46-producer-run1-wrong-entry.json.
- [x] runs 2–8 (2026-11-08, reports reports/lv-step46-producer-run*.json):
      * run 4 (attempt 8): the first post to the setter is ALIVE — r0=1, the queue
        0xc2188874 is filled (head 0xc2188894, len 0x68), the waiter ate
        the message and began the transition; a repeated post from thread '01' is impossible —
        the thread is busy with the transition for >20 s ("Checkpoint not reached").
      * run 5 (the "posts before StartLV" order): setter→enqueue→waiter→
        handler×3→complete×2 are observed, the killer {0,5} does not arise
        (op=0/err=0); BUT the transition is started by StartLV itself — the phase order
        is wrong, StartLV must be called FIRST, the posts — while it is waiting.
      * run 6 (StartLV first): the call honestly parks in
        wai_flg(0xc2188860, 7) ✓; BUT all tasks sleep — not a single thread-specific
        checkpoint (0x100531bc / 0x10172d3e) is reached → the posts are infeasible
        from call_on.
      * run 7: the world sleeps completely; the stop PC = the idle region of the stock core
        (0x1003414c/0x10035048 — outside the Hydra functions, a NOP slide); the queue
        0xc2188874 is not empty even BEFORE the posts (the boot fixtures/registrar
        fill it). Conclusion: the post must be made by an INSERTION into any live
        context (the wai entry 0x101731ca or the idle stop).
      * run 8 (v5: insertion from the wai entry/idle stop) — in progress.
- [ ] after PASS: Stage 2.3, the pixel path (resizer→IMP→PNG).
