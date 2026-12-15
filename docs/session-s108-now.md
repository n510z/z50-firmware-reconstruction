# SESSION-S108-NOW — what to capture from the current S108 firmware right now

[Русская версия](session-s108-now.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\SESSION-S108-NOW.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/SESSION-S108-NOW.md), 2026-11-07.

Tags (the tags of the original are given in Latin form): [CAM] — a fact from a camera session; [CAM S22] — from camera session S22.
Date: 2026-11-07. The base: on the camera S108 (open gate, the USB debug FEE0/FEE2/FEE3/FEE5/FEE6,
the video-mode gate 0x158e). The extensions of the PC tools (NOT the firmware):
`calibration` now captures **all 8 blob2 blocks**, the **imp-deep** profile added
(IMP +0x000..+0x7ff, the out-channel, channel-2) — inside the whitelist.

## What S108 GIVES without a re-flash

| Goal | Profile/command | What we get |
|---|---|---|
| **The sensor blob: 24 modes** | `z50_debug.py capture --profile calibration` | the full 0x50 records of all the modes [CAM S22] |
| **The blob2 calibrations: all 8 req** | the same | 8×0x5860 bytes of the per-column black level |
| **P1 (partially)** | `--profile imp-deep` at a 4K recording and at 3280 | IMP +0x400..+0x7ff, the out-channel, channel-2 → the search for the final scaler |
| **P4 (a probe)** | FEE1/FEE2 in the playback mode | whether the gate is open in playback (unknown — cheap to check) |
| The base/identity | `z50_probe.py info` + FEE1 | 73 operations, the SHA, the gate flag |

## What S108 does NOT give (other builds are needed)

- The ch8 sensor command log (P7: 1080p60/100/120) → the S48-diag build.
- The 0x2020xxxx blocks and the encoder 0x2407xxxx (the full P1) → a new build with a whitelist.
- The FEE7 NOR dump → now a LOW priority: the modes and blob2 are already in RAM!

## The session scenario (the owner: connect the camera via USB, MTP/PTP, powered on)

```
# 0. identity (the photo mode is safe)
python tools/z50_usb/z50_probe.py info

# 1. Switch the camera to video 4K30 (no recording), give it 3 s
python tools/z50_usb/z50_debug.py capture --profile calibration --label s108-calibration-4k
python tools/z50_usb/z50_debug.py capture --profile imp-deep --label s108-impdeep-4k-idle

# 2. Start a 4K 29.97 recording (~5 s), during the recording:
python tools/z50_usb/z50_debug.py capture --profile imp-deep --label s108-impdeep-4k-rec
# stop the recording

# 3. The same at open-gate 3280 (the S108 mode): video → recording → during it:
python tools/z50_usb/z50_debug.py capture --profile imp-deep --label s108-impdeep-3280-rec

# 4. (the P4 probe) The playback mode of a wide clip → try:
python tools/z50_usb/z50_debug.py capture --profile quick --label s108-playback-probe
#   (if the gate is closed — we will see a refusal in the report, which is also a result)
```

The results: `reports/usb-captures/<timestamp>-<label>/` (snapshot.json + .bin + audit).
The artifacts → `hardware-evidence/camera/` + an analysis with the class [CAM].
