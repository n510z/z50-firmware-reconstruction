# tools/ — the pipeline scripts of the EG reconstruction

[Русская версия](README.ru.md)

Scripts for building and verifying the EG-RECON images, QEMU runs, ARM926 function naming and
helper generators. No script contains stock Nikon firmware: everything operates on the sources
of this repository, on a Ghidra export of **your own** firmware, or on images built from these
sources. All of them run as `python tools/<name>.py` from the repository root (for [`arm926/`](arm926/) —
`python tools/arm926/<name>.py`). The run reports of the 2026-11 series live in
[../evidence/README.md](../evidence/README.md); the QEMU model `nikon-z50-display` is in the
z50-qemu-emulator repository.

## Image builds

| Script | Purpose | Dependencies (beyond stdlib) |
|---|---|---|
| [`build_image.py`](build_image.py) | builds `build/EG-RECON.BIN` **only from sources** ([`image/start.S`](../image/start.S) + [`image/selftest.c`](../image/selftest.c) + [`src/lib/mem.c`](../src/lib/mem.c)), pads with `0xFF` to the full EG flash partition size (loader contract), writes the manifest | ARM GCC in PATH |
| [`build_kernel_image.py`](build_kernel_image.py) | builds `EG-RECON-V2.BIN`: the official T-Kernel 2.0 kernel + the z50a15 port + `image/{start_v2.S,selftest.c,kernel_main.c}`; `third_party/tkernel_2` is not part of the repository — the sources are attached separately | ARM GCC; T-Kernel 2.0 sources (not included) |

## Verification (Unicorn and QEMU)

| Script | Purpose | Dependencies |
|---|---|---|
| [`verify_recon.py`](verify_recon.py) | verification of `EG-RECON.BIN` in Unicorn: `selftest` — self-tests via `recon_results`; `diff` — memcpy/memset against the original EG (62 fuzz cases); `diff-funcs` — byte-exact diffs of 5 pure functions (2692 cases) | pip: `unicorn`; workspace-only: `paths`, `tools`; for `diff`/`diff-funcs` a stock image in the workspace (not included) |
| [`qemu_recon_evidence.py`](qemu_recon_evidence.py) | loads `EG-RECON.BIN` into QEMU (`nikon-z50-display`, `-smp 2`) over GDB RSP, reads `recon_results` at checkpoint `0x1002084c` | workspace-only: `paths`, `rsp`; QEMU from z50-qemu-emulator |
| [`qemu_kernel_evidence.py`](qemu_kernel_evidence.py) | the same for `EG-RECON-V2.BIN`: reads `recon_results` (19 self-tests) and `kernel_results` (magic `KRN1`, kernel OS tests) | workspace-only: `paths`, `rsp`; QEMU |
| [`qemu_kernel_diag.py`](qemu_kernel_diag.py) | diagnostic run of v2: catches the stop point, prints GIC/CPU/register state | workspace-only: `paths`, `rsp` |
| [`qemu_kernel_step.py`](qemu_kernel_step.py) | catches a given point and single-steps from it | workspace-only: `paths`, `rsp` |
| [`qemu_kernel_step2.py`](qemu_kernel_step2.py) | continuation of the step diagnostics of the window between the svc return and l_retsvc | workspace-only: `paths`, `rsp` |
| [`qemu_kernel_trace.py`](qemu_kernel_trace.py) | trace of the first svc window of v2 (points call_entry / l_retsvc / fault zone) | workspace-only: `paths`, `rsp` |
| [`qemu_svc_journal.py`](qemu_svc_journal.py) | syscall journal of the **stock** EG in QEMU (stage 5) | workspace-only: `paths`, `rsp`; stock image (not included) |
| [`qemu_svc_journal_v2.py`](qemu_svc_journal_v2.py) | `svc#6` journal of our v2 image | workspace-only: `paths`, `rsp` |
| [`e04_island_probe.py`](e04_island_probe.py) | experiment E-04 (2026-11-09): read-only probing of stock static-data islands via gdbstub + hardware breakpoints | workspace-only: `session_z50` |

## ARM926 naming (`arm926/`)

