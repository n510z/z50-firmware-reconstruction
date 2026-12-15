# TREE-MAP — how the tree maps onto the EG address space

[Русская версия](tree-map.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\TREE-MAP.md.

Tags (the tags of the original are given in Latin form): [S] — a fact from statics (the decompiled code/disassembly); [К] — a fact from a camera session (Sxx is the session number); [Q] — executed/verified in QEMU; [U] — verified in Unicorn; v10 — the QEMU model v10.
Image: the decoded EG Z50 C2.60, base `0x10020000` (the file offset = the address − 0x10020000).
Code: `0x10020000–0x10560000` and `0x119e0000–0x11c00000`; the tables/data between them;
strings up to `0x11e0xxxx` [STATIC, the density of `bx lr`].

Module resolution for a function (tools/import_ghidra.py):
1. **micro-ranges** — exact zones from the verified sessions (46 entries);
2. **the address prefix** `0xXXXX` — module clusters (96 entries);
3. otherwise — `modules/gen/0xXXXX` (honest genericity).

## Top level

| Directory | Address regions | What is there |
|---|---|---|
| `firmware/auto/kernel/` | 0x1002–0x1005 | the T-Kernel core (wrappers, objects), the image start |
| `firmware/auto/lib/` | 0x1017 (+micro: heap/libc/cache/fileapi) | libc, cache operations, the file API, efiutils (String, LinkedList, Unaligned, DevicePath) |
| `firmware/auto/core/` | 0x100e, 0x102f | runtime stubs of the dispatchers, buffers, settings, the boot registrar |
| `firmware/auto/drivers/` | 0x1010/0x1011, 0x11a0+, 0x119e | the sensor, TG, RAW, the resizer, IMP, GPIO, shutter, lens, SD, the SoC drivers (I2C/UART/IPCU/CGN/AIC) |
| `firmware/auto/services/` | 0x1006–0x1054 | capture, videopipe, movie, the muxer, PTP, HDMI/display, storage, settings, network, lifeshare, playback, UI… |
| `firmware/auto/wireless/` | 0x11aa–0x11b9 | wlanapi, RBN, wfa, the client/server stack |
| `firmware/auto/modules/gen/` | the rest | clusters without verification |
| `firmware/src/` | — | curated modules (clean C per contracts) |
| `firmware/include/` | — | headers: MMIO, T-Kernel, structures |

## Verified micro-ranges (priority over the prefixes)

| Range | Module | Justification |
|---|---|---|
| 0x10268000–0x1026a000 | services/hdmi | the INT132/133 dispatchers of the 0x2016 block [QEMU S111] |
| 0x10115000–0x10117000 | drivers/videopipe | the writers of T1/T2/RAW/config [QEMU/STATIC] |
| 0x100e1000–0x100e3000 | services/imp | the IMP job service [STATIC] |
| 0x100e3800–0x100e4000 | core/runtime-stubs | the stubs 0x100e3f36/0x100e3f44/0x100e3fbe [STATIC] |
| 0x10069000–0x1006a000 | drivers/sensor | the serial ch8 FIFO 0x1006990c [STATIC] |
| 0x1010d000–0x1010e000 | drivers/sensor | the mode request entry 0x1010d050 [STATIC] |
| 0x1011b000–0x1011c000 | drivers/sensor | the blob2 selector, a copy of 0x50 from the blob [STATIC] |
| 0x102e3000–0x102e4000 | lib/fileapi | the FAT/SD API [STATIC] |
| 0x102f8000–0x102f9000 | boot/registrar | the boot registrar 0x102f8904 [STATIC/QEMU v10] |
| 0x10328000–0x10329000 | services/ptp | the 94FD/FE/FF sub-commands [CAM] |
| 0x10419000–0x1041a000 | services/ptp | the PTP transport [STATIC] |
| 0x102c2000–0x102c3000 | services/muxer | the MOV muxer, colr/gama/pasp [QEMU] |
| 0x101db000–0x101db100 | lib/cache | cache clean/inval/clean_inval [UNI] |
| 0x10172200–0x10172400 | lib/heap | malloc/free/heap_alloc_core [UNI] |
| 0x10172f00–0x10173060 | lib/libc | memcpy/memset [UNI] |
| 0x100bc000–0x100bd000 | services/imp | the tile calculation 0x100bc20a [STATIC] |
| 0x10168000–0x10169000 | services/display | the LV rectangles [CAM S105/S106] |
| 0x101e5000–0x101e6000 | services/kept-data | KeptData (open-gate-symbols.json) |
| … | see symbols/modules.json | 46 zones in total |

## Data (not functions)

The tables lie in `0x10560000–0x119e0000`: the resizer T1/T2/T3 (`0x1136e4dc/0x1136e564/0x1136e828`),
the buffer pools `0x1136a958`, the unit masks `0x11368a68`, the video sizes `0x1136b184`,
post-ISP `0x113691e0–80`, the PTP operations `0x11387fe0`, the sub-commands `0x1138a154`,
the encoder modes `0x106459cc`, the muxer templates `0x10645906/0x10645969`,
the sensor request table `0x119a9f2e`, DeviceInfo `0x11df7140+`.
The field structures — in `firmware/include/fw/*.h`.

## The curated layer (firmware/src)

| File | Contract | Proof |
|---|---|---|
| kernel/tk_syscalls.c | the table of svc wrappers (61) | tkernel-svc-wrappers.json [UNI/STATIC] |
| lib/mem.c | memcpy/memset/cache | the decompiled code of 0x10172fb4/0x10173018/0x101db0xx [UNI] |
| lib/fileapi.c | open/write/close | 0x102e3642/0x102924fa/0x102e36d2 [STATIC] |
| drivers/sensor_mode.c | the mode selection chain + ch8 | §6.1 [CAM S22/S46/S48–S50] |
| drivers/resizer.c | the application of T1/T2, the step laws | §8 [CAM/QEMU] |
| services/ptp_debug.c | 94FD/FE/FF, the whitelist, the gate | §11 [CAM] |
| services/movie_rec.c | start/stop, dual-IMP, the muxer | §7/§10 [CAM/QEMU/STATIC] |
| services/capture_fsm.c | the FSM, the frame completion | §7 item 9 [STATIC/QEMU] |
| boot/boot.c | the registrar of groups | 0x102f8904 [STATIC/QEMU v10] |
