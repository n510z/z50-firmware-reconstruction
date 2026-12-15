# Release: the EG-RECON research images

[Русская версия](README.ru.md)

The release contains four of our own build artifacts — two executable images and two ELF files
with symbols. This is **not Nikon firmware and not an update**: both images are built only from
the sources of this project and were executed exclusively in QEMU and Unicorn. **No file was
ever flashed onto a camera, and they must not be flashed.** Stock Nikon firmware is not part of
the release and is not distributed.

## Assets

| Asset | Size | SHA-256 | Built from |
|---|---|---|---|
| `EG-RECON.BIN` | 31 404 090 B | `14c370c6175eef121873424c641c5b9a984395dae3262c3a8af6d96e06b003dd` | [`image/start.S`](../image/start.S) + [`image/selftest.c`](../image/selftest.c) (+ [`src/lib/mem.c`](../src/lib/mem.c)); 3 440 B of code |
| `EG-RECON-V2.BIN` | 31 404 090 B | `33d9905f4fd184518eda030915a9c9b9c8699fe3d0573e3b5e314b90c718aaae` | the official T-Kernel 2.0 kernel (T-License, built from sources) + the z50a15 port + `image/{start_v2.S, selftest.c, kernel_main.c}`; 85 104 B of code |
| `EG-RECON.elf` | see `SHA256SUMS.txt` | see `SHA256SUMS.txt` | the unstripped ELF of the v1 build; symbol addresses in [`EG-RECON-manifest.json`](../evidence/EG-RECON-manifest.json) |
| `EG-RECON-V2.elf` | see `SHA256SUMS.txt` | see `SHA256SUMS.txt` | the unstripped ELF of the v2 build; symbol addresses in [`EG-RECON-V2-manifest.json`](../evidence/EG-RECON-V2-manifest.json) |

Build toolchain: GNU Arm Embedded 15.2.1. Both `.BIN` files are padded with `0xFF` to the full
EG flash partition size (31 404 090 B) — that is the **loader contract** (the stock reads
erased flash as `0xFF`); this is why files with a few dozen kilobytes of code look so large.

## What is proven and what is not

Proven (reports in [../evidence/README.md](../evidence/README.md)):

- `EG-RECON.BIN` in QEMU (`nikon-z50-display`, `-smp 2`): loads, executes, checkpoint
  `0x1002084c` reached, **19/19 self-tests** [QEMU];
- `EG-RECON-V2.BIN` in QEMU: self-tests **19/19** and OS tests of the stock T-Kernel 2.0
  kernel **13/13** (magic `KRN1`); the `svc#6` journal: 12 stock kernel calls issued from our
  code [QEMU];
- Unicorn: `memcpy`/`memset` — **62/62** fuzz cases byte-in-byte against the original EG;
  5 pure functions — **2692/2692** cases [UNI].

Not proven, never attempted:

- execution on a physical camera — **nothing was verified on hardware**;
- byte-exact equivalence with the stock EG module — impossible in principle (the honest frame,
  root README);
- interaction with the real camera hardware (sensor, display, power) — out of scope for these
  builds.

## Warnings

- **DO NOT FLASH onto a camera.** The image is sized to the full EG flash partition: flashing
  such a file would overwrite the entire EG module of the stock firmware. The
  hardware-safe path for camera modification is "stock + patch layer", see the
  z50-firmware-re repository.
- Both images are research artifacts: they are meant to be loaded into the QEMU model (the
  generic loader at `0x10020000`) and verified via GDB RSP (`recon_results`, `kernel_results`,
  `recon_checkpoint`). To reproduce: `make image && make verify` at the repository root
  ([../README.md](../README.md)).
- The ELF files are published for debugging (symbols, addresses); rebuilding them is easier
  than trusting someone else's binaries — the manifests with SHA-256 live in
  [../evidence/](../evidence/README.md).

## Provenance

workspace: Z:\proshivka\firewere\build (local only) — the EG-RECON-manifest.json and EG-RECON-V2-manifest.json manifests, 2026-11-08…2026-11-12
