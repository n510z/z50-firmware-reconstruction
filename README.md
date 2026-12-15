# z50-firmware-reconstruction — a readable reconstruction of the Nikon Z50 firmware EG module

<!-- quick-start -->
## Проверка EG-RECON · Test EG-RECON

| Русский | English |
|---|---|
| Установите Python 3.12 и Arm GNU Toolchain. Добавьте `arm-none-eabi-gcc`, `objcopy` и `nm` с тем же префиксом в PATH. Проверено с GCC 15.2.1. | Install Python 3.12 and Arm GNU Toolchain. Put `arm-none-eabi-gcc`, `arm-none-eabi-objcopy` and `arm-none-eabi-nm` on PATH. Tested with GCC 15.2.1. |
| `build/EG-RECON.BIN` — тестовый образ для эмуляции. **Не устанавливайте на камеру.** Самотест в Unicorn должен вывести `PASS`. Для сравнения со штатным EG понадобится собственный оригинал. | `build/EG-RECON.BIN` is a test image for emulation. **Do not install it on a camera.** The Unicorn self-test should report `PASS`. Comparing against stock EG requires your own original image. |

**PowerShell · из корня проекта / from the repository root**

```powershell
py -3.12 -m pip install unicorn==2.1.4
py -3.12 tools/build_image.py
py -3.12 tools/verify_recon.py selftest
```

**RU** · [Что восстановлено](docs/reconstruction-status.ru.md) · [Проверка](docs/proof-of-working.ru.md) · [Карта исходников](docs/code-map.ru.md)

**EN** · [Reconstruction status](docs/reconstruction-status.md) · [Verification](docs/proof-of-working.md) · [Source map](docs/code-map.md)

[Опыты по теме / Related tests (reports in Russian)](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/isledovania/2026-12-04-emu-sources/README.md) · [Все 12 серий / All 12 series](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/isledovania/README.md)
<!-- /quick-start -->

[Русская версия](README.ru.md)

