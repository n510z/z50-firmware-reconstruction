# PROOF-OF-WORKING — proof that the sources work (2026-11-06)

[Русская версия](proof-of-working.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\PROOF-OF-WORKING.md.

Tags (the tags of the original are given in Latin form): [S] — a fact from the image statics (disassembly/decompiled code); [К] — a fact from a camera session (Sxx/sxx is the session or build number); [Q] — a fact executed in QEMU; [К/S] — confirmed both by the camera and by statics.
## What is proven and by what

The goal: to assemble the firmware **from the reconstructed sources** and show that
the Nikon platform model executes it as the original one. The stock image was
**not used by a single byte** — see the composition below.

### Artifact: `build/EG-RECON.BIN`

- Assembled by `tools/build_image.py` from **only** the sources:
  - `firmware/image/start.S` — the ARM vector line at 0x10020000 (the stock scheme:
    the CPU starts in ARM mode; the stock has 0xEA002F20 = `B +0xBC80` [STATIC], we have
    0xEA000006 = `B arm_entry`), a switch to Thumb, parking CPU1 (SMP, the lesson of S19);
  - `firmware/image/selftest.c` — 16 selftests, each checks a contract from the
    sessions S0–S111 with a mark of the evidence class;
  - `firmware/src/lib/mem.c` — memcpy/memset (a reconstruction of 0x10172fb4/0x10173018);
  - `firmware/image/stubs.c` — a test duplicate of settings_get_u32 (the real body
    is outside EG; marked as NOT firmware code).
- 1912 bytes of code + 0xFF up to 31,404,090 (the size of the EG flash partition; the
  bootloader contract of the model `Z50_RESEARCH_LENGTH >= 31404090` [STATIC, prepare_z50.py]).
  0xFF = erased flash — the model itself defines the missing flash as
  erased_ff. **The bytes of the stock EG are not included.**
- sha256: see `build/EG-RECON-manifest.json`; the tool: xPack ARM GCC 15.2.1
  (`.toolchain/`, installed by `tools/fetch_toolchain` — a plain curl+unzip).

### Proof 1 — Unicorn selftest: PASS 16/16

`tools/verify_recon.py selftest` → `build/recon-verify-selftest.json`:
the image is loaded at 0x10020000 (Cortex-A15, as in the emulator harness
`tools/z50_native.py`), the entry is executed from the ARM vector to recon_checkpoint,
the `recon_results` structure is read: magic 0x5245434F, passed=16, failed=0.

The tests (all the contracts [CAM]/[QEMU]/[STATIC] from the blueprint): memcpy/memset at odd
sizes 0..300; the resizer steps 1/1.4/1.4/3.3/2.2/1.7/5.13/8.8/5.9/2 are allowed,
7 phases = refusal [CAM S53]; the frame size 4000×2268×1.5 = 0xcfa440 (a literal of the image
0x101247ac) [CAM/STATIC]; the ch8 window 4K 308/3174 [CAM S48]; an odd window start 31 →
refusal, an even 32 → ok [CAM S49/S50]; the pasp fix only for open-gate [QEMU s57];
the bitrate ceiling 160 [CAM]; the 0x2016 block outside the whitelist always [CAM S86]; EG/RAM/
capture/IMP allowed, the sensor 0x2c0a0800 — no; the gate 0x158e==1 [CAM S70R+].

### Proof 2 — differential equivalence with the original: PASS 62/62

`tools/verify_recon.py diff` → `build/recon-verify-diff.json`:
memcpy from **the original stock EG** (0x10172fb4, ARM [STATIC]) against the memcpy from
my sources; the original's memset (0x10173018, Thumb [STATIC] — refined: it is
bzero(dst,n), 2 arguments, a fill with zero) against my memset(dst,0,n).
31 fuzz cases per function (0..512 bytes, the boundaries 1/2/3/4/8/16/31/32/33/64/…),
deterministic data. The memory content **matches in 62/62**.

A discovery along the way: the decompiled "memset" is bzero; the symbol map has been fixed
(symbols/verified.json). The instruction modes were taken from the first bytes
(E92D4010=ARM, 4F F0 00 02=Thumb).

### Proof 3 — the project's native QEMU: PASS

`tools/qemu_recon_evidence.py` → `build/qemu-evidence/qemu-recon.json`:
the same procedure as the project's `boot_z50.py` (the nikon-z50-display machine, 2×Cortex-A15,
the loader 0x10020000 for both CPUs, icount shift=6, GDB-RSP; the identity of the image —
via Z50_RESEARCH_SHA256/LENGTH, as in boot_z50.research_env).

- A breakpoint at recon_checkpoint (0x10020770) → **checkpoint_reached: true**,
  the PC matched.
- Via GDB-RSP the recon_results was read: **16/16 ok, failed=0**.

That is, the Nikon emulator accepted the image assembled from the sources, executed it
with native Cortex-A15 instructions, and the code itself confirmed the correctness of all
the reconstructed contracts. Reproduction: `make verify`.

## What this proof does NOT cover (honestly)

1. **A full camera boot from 100% sources** — impossible today: the core
   of T-Kernel lies outside EG, the sensor blob/calibrations are in NOR, the 44,541 functions
   of the auto-tree do not compile without an export of the Hydra data types (DAT_ without
   types), the hardware IP blocks (encoder/ISP/TG) — register contracts only.
2. **Byte-level equivalence** — not pursued: the compiler is a different one
   (GCC 15 vs the native one); semantic equivalence (behavior) is proven,
   not byte-for-byte.
3. **The physical camera** — not required for this proof and not
   touched; the project's verification pyramid: Unicorn → QEMU → camera
   (the user only).
4. The path to a "complete firmware from the sources" is described in [RECONSTRUCTION-STATUS.md](reconstruction-status.md)
   (a datatypes export from Hydra → compiling the auto-modules → growing
   the curated layer). Adding each new function to the image = 1 file +
   1 call in selftest.
