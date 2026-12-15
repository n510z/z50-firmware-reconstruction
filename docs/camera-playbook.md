# CAMERA-PLAYBOOK — the scenarios of the Z50 camera owner (debug sessions)

[Русская версия](camera-playbook.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\CAMERA-PLAYBOOK-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/CAMERA-PLAYBOOK-RU.md), 2026-11-07.

Tags (the tags of the original are given in Latin form): [CAM] — confirmed on the camera; [EMU] — only a model/emulator (Unicorn/QEMU/test stand); [HYP] — hypothesis, not verified.

Date: 2026-11-07. Sources: output/install-safe/INSTALL-RU.md, output/*/INSTALL-RU.md,
[docs/S79-CAMERA-RU.md](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/S79-CAMERA-RU.md), [docs/V11-CAMERA-AND-S78-RU.md](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/V11-CAMERA-AND-S78-RU.md), [docs/research/USB-S70R-CAMERA-RU.md](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/USB-S70R-CAMERA-RU.md),
[docs/research/PTP-DEBUGGER-RU.md](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/PTP-DEBUGGER-RU.md), AGENTS.md. Everything that concerns the camera is
performed by the camera owner only; the researcher prepares builds and
instructions and analyzes the artifacts.

---

## 0. Preparation (every session)

1. The battery is charged; mains power through an adapter is desirable, if available.
2. An SD card (UHS-I), formatted by the camera; **only one `.BIN`** on the card.
3. Camera menu: "Connect to PC (USB)" = **MTP/PTP**; close the Nikon software
   (NX Studio, Webcam Utility).
4. A cable with data; the camera is **on** (when off it gives a reduced profile of
   11 operations, StartLV → 0x200F).
5. The previous working build and the stock `Z_50_0260.bin` are saved on the PC
   (rollback).
6. The camera in **PHOTO** mode before flashing (if it hangs in video — easier to
   exit).

## 1. Flashing a build

1. Copy `EG1630xx.BIN` (an 8.3 name, e.g. `EG1630VG.BIN`) to the SD root via a card
   reader.
2. Camera: Setup menu → Firmware version → Update. Do not interrupt the power.
3. After installation send/save the version text (or a screenshot) — the SHA is
   checked against the build manifest.

**If it hangs:** remove the battery → switch the dial to photo → power on.
The S23 trick: quickly enter the menu at power-on to bring back the 4K video size.
**Rollback:** put the previous `.BIN` (or the stock) and update via the same menu
item.

## 2. Checks after flashing (the owner, ~10 minutes)

1. **Photo:** 2–3 shots + viewing on the camera.
2. **Video:** 1080p 30p — 3 s; 4K 23.98p — 5 s; 4K 29.97p — 5 s; viewing on the
   camera.
3. **USB:** `python tools/z50_usb/z50_probe.py info` — 73 operations expected; then
   `liveview`; if recording is present — `z50_record_test.py --seconds 5
   --app-mode`.
4. **Card into the PC:** copy the contents into `test\<имя сборки>` (there are the
   WD*.BIN/WSN20.BIN loggers and clips).

## 3. Debug operations (builds S69/S70R+, the gate: video mode, setting 0x158e==1)

| Code | Op | Action | Restrictions |
|---|---|---|---|
| FEE1 | 0x94FD | identity + the gate flag | always first |
| FEE2 | 0x94FD | reading 4 words (16 B) at an address | by words (memcpy does not walk over MMIO byte by byte) |
| FEE0 | 0x94FF | bulk RAM/EG ≤ 0x8000 | only EG+RAM |
| FEE3 | 0x94FD | writing a word into OVR 0xd0396000 | only the RAM area |
| FEE5 | 0x94FD | writing a word into block P 0xd038c000 / ISP row copy | live T1/T2/width/stride |
| FEE6 | 0x94FD | live writing of 0x20068500..ff | RAW registers |
| FEE7 (plan) | 0x94FF | bulk reading of NOR 0x10000000–0x1001ffff / 0x12020000–0x13ffffff | **plain word reads only**, without command-write (do not take the chip out of read-array), see §6 |

Whitelist: EG 0x10020000–0x12000000; MMIO 0x20060000–0x20070000;
IMP 0x20380000–0x20400000; RAM 0x80000000–0xd1000000. **0x2016/0x2017/0x202c —
never** (S86: a read brought USB down, the camera rebooted).

## 4. Ready-made data capture scenarios

| ID | Scenario | What we capture | Closes |
|---|---|---|---|
| CAM-NOR | FEE7 build: a dump of the NOR ranges in 0x8000 chunks (after FEE1) | the sensor blob (+0x8d0 modes) + blob2 (+0xae3c0..+0xd4e60) | sensor programming in the emulator, Я4 |
| CAM-P1 | `z50_debug.py capture --profile imp-deep` during 4K-3840 recording and at open-gate 3280 | IMP +0x400..+0x7ff, block 0x2020, the encoder 0x2407 | the final scaler (П1/П6) |
| CAM-P7 | S48-diag + the scenario: on in photo → 3s → 1080p60 → record 3s → stop → 15s → off; repeat for 100p/120p | a WSN20.BIN for every mode | П7 (fps for 1080p/100/120) |
| CAM-P4 | playing a wide file on the camera + FEE2 reads of the playback profile | the playback registers | П4 |
| CAM-SVC | ~~checking the presence of td_hok_svc~~ **the statics closed 2026-11-10**: the wrapper `td_hok_svc 0x10035b74` exists, the DS is used by the Nikon DebugTool (TKERNEL2-MANUAL §8, §11); what remains — a boot trace with a hook (the recipe §12.4) | the svc#6 log | the kernel signature, LV diagnostics |

## 5. Emergency procedures

- Hang: pull the battery → photo mode → power on. OVR substitutions are cleared by
  removing the battery.
- After a USB hang: `z50_post_hang_read.py` — FEE1/FEE2 only.
- A repeat risky experiment — only with the owner's explicit consent; the warning is
  spoken out in advance.
- Never: NVRAM, F001/F02E, a bitrate >160 Mbit/s (UHS-I cards), the 0x2016 blocks,
  writing into the EG.

## 6. What the owner returns (the artifact checklist)

- [ ] A verbal report by the steps: records / does not record in each mode; the text
  on the screen on refusal; the time on the card; the bitrate from the file
  properties.
- [ ] The SD contents → `test\<сборка>` (loggers, DSC_00xx.MOV clips, photo checks).
- [ ] For scripted sessions: the files `WSN20-sNNN-runN.bin` →
  `hardware-evidence/camera/`.
- [ ] USB sessions: the folders `reports/usb-captures/<timestamp>-<label>/` (the
  client creates them itself).
- [ ] For NOR: the chunk-dump files + a manifest (the ranges, the SHA of every
  chunk).

## 7. What the researcher does before handing out a build (commitments)

- photo_safety_probe + recording_lab: **0 rejected / 0 errors** — otherwise the
  build is not handed out.
- One question — one build (one edit per build; on refusal — bisect options).
- An INSTALL-RU.md for every build with SHA-256 and expectations.
- All camera results are recorded with the class [CAM] and are not mixed with the
  model predictions [EMU]/[HYP].
