# Code map: src/, include/, image/, platform/

[Русская версия](code-map.ru.md)

A file-by-file map of the curated reconstruction of the EG module of the Nikon Z50 C2.60
firmware: what each file reconstructs, which verified contracts (the addresses of the
originals) its header declares, and the current status. The statuses are taken from the file
headers; the headers keep their own local status words ([S], [К], [ГИПОТЕЗА]…), translated in
these tables into the collection-wide tags — legend in the root
[README](../README.md). Addresses are the addresses of the originals in the stock image (the
EG module loads at `0x10020000`). The self-test numbers come from
[../evidence/README.md](../evidence/README.md).

## src/ — curated C (19 files)

| File | What it reconstructs | Contract addresses (from the header) | Status / self-test |
|---|---|---|---|
| [`apps/snake/snake_app.c`](../src/apps/snake/snake_app.c) | the SNAKE.NKA application entry for the SD loader ([`fw/app_api.h`](../include/fw/app_api.h)): polling the MCU button snapshot, mapping to `KEY_*`, drawing into the GUI overlay | — | [HYP] — never run in QEMU or on a camera; camera plan [PLANNED] |
| [`apps/snake/snake_core.c`](../src/apps/snake/snake_core.c) | the portable snake game core + rendering into overlay 0x107 (YUV422 + alpha) | — | host gcc ([`tools/test_snake_host.py`](../tools/test_snake_host.py)); included in NKA1 and EG-RECON-V2 |
| [`boot/boot.c`](../src/boot/boot.c) | service registration at boot and the firmware module map | boot registrar `0x102f8904`, group selector `0x102f8a18`, PTP operation table `0x11387fe0` | [STATIC]/[QEMU] |
| [`drivers/imp_tiles.c`](../src/drivers/imp_tiles.c) | IMP tile computation: `desc{+0 type, +4 W}`, dual, 5 output u16 | `imp_tiles_compute 0x100bc20a` | [STATIC]; Unicorn diff 64/64 |
| [`drivers/resizer.c`](../src/drivers/resizer.c) | application of the polyphase resizer T1/T2 tables (horizontal/vertical) | `0x100c9254`, `0x10100efa`, `0x10100f24`, `resizer_t1_write 0x10115578`, `resizer_t2_write 0x10115704` | laws [CAM]; model [QEMU] |
| [`drivers/resizer_stage.c`](../src/drivers/resizer_stage.c) | the resizer stage dispatcher: record selection, scale parameters, register programming via runtime stubs | `0x100c9254`, `0x10100efa`, `0x10100f24`, `0x100e3f36`, `0x100e3f44`, `stage_dims_prepare 0x100cb018`, `0x100e3f50`, `0x100e3f5a` | [STATIC]; t1/t2 diffs 90+90 |
| [`drivers/sensor_mode.c`](../src/drivers/sensor_mode.c) | sensor mode selection (0..23) and the ch8 serial channel (port `0x2c0a0800`) | `0x1010d050`, `0x1011e0cc`, `0x1011b8e6`, `0x1011b74c`, `0x100e4866`, `tg_config_write 0x100d97bc` | chain [CAM] (S22) |
| [`drivers/sensor_request.c`](../src/drivers/sensor_request.c) | the sensor request-type builder (classes 0..11), a pure function | `sensor_request_type_build 0x1011e0cc` | [STATIC]; Unicorn diff 2160/2160 |
| [`drivers/soc_regs.c`](../src/drivers/soc_regs.c) | the canonical MMIO-block map of the EG SoC (the "block → purpose → who writes" table) | the descriptor table inside the file | [STATIC]/[QEMU]/[CAM]; the specification for v2 drivers |
| [`kernel/tk_syscalls.c`](../src/kernel/tk_syscalls.c) | a readable table of the T-Kernel syscall wrappers (loading r0..r3 + `svc #6`; the −6 rule); the call bodies live outside the EG module and are not recoverable | `tk_chg_slt 0x10035e70` (lesson S26) and the whole wrapper table `0x10035xxx…0x10036xxx` | [STATIC]; generated from the svc map |
| [`lib/fileapi.c`](../src/lib/fileapi.c) | the FAT/SD file API (open/write/close) | `file_path_open 0x102e3642`, `file_open 0x102e3646`, `file_write 0x102924fa`, `file_close 0x102e36d2` | [STATIC]; lesson S26 about the allocator |
| [`lib/mem.c`](../src/lib/mem.c) | libc: memcpy/memset/heap (a portable reconstruction of the semantics) | `memcpy 0x10172fb4`, `memset 0x10173018`, `malloc 0x10172348`, `free 0x1017235a` | [UNI] diff 62/62 |
| [`lib/stage_dims.c`](../src/lib/stage_dims.c) | the resizer stage scale words (>>3, min 0x100, cap) | `stage_dims_prepare 0x100cb018` | [STATIC]; Unicorn diff 288/288 |
| [`lib/stage_select.c`](../src/lib/stage_select.c) | stage record selection: the TBB mode filter + select for T1/T2 | `0x10100ecc`, `0x10100efa`, `0x10100f24`; tables `0x1136e4dc`, `0x1136e564` | [STATIC]; diffs 90+90 |
| [`services/capture_fsm.c`](../src/services/capture_fsm.c) | the capture finite-state machine, frame completion, delayed stop (module 101f — the live-view blocker in emulation) | `0x100c7568`, dispatchers `0x101165e0`, `0x100793a1`, unit masks `0x11368a68`, FSM FE `0xc18db25c` | [STATIC]/[QEMU] |
| [`services/imp_job.c`](../src/services/imp_job.c) | the IMP job service: acquire/run/wait, the `0x4218xxxx` message protocol, the IMP0/IMP1 flags | `imp_acquire 0x100e211a`, `imp_run 0x100e1718`, `imp_wait 0x100e1512`, `0x101165e0` | [STATIC] |
| [`services/movie_rec.c`](../src/services/movie_rec.c) | the movie service (recording start/stop) and the MOV muxer (ftyp/moov/mdat, colr/gama) | `0x10297662`, `0x1014cdb6`, `0x100ac084`, avc1 writers `0x102c23c4`, `0x102c2506`, `0x102c2700`, `0x102c2708` | [STATIC]; pasp hack [QEMU] byte-in-byte |
| [`services/playback.c`](../src/services/playback.c) | the playback→resizer-preview-path contract (the P4 mechanics, the null stub) | master stage configurator `FUN_100c95f4`, `0x100c9254`; stub fill `0x0E900000` | [CAM]/[STATIC]; patch candidate B — [PLANNED] |
| [`services/ptp_debug.c`](../src/services/ptp_debug.c) | the PTP debug service channel (94FD/FE/FF), the address whitelist | table `0x11387fe0`, sub-commands `0x1138a154`, lookup `0x10347d70`, `settings_get_u32 0x10172412` | rules [CAM] |

