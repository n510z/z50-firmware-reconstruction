# GAPS-AND-ANSWERS — what could have been missed: questions and analysis (2026-11-06)

[Русская версия](gaps-and-answers.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\GAPS-AND-ANSWERS.md.

The task: "re-check yourself, ask questions about what you could have missed, and analyze
them; assemble a BIN from the sources so that the Nikon emulator reads it as the original one;
do not present a substitution as the result". Below — the found omissions (including those
that came to light DURING the proof), their analysis and what was done.

## Found and fixed omissions

1. **Stale files in the tree after a re-import.** The imports of intermediate runs
   (`--limit`, older thunk naming schemes) left files of the old names next to the new ones.
   *Analysis:* idempotent generation without cleaning is unsafe when the naming scheme changes.
   *Done:* a final `--fresh` re-import; `check_tree`: 47,052/47,052, 0 problems;
   the Makefile uses `--fresh`.

2. **The original's "memset" — in fact bzero.** The diff test exposed a 30/31 discrepancy.
   *Analysis:* the decompiled code of 0x10173018 takes (dst, n) and writes only zeros; the
   "memset" label in the blueprint was an approximation. Name ≠ behavior.
   *Done:* symbols/verified.json fixed; the diff reformulated honestly:
   the original's bzero(dst,n) ≡ my memset(dst,0,n) → 31/31.

3. **Mixed ARM/Thumb modes in EG.** The blueprint says "Thumb-2", but memcpy
   0x10172fb4 is ARM code (E92D4010), memset 0x10173018 is Thumb (4F F0 00 02).
   *Analysis:* the global "EG = Thumb" is wrong for a part of the functions; a call in the
   wrong mode = Invalid instruction.
   *Done:* in the verifier the mode is determined from the bytes and set per function;
   a remark added to PROOF-OF-WORKING and verified.json.

4. **The bootloader image size contract.** The first QEMU run: "Wrong Z50 C2.60
   main fingerprint". *Analysis over the model's sources:* the overlay replaces the
   stock check with Z50_RESEARCH_SHA256/Z50_RESEARCH_LENGTH requiring a size ≥ 31,404,090.
   *Done:* the image is padded with 0xFF to the flash partition size (erased flash —
   this is how the model itself describes the missing area; ZERO stock bytes),
   the identity is passed via env — as in boot_z50.research_env().

5. **The QEMU DLL dependency.** qemu-system-arm.exe without the emulator toolchain's PATH
   fails silently (STATUS_DLL_NOT_FOUND, rc=0xC0000135).
   *Done:* PATH = emulator/.toolchain/msys64/mingw64/bin — as in boot_z50.py.

6. **The signatures of functions.jsonl are unreliable.** The prototypes from them conflicted
   with the bodies (the default `undefined FUN_x(void)`).
   *Done:* the prototypes are taken from the definition line in the decompiled code itself.

7. **C keywords as RTTI names.** A function named `default` broke the compilation
   of the prototypes and the calls.
   *Done:* a sanitizer + an end-to-end replacement of invalid names (safe: local
   variables cannot be keywords); thunk names canonicalized by their own address.

## Open questions (honestly unresolved — and why)

8. **A full camera boot from 100% sources — not achieved.** What is missing
   (fundamentally, not out of "laziness"): the T-Kernel core body (outside EG), the sensor
   driver blob and calibrations (NOR), a typed export of the Hydra data for compiling
   the 44,541 auto-functions, the hardware IP blocks as hardware. In exchange, the provable
   was done: the image assembled from the sources is executed by the model and itself
   confirms 16 contracts; memcpy/bzero are differentially equivalent to the original (62/62).

9. **The cc-check of the auto-tree is 29%.** Limited by the absence of data types (they are in
   the Hydra DB, not in the export). The growth path: a datatypes export from Hydra → typing
   DAT_* → compiling whole modules.

10. **The physical camera is not involved** (by the project's ethics and the camera
    owner's rules). Pyramid: Unicorn → QEMU → camera (at the camera owner's discretion).

11. **The curated layer is small (9 files).** The growth is mechanical: a contract from
    the verified reports → firmware/src/<module>.c → a test in selftest.c →
    `make verify`. Every new test automatically goes through the QEMU proof.

## Answer to the camera owner's main question

"The emulator reads it as the original one" — yes, in the exact sense: the model accepts
the image by the same path as the stock/S builds (the same machine, the same loader
0x10020000, the same identity mechanism, the same GDB-RSP control), executes it
natively, and the execution reaches the given contract (a checkpoint + all tests).
This is not a substitution: not a single stock byte is in the image — only the output
of ARM GCC 15.2.1 from the firmware/ files (the composition in manifest.built_from, verifiable
by rebuilding `make image`; the SHA changes on any change of the sources).