> **[Support the project](https://donatr.ee/zondst/)** · Development took nearly two months. Your support helps me continue researching the Nikon Z50, test new features on the camera and release updates.

A readable reconstruction of the EG module of the Nikon Z50 firmware (decoded image C2.60;
the EG module loads at `0x10020000`, SHA-256 of the stock image `57e834fa…`). The starting
point of the research series of 2026-11 is a complete Ghidra decompiled export (≈47 000
functions) produced from the authors' own firmware. The repository has three layers:
(1) **curated clean C** written against verified contracts ([`src/`](src/), [`image/`](image/)), (2) a **map of
contracts** with evidence classes in file headers and in [docs/code-map.md](docs/code-map.md),
(3) the **EG-RECON and EG-RECON-V2 images**, built only from sources and executed in QEMU and
Unicorn — the reports with the numbers live in [evidence/README.md](evidence/README.md).

> The C code is a reconstruction. A byte-exact rebuild of the original EG has not been demonstrated.
> Nothing from this repository **was ever flashed onto a camera**: the EG-RECON images ran only
> in QEMU (self-tests) and Unicorn (differential checks). The images are padded with `0xFF` to
> the full EG flash partition size — that is the loader contract (the stock reads erased flash
> as `0xFF`) — which is why the files are so large: 31 404 090 bytes for 3 440 bytes (v1) and
> 85 104 bytes (v2) of code. **These images must never be flashed onto a camera.**

> ⚠️ **Safety.** This repository is not a firmware and not an update. Stock Nikon firmware is
> not included in the repository in any form and is not distributed. Hardware work on the
> camera in this series follows a different path — "stock + patch layer" (see z50-firmware-re);
> "dead" code in the decompilation can look alive, every change is checked against the
> disassembly and traces; the `0x2016` block is never touched, no 180+ Mbit/s bitrate sweeps
> are performed.

## Status

Confirmed by execution (the `nikon-z50-display` QEMU model from z50-qemu-emulator; **nothing**
was verified on a physical camera):

- EG-RECON.BIN, built **only from sources** (3 440 bytes of code), in QEMU: checkpoint
  `0x1002084c` reached, **19/19 self-tests** [QEMU];
- EG-RECON-V2.BIN (the official T-Kernel 2.0 kernel built from sources + our main):
  self-tests **19/19** and kernel OS tests **13/13** (tasks/flags/delays through the stock
  `svc #6` ABI) [QEMU];
- Unicorn: `memcpy`/`memset` are byte-in-byte equivalent to the original EG on **62/62**
  fuzz cases; 5 pure functions (`imp_tiles_compute`, `stage_dims_prepare`,
  `sensor_request_type_build`, `resizer_stage_t1_select`, `resizer_stage_t2_select`) —
  **2692/2692** cases [UNI];
- [per-file checks](evidence/cc-perfile.summary.json) without linking the tree: **51 615/51 615** files (100.0 %), [ARM926](evidence/cc-perfile-arm926.summary.json) —
  **6338/6359** (99.67 %) [STATIC].

Never executed on a camera: the EG-RECON* images themselves, any code from [`image/`](image/) as a
firmware replacement, the [`src/apps/snake/snake_app.c`](src/apps/snake/snake_app.c) application ([HYP] — never run in QEMU
or on a camera; the game core is tested by host gcc), the P4 patch candidate ([PLANNED]).
Camera facts (the [CAM] tag) come from the S0–S111 sessions and later ones (E-01…E-04) and are
recorded in file headers and in [`docs/`](docs/); the source files keep their own local status words.

A discrepancy worth knowing: the headers of several sources and the name of the kernel port
(`z50a15`) show that the reconstruction project assumed a "Cortex-A15". Later hardware probes
([z50-cpu-perf](https://github.com/n510z/z50-cpu-perf/blob/main/README.md), tag [CAM]) showed **2 × Cortex-A7 r0p5**
(`MIDR=410FC075`, 400 MHz) for the main pair of cores. The sources are left as written (the
historical part of the project): read "Cortex-A15" there as the assumption of that time.

### Status legend

| Tag | Meaning |
|---|---|
| `[CAM]` | confirmed on the physical camera (log lines, files, photos) |
| `[QEMU]` | executed by code (stock or source-built) in QEMU |
| `[UNI]` | executed in Unicorn / host stand with stub services |
| `[STATIC]` | derived from image bytes / disassembly / decompiled C — not executed |
| `[HYP]` | hypothesis, unverified |
| `[PLANNED]` | planned, not done |
| `[TRM]` | documentation evidence (ARM TRM) |
| `[SDK]` | evidence from official SDK sources (T-Kernel 2.0) |
| `[SPEC]` | local tag of this repository's documents: per the official specification |
| `[UNKNOWN]` | unknown |
| `[EMU]` | model only: Unicorn / QEMU / test stand |
| `[SYNTH]` | synthetic data, not from the camera |
| `[SEND]` | the "sender" marker of the message table ([`docs/messages`](docs/messages.md)) — not an evidence class |

## Repository map

| Path | Contents |
|---|---|
| [`src/`](src/) · [guide](docs/code-map.md) | curated C: T-Kernel wrappers, drivers (sensor, resizer, IMP), services (capture, movie, playback, PTP), lib, applications |
| [`include/`](include/) · [guide](docs/code-map.md) | headers: MMIO map ([`hw/`](include/hw/)), firmware contracts ([`fw/`](include/fw/)), T-Kernel ([`tk/`](include/tk/)), autogeneration ([`tk_defs.h`](include/tk_defs.h)) |
| [`image/`](image/) · [guide](docs/code-map.md) | the buildable image: entry ([`start.S`](image/start.S), [`start_v2.S`](image/start_v2.S)), self-tests, v2 main, linker scripts |
| [`platform/linker.ld`](platform/linker.ld) · [guide](docs/code-map.md) | EG memory map for the from-sources build |
| [`docs/code-map.md`](docs/code-map.md) | code map: file → what it reconstructs → contracts → status |
| [`docs/`](docs/) · [guide](docs/code-map.md) | 26 documents of the research series (the bilingual [`docs/`](docs/) index is in preparation) |
| [`evidence/`](evidence/README.md) | verification reports: image manifests, QEMU/Unicorn runs, cc-check, ARM926 maps |
| [`tools/`](tools/README.md) | scripts: image builds, verification, QEMU runs, ARM926 naming, TRON specification downloads |
| [`release/`](release/README.md) | GitHub Release descriptions: the EG-RECON*.BIN and `.elf` images (the files themselves live in the Release, not in the tree) |
| [`Makefile`](Makefile) | targets: image, verify, symbols, import, check, cccheck, srccheck, elf, stats, clean |
| [`verify.cmd`](verify.cmd) | the proof in one command: build → Unicorn → QEMU |

## How to build, and what feeds the pipeline

Build and proof (verified with GNU Arm Embedded 15.2.1, Python 3, Unicorn):

```bash
make image     # build/EG-RECON.BIN from image/ + src/lib/mem.c (tools/build_image.py)
make verify    # Unicorn: selftest → memcpy/memset diff → per-function diff → QEMU run
```

or in one command on Windows: [`verify.cmd`](verify.cmd). The QEMU step needs the `nikon-z50-display`
model from the z50-qemu-emulator repository (see "Related repositories"). Some scripts import
the helper modules `paths`/`tools`/`rsp` from the authors' workspace — they are not part of
this repository (per-script details: [tools/README.md](tools/README.md)).

The decompiled tree (`firmware/auto` — a Ghidra export) is **not** part of the repository and
is not distributed: the pipeline is fed by a Ghidra export of **your own** firmware:

```bash
make symbols        # symbol map
make import         # split the Ghidra export into modules
make check          # structural check of the tree
make cccheck N=500  # compilation sample of the tree
```

These targets call the scripts from the `GHIDRA_TOOLS` directory (default
`../z50-ghidra/scripts`, the z50-ghidra repository; override the variable to change). The
official T-Kernel 2.0 sources (`third_party/tkernel_2`) are not included either — they are
needed only to build EG-RECON-V2 ([`tools/build_kernel_image.py`](tools/build_kernel_image.py); links in
"License and rights").

## Related repositories

- [z50-open-gate](https://github.com/n510z/z50-open-gate/blob/main/README.md) — Open Gate 3840×2560 and video LUTs; for this reconstruction: movie-muxer and `pasp` tag contracts.
- [z50-linux](https://github.com/n510z/z50-linux/blob/main/README.md) — a Linux port for the Z50: an independent check of the platform with the same means.
- [z50-qemu-emulator](https://github.com/n510z/z50-qemu-emulator/blob/main/README.md) — the `nikon-z50-display` QEMU model: this is where the EG-RECON images run.
- [z50-sapp](https://github.com/n510z/z50-sapp/blob/main/README.md) — rescuing a bricked camera through the service menu; the safety net of the series.
- [z50-firmware-re](https://github.com/n510z/z50-firmware-re/blob/main/README.md) — reference on the firmware layout (container, XOR keys, module pipeline, USB debugging): the basis of the hardware-safe "stock + patches" path.
- [z50-ghidra](https://github.com/n510z/z50-firmware-re/blob/main/z50-ghidra/README.md) — Ghidra scripts, indexes and symbol maps: the shared pipeline (`GHIDRA_TOOLS`).
- [z50-apps-menu](https://github.com/n510z/z50-apps-menu/blob/main/README.md) — the menu engine and launching applications from the SD card (NKA): the ABI is described in [`include/fw/app_api.h`](include/fw/app_api.h).
- [z50-h264-codec](https://github.com/n510z/z50-h264-codec/blob/main/README.md) — the protocol of the hardware H.264 codec (block `0x24070000`).
- [z50-cpu-perf](https://github.com/n510z/z50-cpu-perf/blob/main/README.md) — CPU and performance: clock tree, SD limits, acceleration candidates.
- [nikon-research-landscape](https://github.com/n510z/z50-open-gate/blob/main/collection/nikon-research-landscape/README.md) — mirror and index of external Nikon/Sony research.

## Credits

- TRON Forum — the T-Kernel 2.0 / SMP T-Kernel specifications and sources (T-License 2.0);
  the kernel in the stock image was identified against them (the
  `SMP T-Kernel Version 1.00.01` string @ `0x10052F49`).
- The Ghidra and QEMU projects — decompilation and the platform model.
- The authors of the open-source trees identified inside ARM926 by strings (iperf 2.0.2,
  WFA DUT) — see [`docs/third-party-sources.ru.md`](docs/third-party-sources.ru.md).
- The participants of the S0–S111 camera sessions and the E-01…E-04 experiments.

## License and rights

This repository is published under a free license, **GNU GPL v3.0 or later**
(`GPL-3.0-or-later`); the license text is the [LICENSE](LICENSE) file in the
repository root. The license covers the own materials: the curated sources in
[`src/`](src/), the headers in [`include/`](include/), the documentation, the pipeline tools and the
own EG-RECON image builds. Files in this repository carry the "Reconstruction
project — Nikon Z50 C2.60" header and keep it; no SPDX identifiers are set in
the files — files without their own SPDX header are covered by the repository
license.

Files that carry another license keep it and are not relicensed:

| Files | License | Origin |
| --- | --- | --- |
| [`image/kernel_libc.c`](image/kernel_libc.c), [`image/tk_syslib.S`](image/tk_syslib.S) (the `z50a15` port) | T-License 2.0 | derivative works of the T-Kernel 2.0 sources (TRON Forum) |

A built image containing these files keeps **T-License 2.0** for those parts; they
are not relicensed. T-Kernel and T-Engine are designations of the TRON Forum. The
third-party specifications and sources themselves (T-Kernel, T-Monitor, T2EX;
TRON Forum, T-License) are **not included** — links only:
[docs/tkernel2-manual.md](docs/tkernel2-manual.md) (our own handbook
cataloguing those documents) and [`tools/tron_fetch.py`](tools/tron_fetch.py) (downloads the PDFs from
tron.org).

- Stock Nikon firmware is not included in the repository in any form; function names
  are research annotations, not Nikon's original names.

Anyone reusing the materials must name this repository and the original
repositories and projects listed in the Credits section.

## Provenance

workspace: Z:\proshivka\firewere — the original reconstruction project (README, src, image, tools; series of 2026-11)
workspace: [`emulator`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) — the nikon-z50-display QEMU model and the proof runs
workspace: Z:\proshivka\github\z50-ghidra (local only) — the shared Ghidra pipeline (scripts/, the GHIDRA_TOOLS targets)