## include/ — headers (15 files)

| File | What it reconstructs | Contract addresses (from the header) | Status |
|---|---|---|---|
| [`ghidra_types.h`](../include/ghidra_types.h) | the types Ghidra used to write the decompilation (so the auto code compiles "as is") + MMIO access | — | [STATIC] |
| [`tk_defs.h`](../include/tk_defs.h) | autogenerated by `tools/gen_type_seed.py`: the T-Kernel types from the `tk_*` signatures | — | autogenerated; do not edit |
| [`apps/snake.h`](../include/apps/snake.h) | the snake game interface: a camera-agnostic core + the 0x107 overlay format | — | [STATIC]; the format is model-only [QEMU]; host test |
| [`fw/app_api.h`](../include/fw/app_api.h) | the SD application loader ABI (NKA1): the `app_api_t` table, CRC16, the NKAAPP task | the NKAAPP task (priority 0x26, 16 KB stack) | [CAM] — works on the camera, builds S138+ |
| [`fw/buffers.h`](../include/fw/buffers.h) | the buffer allocator, pools, IMP tiles, RAM objects | — | [STATIC] |
| [`fw/contexts.h`](../include/fw/contexts.h) | T-Kernel RAM objects, service contexts, scratch areas | — | [STATIC] |
| [`fw/exmcu.h`](../include/fw/exmcu.h) | the external MCU: packets, families, buttons (MCU frames over SPI) | — | [CAM] (E-01, 2026-11-09) |
| [`fw/messages.h`](../include/fw/messages.h) | message identifiers between services; delivery through runtime stubs | stubs `0x100e3fbe` and family | [STATIC] |
| [`fw/ptp.h`](../include/fw/ptp.h) | the USB/PTP stack: operation tables, the 94FD/FE/FF service channel | — | [STATIC]/[CAM] |
| [`fw/resizer_tables.h`](../include/fw/resizer_tables.h) | the polyphase resizer table structures T1/T2/T3 | — | [CAM]/[QEMU] |
| [`fw/sensor_modes.h`](../include/fw/sensor_modes.h) | sensor modes and request types; the full selection chain | `0x1010d050` → … → `0x100d97bc` | [CAM] (S22) |
| [`fw/touch.h`](../include/fw/touch.h) | the touchscreen: touch state in RAM (not via the MCU) | `0x101ac1f2`, `0x101ac340`, table `0x10646110` | [CAM] (E-02/E-03) |
| [`hw/hw_map.h`](../include/hw/hw_map.h) | the MMIO-block map of the SoC proven by the S0–S111 sessions | — | [CAM]/[QEMU]/[UNI]/[STATIC] |
| [`hw/hw_map_ext.h`](../include/hw/hw_map_ext.h) | MMIO blocks established after S112–S122 (+ USB dumps, the QEMU model) | — | [CAM]/[QEMU]/[STATIC] |
| [`tk/tkernel.h`](../include/tk/tkernel.h) | the T-Kernel layer: syscall wrappers and structures; the −6 rule | the `SMP T-Kernel Version 1.00.01` string @ `0x10052F49` | [STATIC]/[TRM]/[SPEC] |

