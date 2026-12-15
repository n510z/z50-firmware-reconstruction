# KEYMAP-Z50 — the button layout of the Nikon Z50, captured on the camera (experiment E-01)

[Русская версия](keymap-z50.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\KEYMAP-Z50-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/KEYMAP-Z50-RU.md), 2026-11-09.


Date: 2026-11-09. Camera: firmware **S70R** (`EG1630UC.BIN`, sha `1c3f76fb…`),
video mode (D1A6=1), a USB connection to a PC. Method: RAM reading over USB only
(PTP `0x94FD` / the sub-command FEE2, the gate `0x158e`), nothing was written
into the camera. Raw logs: `emulator/reports/usb-captures/keymap-e01*`
(changes.jsonl). The class of everything below is **[CAM]** (camera), unless
stated otherwise.

## 1. The main thing: how the buttons reach the firmware

```
button → the external MCU (ex1630) → an SPI frame of family 2, id 1 (body 121 B)
       → the receive buffer 0xc1d6c9a4 (shared by all families, overwritten)
       → receive 0x101acc7b → codec 0x10245f6d
       → the PARSED state 0xc25565e8 (stable while the button is held)
```

**A correction to the earlier hypothesis:** in the old documents the buttons
were considered to be the packet of family 1, id 7 (the decoder `0x10243f32`,
the buffers `0xc2554b74` / `0xc29722cc`). On the camera, during presses, these
buffers and ~2.9 KB around them **did not change**. The hypothesis for the
buttons is refuted; the purpose of id 7 remains open.

## 2. The polling point for programs: `0xc25565e8` (2 words)

| Word | Bit | Button |
|---|---|---|
| 0 (`0xc25565e8`) | `0x200` | is always set at rest |
| 0 | `0x10` | ▼ down |
| 0 | `0x20` | ▲ up |
| 0 | `0x40` | ◀ left |
| 0 | `0x80` | ▶ right |
| 1 (`0xc25565ec`) | `0x1` | OK |
| 1 | `0x8000` | MENU |

The other buttons are not yet mapped in the parsed state. Their bytes in the
raw frame are known (§3), so capturing the rest is one press per button with
the same method. The default layout for applications: `EXMCU_KEYMAP_Z50` in
`firmware/include/fw/exmcu.h`.

## 3. The raw frame of family 2 (the offset from `0xc1d6c9a4`, `01` = pressed)

| Offset | Button | Note |
|---|---|---|
| +0x0f | the shutter, half-press | the first stage |
| +0x10 | the shutter, full press | together with +0x0f |
| +0x11 | REC (video recording) | the MCU reports it in USB mode too |
| +0x13 | the sub-command dial | int8 per event: `ff` right, `01` left |
| +0x14 | the main dial | int8 per event: `ff` right, `01` left |
| +0x1d | exposure compensation (+/−) | |
| +0x1e | ISO | |
| +0x24 | AE-L/AF-L | |
| +0x2a | ▶ right | |
| +0x2b | ◀ left | |
| +0x2c | ▲ up | |
| +0x2d | ▼ down | |
| +0x43 | Fn1 | |
| +0x44 | Fn2 | |
| +0x4b | MENU | |
| +0x4d | the trash (delete) | |
| +0x50 | i | |
| +0x52 | OK | 1 frame — recheck |
| +0x5f | the event flag | blinks 1↔0 on any event, not a button |

Service fields: body[0] (`+0x0c`) = `01` and `+0x17` = `02` — the "keys"
subtype. Other subtypes: `02`, `0x13` (it arrived during a Play press —
probably a mode change). The block `+0x30…+0x3d` (the flags `0f`/`1f` in +0x30,
signed values) — looks like a position or level sensor, not buttons.

## 4. Not via the MCU or not captured

| Element | Status |
|---|---|
| DISP, the magnify +/− | **touch icons on the screen** → the touchscreen, not the MCU. The services `BTouchPanelService` / `CTouchPanelInfoService` (RTTI, the strings `1PointTouch`, `2PointTouch`, `TouchOn`, `TouchRepeat` near `0x119e2088`). The touch state was not found: a static trace of the driver is needed (I2C/GPIO IRQ 49–64). |
| Play | did not get into the key frame (2 attempts), the subtype `0x13` arrived. Recheck. |
| The mode dial, the photo/video lever, the power | not captured (the lever in photo closes the read gate). |

## 5. Background MCU traffic (without presses)

Family 10 id 2 (26 B), several times a second; 4 id 19 (96 B); 7 id 1 (10 B,
once a second, looks like a clock); 1 id 11 (1 B, once in ~10 s).

## 6. Tools (the session scratchpad, move if necessary)

`keymap_scan.py` (a fast read-only scanner of RAM areas over FEE2, the D1A6
gate once per pass), `rx_decode.py` (the reconstruction of the MCU frames),
`rx_body.py` (the bodies of the family 2 frames and the differences),
`rx_wait.py` (waiting for a press online).
