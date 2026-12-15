# EXTERNAL-RESEARCH — what was found in the community for the Z50 EG (2026-11-07)

[Русская версия](external-research-2026-11-07.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\EXTERNAL-RESEARCH-2026-11-07.md.

Tags (the tags of the original are given in Latin form): [CAM] — a fact from a camera session; [QEMU] — executed/verified in QEMU; [UNI] — verified in Unicorn; [STATIC] — a fact from statics (the decompiled code/disassembly).
A full digest of the research of GitHub projects (67 search queries). The key points:

## Direct platform analogues (EXPEED 6 / T-Kernel, base 0x10020000)

1. **WonderLantern/z30-qemu** — https://github.com/WonderLantern/z30-qemu
   Z30 C1.20: **the initial MAIN PC = 0x10020000 — the same base address as EG**.
   A QEMU machine overlay (`nikon-z30`), "assisted emulation" (the host calls
   the original firmware functions at the task checkpoints, synthetic SPI replies),
   GDB :12330, `tools/rom_xrefs.py`/`stock_disasm.py` (Capstone), acceptance
   tests (tests/verify.py, icount shift3/shift6). → an almost ready test stand for
   comparing with our nikon-z50-display; the techniques can be borrowed.

2. **youyli03/z5mod** — https://github.com/youyli03/z5mod (Z5, EXPEED 6)
   `docs/abi.md`: svc calls from the ARM state, the code in `ip`, `svc #6`, the format
   `0x80<service><argc>00` — matches our tkfncd.h analysis. The AAPCS lessons
   (r0-r3/ip clobber via svc), two heaps, the pump/raw task pattern, the icache
   flush `dsb; mcr p15,0,rX,c7,c5,0; dsb; isb`, the .Z5M loader.

3. **PuzzleFF/zfc-patchkit** — https://github.com/PuzzleFF/zfc-patchkit
   (Z fc, EXPEED 6): **the main firmware = the `eg` module → CRC16** (the XOR tables
   are cached in tables.json) → `EG198581.BIN` on the SD → the stock update menu.
   **The same EG*.BIN format as the Z50!** The patches as JSON specs
   {offset, expected, replacement} + 5 fuses + verify_release.
   Concrete addresses in eg (Z fc): the bitrates 0x10717144, slow-mo 0x102A0470,
   the zebras CBZ→NOP 0x101765DE.

4. **ijigen/fpSup** — https://github.com/ijigen/fpSup (SIGMA fp, "TK-OS" =
   T-Kernel 2.0 — the service numbers matched tkfncd.h numerically)
   - `research/rtos/notes/TASK_ABI_VERIFIED.md`: the task descriptor
     (+0 exinf, +4 tskatr 0x361, +8 task, +12 itskpri, +16 stksz, +20 dsname[8]);
     TCB = 0x34 bytes; syscall: the high 16 bits = the function number, the bits 8-15 = argc.
   - The gradation of the notes **CONFIRMED/ASSUMED** — a model for our [CAM]/[QEMU]/[UNI]/[STATIC].
   - `.claude/skills/fp-unicorn-emulation/SKILL.md`: a Unicorn harness with
     fail-loudly stubs (3 stubbing rules + a mutation check).
   - The tree research/<topic>/notes+captures + INDEX.md, the firmware is NOT committed.

## Official T-Kernel sources
- **tron-forum/tkernel_2** — https://github.com/tron-forum/tkernel_2:
  `include/sys/svc/tkfncd.h` (the TFN_* codes — already in use),
  `include/tk/syscall.h` + `sysdef.h` (the T_CTSK/T_RTSK/T_FLG/T_MBX structures —
  for the PRE-analysis of structures), `tdfncd.h` (the TD codes — for the 4 remaining wrappers).
- The functions spec: tron.org T-Kernel 2.0 OS Functions HTML.

## The "decompiled code does not link" methodology
- Ghidra issue #236 — the canonical breakdown. Not a single public project DOES
  reassemble a camera firmware wholly from the decompiled C; the live
  practices: (a) patches (zfc-patchkit), (b) modules on top of hooks (z5mod, ML),
  (c) emulation (FirmWire, WonderLantern, fpSup). Our strategy
  (a patch layer + a source firmware as the specification) — confirmed by the community.
- The matching-decomp tools: asm-differ, decomp.me, m2c; N64Recomp (a static
  recomp with a symbol+relocation file).
- **clearbluejar/ghidrecomp** — `--cppexport` generates .h files with declarations
  (our gen_data_protos.py does the same for data).

## Ghidra: indirect calls
- A Function ID database from the T-Kernel sources → the auto-naming tk_*.
- The discussion #7188 (forcing the FP dereferencing); jumptables #657/#6189; the tutorial
  improvingDiscompilationAndDecompilation.pdf; FOX (HNS) — a script for fixing xrefs
  from dynamic pointers.

## Other
- **FirmWire/ShannonLoader** — a Ghidra plugin for RTOS binaries:
  ShannonRename.py (a mass renaming by a DB), **ShannonTaskList.py
  (the reconstruction of the RTOS task list)**, ScatterloadEntry.java.
- **FujiHack** — `etc/unicorn/` a ready harness, models.json the per-model addresses,
  `src/portable/sym.c` a symbol table at runtime.
- **norton-fw-key-tool (WonderLantern)** — the legacy XOR scheme of Nikon supports
  the Z50 (`Z_50_0260.bin`); Zf/Z5II/Z50II/Z6III/ZR — a new scheme.
- Nikon Hacker is dead (the site/forum do not work) — the era of binary patches.

## The top actions for us
1. Compare the z30-qemu machine overlay with our nikon-z50-display (the techniques, SPI).
2. From tron-forum/tkernel_2 take `syscall.h`/`sysdef.h` → the structures into
   gen_type_seed.py (Stage 2, PRE-analysis).
3. Adopt from zfc-patchkit the CRC16 mechanics of the eg module (for the Path B build).
4. tdfncd.h for the 4 remaining tk wrappers.