## image/ — the buildable image (10 files)

| File | What it reconstructs | Contract addresses (from the header) | Status / self-test |
|---|---|---|---|
| [`kernel_libc.c`](../image/kernel_libc.c) | the sysmgr-layer replacement for the bare-metal z50a15 port: the SYSCONF/DEVCONF parser (a port of getcfn), the internal allocator, the T-Monitor minimum | — | [SDK] — derivative of T-Kernel 2.0 (T-License 2.0); executes in v2 [QEMU] |
| [`kernel_main.c`](../image/kernel_main.c) | the EG-RECON-V2 main task: 19 self-tests + OS tests of the stock `tk_*` calls (svc `0x80NNAA00`) + parking at the checkpoint | `recon_results` @ `0xc1800000`/`0xc1801c80`, `kernel_results` (the address comes from the linker) | [QEMU] 19/19 + 13/13 |
| [`recon.ld`](../image/recon.ld) | the v1 linking: EG ROM `0x10020000..0x12200000`, RAM `0xc1800000..0xc7a00000` | ARM entry at `0x10020000` | [STATIC]; stock fact `0xEA002F20` |
| [`recon_v2.ld`](../image/recon_v2.ld) | the v2 linking (+ SCArea `0xc3700000`) | entry `0x10020000`, VBAR → the kernel table | [STATIC] |
| [`selftest.c`](../image/selftest.c) | 19 self-tests of the contracts of sessions S0–S111; the result goes to `recon_results` (RAM) | v1 checkpoint `0x1002084c` | [UNI]/[QEMU] 19/19 |
| [`start.S`](../image/start.S) | the v1 entry: the ARM vector, the switch to Thumb, parking CPU1 (lesson S19) | the first stock bytes `20 2f 00 ea` @ `0x10020000` | [STATIC] |
| [`start_v2.S`](../image/start_v2.S) | the v2 entry: modes/stacks, VBAR to the kernel table, jump into `t_kernel_main()` | `0x10020000`; MPIDR bit 0 = CPU1 | [QEMU] |
| [`stubs.c`](../image/stubs.c) | test doubles for functions living outside the EG module (NOT firmware code) | `settings_get_u32 = 0x10172412` in the firmware | [STATIC] |
| [`tk_syslib.S`](../image/tk_syslib.S) | the z50a15 port syslib (disint/enaint) | — | [SDK] — derivative of T-License 2.0 |
| [`tk_wrappers.S`](../image/tk_wrappers.S) | syscall wrappers (svc 6): the stock wrapper frame + the lr-contract fix | `tk_get_tid 0x1003619c` etc. | [STATIC]; trace [QEMU] 2026-11-08 |

## platform/ (1 file)

| File | What it reconstructs | Contract addresses (from the header) | Status |
|---|---|---|---|
| [`linker.ld`](../platform/linker.ld) | the EG memory map: code `0x10020000–0x10560000` and `0x119e0000–0x11c00000`, data up to `0x119e0000`, RAM `0x80000000–0xbfffffff`, GIC `0x2c000000` (256 lines), 2 cores, Thumb-2; the append zone past the module end [CAM] | EG loads at `0x10020000`, size ~`0x1E00000`; CPU writes into the EG region are impossible (Data abort) | [CAM]/[QEMU]/[STATIC]; a byte-exact rebuild is impossible |

## Notes

- The statuses in the file headers are kept in their original form; the mapping to the
  collection tags: [S]→[STATIC], [К]→[CAM], [Q]→[QEMU], [U]→[UNI], [ГИПОТЕЗА]→[HYP].
- "Contract addresses" are the addresses of the originals in the stock image against which
  the Unicorn diffs or camera observations were made; the symbol addresses of our builds are
  in the manifests [../evidence/README.md](../evidence/README.md).
- The self-tests (`image/selftest.c`) check part of these contracts by execution: 19 tests
  against the expectations recorded in sessions S0–S111.

## Provenance

workspace: [EG reconstruction](../README.md) — the firmware/src, firmware/include, firmware/image, firmware/platform trees, series 2026-11-06…2026-11-13