| Script | Purpose | Dependencies |
|---|---|---|
| [`extract_payloads.py`](arm926/extract_payloads.py) | the payload that ARM926 passes to the other cores | stdlib |
| [`name_from_sources.py`](arm926/name_from_sources.py) | ARM926 function names by string matches against open-source trees (`third_party/` — not included) | stdlib |
| [`name_by_callgraph.py`](arm926/name_by_callgraph.py) | ARM926 function names via the call graph of open-source trees | stdlib |
| [`name_cam_api.py`](arm926/name_cam_api.py) | names of the 115 `CAM_*` commands of IPCU service 2 (output: [`../evidence/cam-api.md`](../evidence/cam-api.md)) | pip: `capstone`, `unicorn` |
| [`name_cam_main.py`](arm926/name_cam_main.py) | main-CPU names above `Arm926Cam_*` | workspace-only: `paths` |

## Diagnostics and patch skeletons (read-only on the camera unless stated otherwise)

| Script | Purpose | Dependencies |
|---|---|---|
| [`annotate_writers.py`](annotate_writers.py) | "register = value ← who writes": binding live camera values to code | workspace-only: `paths`, `tools` |
| [`p4_decode_null_records.py`](p4_decode_null_records.py) | decodes the null records (`0x0E900000`) in the P4 resizer tables | workspace-only: `paths`, `tools` |
| [`p4_value_validator.py`](p4_value_validator.py) | value-level P4 validator without a camera | workspace-only: `paths`, `tools` |
| [`patch_p4_playback.py`](patch_p4_playback.py) | P4 patch skeleton (playback-preview) for the stock EG — a "stock + patches" path tool; applied only after a camera trace | workspace-only: `paths`, `z30_extensions` |
| [`resizer_gen.py`](resizer_gen.py) | resizer-law validator + T2 record generator | workspace-only: `paths`, `tools` |
| [`test_snake_host.py`](test_snake_host.py) | snake game core test with host gcc, no camera (PPM frame) | workspace-only: `paths`, `tools` |
| [`msg_autoname.py`](msg_autoname.py) | auto-annotation of the message catalogue (489 messages) | stdlib |

## Kernel-port generators (for EG-RECON-V2)

| Script | Purpose | Dependencies |
|---|---|---|
| [`gen_kernel_conf.py`](gen_kernel_conf.py) | converts SYSCONF/DEVCONF to C (replaces the T-Kernel perl generator) | stdlib |
| [`gen_tk_offsets.py`](gen_tk_offsets.py) | TCB/CTXB offsets for the kernel assembler (`offset.h`) | stdlib |

## TRON Forum specifications

| Script | Purpose | Dependencies |
|---|---|---|
| [`tron_fetch.py`](tron_fetch.py) | downloads the specification PDFs from tron.org: live site first, Wayback Machine as fallback | stdlib; network |
| [`tron_fetch_retry.py`](tron_fetch_retry.py) | slow sequential retry of failed downloads (respects HTTP 429) | stdlib; network |
| [`tron_fetch_wayback.py`](tron_fetch_wayback.py) | fetches still-missing specifications from the Wayback Machine | stdlib; network |
| [`tron_pdf2txt.py`](tron_pdf2txt.py) | extracts the text of every PDF under `<root>/pdf` and `<root>/pdf_extra` into `<root>/txt`, plus an index; run: `python tools/tron_pdf2txt.py <root>` | pip: `pypdf` |

## Notes

- **workspace-only (not part of the repository):** the modules `paths`, `tools`, `rsp`,
  `session_z50`, `z30_extensions` — helper modules of the authors' workspace. The scripts
  that need them are listed in the tables; in a clean clone you will have to adapt them or
  provide your own equivalents.
- **The stock image** is needed only by the diff/journal scripts (`verify_recon.py diff`,
  `qemu_svc_journal.py`) — it is taken from your own firmware copy and is not part of the
  repository.
- No tool in this directory flashes anything onto a camera: execution happens in QEMU,
  Unicorn and host gcc only. The patch skeletons (`patch_p4_playback.py`) are specifications
  of "stock + patches" edits, see the z50-firmware-re repository.

## Provenance

workspace: [`firewere/tools`](https://github.com/n510z/z50-firmware-re/tree/main/z50-ghidra/scripts) — the script directory of the original project, series 2026-11-06…2026-11-10
workspace: [`emulator`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) — the nikon-z50-display QEMU model used by the qemu_* scripts
