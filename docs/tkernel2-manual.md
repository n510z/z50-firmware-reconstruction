# TKERNEL2-MANUAL — T-Kernel 2.0 / SMP T-Kernel reference for programming and debugging the Z50

[Русская версия](tkernel2-manual.ru.md)

> Archival document. Original: [`Z:\proshivka\firewere\docs\TKERNEL2-MANUAL-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL2-MANUAL-RU.md), 2026-11-10.

Date: 2026-11-10. This is the principal document on the camera's OS. It brings together in one place: the official T-Kernel 2.02.00 sources (`third_party/tkernel_2`), the TRON Forum specifications (downloaded into `third_party/tron_forum`, see §15), T2EX, and the facts taken off the Z50 image ([`TKERNEL-Z50-SVC-MAP-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL-Z50-SVC-MAP-RU.md)).

Extended on 2026-11-13: the whole `third_party/tron_forum` library has been analysed (300 PDF texts; the list is in `third_party/tron_forum/COVERAGE-2026-11-12.md`). Added §16 (SMP rules), §17 (how to write applications: what works and what does not) and §18 (lessons from the courses, release notes and related specifications).

Additional classes in §16–§18: **[QEMU]** — executed in QEMU on the real firmware kernel; **[UNI]** — our code executed in Unicorn; **[UNKNOWN]** — not known.

Evidence classes, as in the whole tree: **[STATIC]** image bytes · **[CAM]** camera · **[STATIC]** static analysis of the decompiled code · **[SPEC]** official specification/header · **[HYP]** hypothesis.

> **Rule No. 1.** Take the call semantics from the specifications. Take the **numbers** of the system calls, the layout of the structures and the addresses only from [`TKERNEL-Z50-SVC-MAP-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL-Z50-SVC-MAP-RU.md). The Z50 kernel numbers calls differently from T-Kernel 2.0.

---

## Contents

1. What kernel is in the Z50
2. The T-Kernel architecture and the startup order
3. Types, errors, attributes, structures (with the Z50 layout)
4. The system-call mechanism on ARM
5. T-Kernel/OS: call reference by groups
6. Interrupt and exception handlers
7. T-Kernel/SM: devices, drivers, memory, cache, subsystems
8. T-Kernel/DS: debugger support
9. T-Monitor
10. T2EX: network, files, program loading, calendar
11. The Nikon "DebugTool" debugger built into the Z50
12. Recipes for the Z50
13. Pitfalls and safety rules
14. Gaps: what is still not known
15. Documentation catalogue (what was downloaded and where)
16. SMP rules for one's own code
17. How to write applications for the Z50: what works and what does not
18. Lessons from the courses, release notes and related specifications

---

## 1. What kernel is in the Z50

| fact | value | class |
|---|---|---|
| Version string | `SMP T-Kernel Version 1.00.01` @ `0x10052f49` | [STATIC] |
| Configuration | the SYSCONF text embedded @ `0x10552080` (533 bytes), read from `0x10038a7c` | [STATIC] |
| Lineage | **SMP T-Kernel 1.00.01** (TEF021-S002) + the `_u` calls from T-Kernel 2.0 | [STATIC]+[SPEC] |
| CPU cores | 2 (`TSysPrNum 2`, `TKerPrNum 2`), Cortex-A | [STATIC] |
| Call ABI | like T-Kernel 2.0 for ARM: `svc #6`, the code in `ip`, `r4` = the 5th argument | [STATIC]+[CAM] |
| Numbering | **its own**: the −6 rule (see the SVC-MAP) | [STATIC]+[CAM] |

### 1.1 The real SYSCONF of the Z50 (from the image) and what it means

| key | Z50 | em1d reference | meaning |
|---|---|---|---|
| `TSysPrNum` / `TKerPrNum` | 2 / 2 | — | processors in the system / under the kernel (SMP) |
| `TMaxTskId` | 512 | 150 | maximum task IDs |
| `TMaxSemId` | 768 | 100 | semaphores |
| `TMaxFlgId` | 512 | 100 | eventflags |
| `TMaxMbxId` | 256 | 20 | mailboxes |
| `TMaxMtxId` | 768 | 100 | mutexes |
| `TMaxMbfId` | 20 | 20 | message buffers |
| `TMaxPorId` | 50 | 50 | rendezvous ports |
| `TMaxMpfId` / `TMaxMplId` | 20 / 20 | 10 / 10 | fixed-/variable-size pools |
| `TMaxDomId` | 100 | — | **domains (SMP)** |
| `TMaxCycId` / `TMaxAlmId` | 64 / 128 | 20 / 40 | cyclic handlers / alarms |
| `TMaxResId` / `TMaxSsyId` / `TMaxSsyPri` | 60 / 50 / 16 | same | resource groups / subsystems / subsystem priorities |
| `TSysStkSz` | 2048 | 2048 | the default task system stack |
| `TSVCLimit` | **3** | 1 | from which protection level system calls may be made: 3 = from any, including user mode |
| `TOAPLimit` | 0 | — | object access protection level (SMP) |
| `TTimPeriod` | **1** | 10 | **timer tick 1 ms** (timeouts in ms are exact to the tick) |
| `TMaxRegDev/OpnDev/ReqDev` | 32/64/64 | same | the T-Kernel/SM device manager |
| `TDEvtMbfSz` | 1024 64 | same | the device event buffer |
| `TEV_MsgEvt/MsgBrk/GDI/FFLock` | 1/2/3/4 | same | task event numbers taken by the system: one's own `tk_sig_tev` — only 5..8 |
| `TRealMemEnd` | 0xFFFFFFFF | 0x40000000 | the end of RAM for the segment manager (there are no MMU spaces) |
| `TSmpcallIpiIrq` / `Level` | 1 / 0 | — | SGI No. 1 = the kernel's interprocessor call (IPI) |
| `TAbt/Und/Irq/FiqStkSz` | 64/64/512/128 | same | the exception-mode stacks |
| `TMaxExcpHdr` | 10 | — | exception handlers |
| `TInitTskPri` | 250 | — | the initial task priority |

Consequences for one's own code:
- There are many objects (512 tasks), but the IDs are issued by the kernel, not by you. Do not use fixed IDs.
- Object names (`TA_ONAME`) are **unique**. Creating a task again with the same name will return `E_ONAME` (`0xffbb0000`); see lesson S26. Either delete the object, or give a unique name.
- Tick 1 ms: `tk_dly_tsk(33)` gives ~30 frames/s; the minimum delay is 1 ms.

---

## 2. The T-Kernel architecture and the startup order

The kernel consists of three parts [SPEC, TEF020-S001]:
- **T-Kernel/OS**: tasks, synchronization, communication, memory, time, interrupts.
- **T-Kernel/SM** (System Manager): the device manager, system memory, segments/cache, subsystems, library functions.
- **T-Kernel/DS** (Debugger Support): object references and hooks for the debugger.

Below the kernel sits **T-Monitor**: the loader, the debug console and the vector dispatcher. Above sit **T2EX** (an extension: network, file system, program loading) and the applications.

### 2.1 The reference startup order (tef_em1d) [SPEC, `doc/en/tkernel-startup.html`]

```
Reset → T-Monitor: resetinit, kernel loading (disk or rominfo.kernel)
  → _start (icrt0.S) → main (sysinit_main.c)
     → init_system: init_device, init_subsystems, init_segmgr, init_memmgr, init_Imalloc
     → t_kernel_main (tkstart.c):
          cpu_initialize, tkdev_initialize,
          task/semaphore/eventflag/mailbox/messagebuffer/rendezvous/mutex/
          memorypool/fix_memorypool/cyclic/alarm/subsystem/resource_group/timer_initialize,
          init_task_startup → creates the initial task
  → init_task:
       start_system: start_segmgr, start_memmgr, SystemManager (T-Kernel/SM),
                     _InitLibtk, start_device (drivers), start_subsystem
       init_task_main: userinit (if rominfo.userinit), usermain()
  → return from usermain = system halt
```

After startup, T-Monitor is used only for `tm_exit`, `tm_monitor` (emergency entry), `tm_putstring`/`tm_putchar` (the debug console) and exception routing.

### 2.2 How this looks in the Z50

- The EG image entry is `0x10020000`. The kernel and the wrappers lie in `0x10035a00–0x10053000`, see [BOOT-SEQUENCE.md](boot-sequence.md).
- The analogue of `usermain`: 34 tasks are created at boot through the `task_create_helper` `0x10172c6a` ([TASK-ATLAS.md](task-atlas.md)). The first one is `AM926EF`.
- The Nikon drivers are **not** registered through `tk_def_dev`: the image contains not a single `svc #6` with the DEVICE subsystem (8) [STATIC]. The modules work directly through MMIO, `tk_def_int` and their own message queues.
- There is no T2EX: neither the strings `SoMaxSocket`/`FiFAT`/`FsMaxFile` nor `svc` calls of the subsystems 12/14/15/18 [STATIC]. Nikon has its own `A:` file system ([LOADER-AND-APPS-RU.md](loader-and-apps.md)).

---

## 3. Types, errors, attributes, structures

### 3.1 Basic types [SPEC, `include/basic.h`, `tk/typedef.h`]

| type | C | meaning |
|---|---|---|
| `B/H/W/D` | int8/16/32/64 | signed |
| `UB/UH/UW/UD` | uint8/16/32/64 | unsigned |
| `INT/UINT` | int/unsigned (32) | |
| `ID` | INT | object ID (>0), or an error (<0) |
| `ER` | INT | error code (`E_OK`=0, <0 an error) |
| `ATR` | UW | attributes |
| `PRI` | INT | priority, 1 (highest) … 140 |
| `TMO` | W | timeout in ms: `TMO_POL`=0, `TMO_FEVR`=−1 |
| `TMO_U` / `RELTIM_U` / `SYSTIM_U` | D / UD / D | the same in µs (T-Kernel 2.0) |
| `RELTIM` | UW | relative time, ms |
| `SYSTIM` | {W hi; UW lo} | system time, ms, 64 bit |
| `FP` | `void (*)()` | function pointer |
| `BOOL` | INT | TRUE/FALSE |
| `VP` | `void*` | |

### 3.2 Error codes `ER = ERCD(mer, ser) = (mer<<16) | (ser & 0xffff)`

| name | mer | hex (ser=0) | when |
|---|---|---|---|
| `E_OK` | 0 | 0x00000000 | success |
| `E_SYS` | −5 | 0xfffb0000 | system error |
| `E_NOCOP` | −6 | 0xfffa0000 | coprocessor unavailable |
| `E_NOSPT` | −9 | 0xfff70000 | not supported |
| `E_RSFN` | −10 | 0xfff60000 | **unknown function code** (invalid svc number) |
| `E_RSATR` | −11 | 0xfff50000 | reserved attribute |
| `E_PAR` | −17 | 0xffef0000 | parameter error |
| `E_ID` | −18 | 0xffee0000 | invalid ID |
| `E_CTX` | −25 | 0xffe70000 | invalid context (for example, waiting from a handler) |
| `E_MACV` | −26 | 0xffe60000 | no memory access |
| `E_OACV` | −27 | 0xffe50000 | no object access |
| `E_ILUSE` | −28 | 0xffe40000 | invalid use of the call |
| `E_NOMEM` | −33 | 0xffdf0000 | out of memory |
| `E_LIMIT` | −34 | 0xffde0000 | limit exceeded (the IDs ran out) |
| `E_OBJ` | −41 | 0xffd70000 | invalid object state |
| `E_NOEXS` | −42 | 0xffd60000 | the object does not exist |
| `E_QOVR` | −43 | 0xffd50000 | queue/nesting overflow |
| `E_RLWAI` | −49 | 0xffcf0000 | the wait was released by `tk_rel_wai` |
| `E_TMOUT` | −50 | 0xffce0000 | timeout / polling failed |
| `E_DLT` | −51 | 0xffcd0000 | the waited-for object was deleted |
| `E_DISWAI` | −52 | 0xffcc0000 | the wait is forbidden |
| `E_IO` | −57 | 0xffc70000 | I/O error |
| `E_NOMDA` | −58 | 0xffc60000 | no medium |
| `E_BUSY` | −65 | 0xffbf0000 | busy |
| `E_ABORT` | −66 | 0xffbe0000 | aborted |
| `E_RONLY` | −67 | 0xffbd0000 | write protection |
| **SMP:** `E_DOMAIN` | −68 | 0xffbc0000 | domain error |
| **SMP:** `E_ONAME` | −69 | **0xffbb0000** | the object name is already taken [CAM S26] |
| **SMP:** `E_DACV` | −70 | 0xffba0000 | access protection violation |
| **SMP:** `E_IPC` / `E_IPCA` / `E_IPCS` | −71/−72/−73 | 0xffb9/b8/b70000 | interprocessor communication errors |

Examples from the image: `FUN_10038a14` returns `0xfff70000` (E_NOSPT), `0xffef0000` (E_PAR), `0xffd70000` (E_OBJ) [STATIC].

### 3.3 Task creation structure — the **Z50 (SMP)** layout

`T_CTSK` in the Z50 is the SMP T-Kernel version (TEF021-S002 §4.1, confirmed by the helper `0x10172c6a` [STATIC]):

| offset | field | type | what the Z50 helper puts | meaning |
|---|---|---|---|---|
| +0x00 | `exinf` | void* | a pointer to the wrapper object | arrives to the task in `r1` |
| +0x04 | `tskatr` | ATR | `0x01` or `0x41`, plus `0x20000` | `TA_HLNG` (1) \| `TA_ONAME` (0x40) \| `TA_ASSPRC` (0x20000) |
| +0x08 | `task` | FP | `0x10172c60` (the Nikon trampoline) | the entry address; bit0=1 → Thumb |
| +0x0c | `itskpri` | PRI | from the descriptor | the initial priority |
| +0x10 | `stksz` | INT | from the descriptor (often 0x2000) | the task stack |
| +0x14 | `sstksz` | INT | 0 | the system stack (0 → `TSysStkSz`) |
| +0x18 | `stkptr` | void* | 0 | one's own stack (only with `TA_USERSTACK`) |
| +0x1c | `uatb` | void* | 0 | the MMU space (not used) |
| +0x20 | `lsid` | INT | 0 | |
| +0x24 | `resid` | ID | 0 | the resource group |
| +0x28 | `domid` | ID | (not written) | the domain; effective only with `TA_DOMID` |
| +0x2c | `assprc` | UW | 1 or 2 | **the CPU core mask**: 1 = CPU0, 2 = CPU1, 3 = both |
| +0x30 | `oname[8]` | UB | the name (≤ 8 characters) | the object name, unique |
| = 0x38 | size | | | |

The Nikon task descriptor (the helper's input `param_3`): `+0` u8 core (0 = any, 1, 2), `+4` priority, `+8` stack size, `+0xc` ?, `+0x10` name, `+0x1a` u16 the received task ID is written here [STATIC]. The DebugTool reads the same core byte (§11).

The remaining `T_Cxxx` in SMP T-Kernel are arranged the same way: `exinf, xxxatr, …`, then `domid` and `oname[8]` instead of the `dsname[8]` of T-Kernel 2.0 (the attribute `TA_ONAME = 0x40` in the place of `TA_DSNAME`). The layouts are from the English SMP T-Kernel specification (`pdf_extra/TEF021-S002-01.00.00_en.pdf`, txt line numbers given), cross-checked against the creation sites in the image (gap G4 closed on 2026-11-10):

| package | fields (offset) | size | cross-check in the Z50 |
|---|---|---|---|
| `T_CSEM` (l.4786) | exinf 0, sematr 4, isemcnt 8, maxsem 0xc, domid 0x10, oname 0x14 | 0x1c | **[STATIC]** the helper `0x10172d60`: sematr 0x81 (0xc1 with a name), isemcnt 0, maxsem 1, the name at +0x14 |
| `T_CFLG` (l.5116) | exinf 0, flgatr 4, iflgptn 8, domid 0xc, oname 0x10 | 0x18 | **[STATIC]** `nk_evf_create 0x10173136` |
| `T_CMBX` (l.5578) | exinf 0, mbxatr 4, domid 8, oname 0xc | 0x14 | [SPEC] |
| `T_CMTX` (l.6002) | exinf 0, mtxatr 4, ceilpri 8, domid 0xc, oname 0x10 | 0x18 | **[STATIC]** the helpers `0x10172e9c` (mtxatr 2 = TA_INHERIT, 0x42 with a name), `0x10172ede` |
| `T_CMBF` (l.6373) | exinf 0, mbfatr 4, bufsz 8, maxmsz 0xc, domid 0x10, oname 0x14 | 0x1c | [SPEC] |
| `T_CMPF` (l.7618) | exinf 0, mpfatr 4, mpfcnt 8, blfsz 0xc, domid 0x10, oname 0x14 | 0x1c | [SPEC] |
| `T_CMPL` (l.7978) | exinf 0, mplatr 4, mplsz 8, domid 0xc, oname 0x10 | 0x18 | [SPEC] |

The structures with size checks are in `firmware/include/tk/tkernel.h`. `T_RTSK` and `T_RSEM` did not change in SMP (without domid/oname). The Nikon helpers `0x10172d60/e9c/ede` write the field leaving domid untouched (they do not set TA_DOMID); the name is copied by `FUN_101b11de`.

### 3.4 Attributes (common to T-Kernel 2.0 and SMP) [SPEC]

| constant | value | where |
|---|---|---|
| `TA_ASM` / `TA_HLNG` | 0 / 1 | tasks and handlers: assembler / C |
| `TA_SSTKSZ` | 2 | set `sstksz` |
| `TA_USERSTACK` | 4 | one's own stack `stkptr` |
| `TA_RESID` | 0x10 | set the resource group |
| `TA_ONAME` (SMP) / `TA_DSNAME` (2.0) | 0x40 | the object name |
| `TA_RNG0..3` | 0x000/0x100/0x200/0x300 | protection level (0 = SVC mode) |
| `TA_ASSPRC` (SMP) | 0x20000 | set `assprc` |
| `TA_TFIFO` / `TA_TPRI` | 0 / 1 | the wait queue: FIFO / by priority |
| `TA_CNT` | 2 | semaphore: priority to the task with the smaller request |
| `TA_WSGL` / `TA_WMUL` | 0 / 8 | eventflag: one / many waiters |
| `TA_MFIFO` / `TA_MPRI` | 0 / 2 | mailbox: messages FIFO / by priority |
| `TA_INHERIT` / `TA_CEILING` | 2 / 3 | mutex: inheritance / priority ceiling |
| `TA_NODISWAI` | 0x80 | forbid wait release by `tk_dis_wai` |
| `TA_STA` / `TA_PHS` | 2 / 4 | cyclic handler: start immediately / keep the phase |
| `TWF_ANDW` / `TWF_ORW` | 0 / 1 | flag wait: all bits / any |
| `TWF_CLR` / `TWF_BITCLR` | 0x10 / 0x20 | after the wait clear everything / only the matched bits |

Task states `tskstat`: `TTS_RUN 1, RDY 2, WAI 4, SUS 8, WAS 0xc, DMT 0x10`.
Wait reasons `tskwait`: `TTW_SLP 1, DLY 2, SEM 4, FLG 8, MBX 0x40, MTX 0x80,
SMBF 0x100, RMBF 0x200, CAL 0x400, ACP 0x800, RDV 0x1000, MPF 0x2000,
MPL 0x4000, EV1..8 0x10000..0x800000`. System state `sysstat`:
`TSS_TSK 0, DDSP 1, DINT 2, INDP 4, QTSK 8`.

Full definitions: `third_party/tkernel_2/include/tk/syscall.h`, `tk/errno.h`,
`tk/dbgspt.h`, `tk/devmgr.h`.

---

## 4. The system-call mechanism on ARM

The `svc` numbers [SPEC, `sysdef_depend.h` + `impl-tef_em1d.txt` §2.8]:

| `svc #` | purpose | present in the EG Z50 [STATIC] |
|---|---|---|
| 4 | T-Monitor (`tm_*`) | yes, 4 wrappers |
| 6 | T-Kernel/OS (code < 0) and the extended SVC of the subsystems (code ≥ 0) | yes, 62 wrappers |
| 7 | `tk_ret_int` (exit from a `TA_ASM` handler) | yes, 3 places |
| 8 | the dispatcher (kernel only) | no |
| 9 | T-Kernel/DS (`td_*`) | yes, 35 wrappers |
| 10 | return from a task exception handler | no |
| 11 | kill the process (Extension) | no |

### 4.1 T-Kernel/OS (`svc #6`, code < 0)

```
r0..r3 = arguments 1..4
r4     = the address of the 5th argument (the 5th and further lie on the caller's stack)
ip     = the function code 0x80000000 | fn<<16 | argc<<8
svc #6
r0     = the result (an ID or an ER)
```
The canonical wrapper (this is how all 62 Z50 wrappers look) [SPEC, impl §4.4]:
```asm
tk_xxx: stmfd sp!, {r4}          @ save r4
        add   r4, sp, #4         @ r4 -> the 5th argument on the caller's stack
        stmfd sp!, {lr}
        ldr   ip, =FUNCTION_CODE
        svc   #6
        ldmfd sp!, {lr}
        ldmfd sp!, {r4}
        bx    lr
```
- **`svc` clobbers lr_svc.** Calling from SVC mode is possible only with `lr` saved (the wrapper does this). Directly from IRQ/ABT/UND mode it is not possible: first `ENTER_SVC_MODE`, or a manual save of `R14_svc`.
- The registers are preserved by the C rules (AAPCS): `r0–r3`, `ip` are clobbered.
- The lesson of EG-RECON v2: with a homemade wrapper without `push {lr}` the return goes into the kernel. Use `push {r4,lr}; add r4,sp,#8; …; pop {r4,pc}`
  (`firmware/image/tk_wrappers.S`).

### 4.2 Extended SVC (`svc #6`, code ≥ 0)

The code `fn<<16 | nparams<<8 | ssid`: the low byte is the subsystem ID; at the call the arguments are packed into a packet whose address is put in `r0`:
```asm
zxxx:   stmfd sp!, {r0-r3}       @ the argument packet on the stack
        mov   r0, sp
        stmfd sp!, {lr}
        ldr   ip, =FUNCTION_CODE
        svc   #6
        ldmfd sp!, {lr}
        add   sp, sp, #16
        bx    lr
```
The subsystem IDs [SPEC, `sys/ssid.h`, T2EX `ssid.h`]: CONSIO 1, SERIAL 5, DEVICE 8,
SYSTEM 9, MM 11, FS 12, PM 14, DT 15, SM 16, SEG 17, NET 18, H8IO 25.
In the Z50 only CONSIO (`console_out`), SYSTEM (`_GetKernelCommonArea`)
and SEG (cache) were found — see SVC-MAP §2.

### 4.3 T-Kernel/DS (`svc #9`) and T-Monitor (`svc #4`)

Both take up to 4 arguments in `r0–r3`, the code in `ip`, without `r4`:
```asm
td_xxx: stmfd sp!, {lr};  ldr ip, =TDFN_XXX;  svc #9;  ldmfd sp!, {lr};  bx lr
tm_xxx: stmfd sp!, {lr};  ldr ip, =fno;       svc #4;  ldmfd sp!, {lr};  bx lr
```
The DS numbering in the Z50 **coincides** with the official `tdfncd.h`.

### 4.4 How to call the kernel from one's own code on the Z50

1. The simplest way — through a stock wrapper: `blx 0x10036094` (`tk_dly_tsk`). The wrappers are
   ARM code (the address with bit0 = 0); from Thumb they are called with `blx`.
2. One's own `svc`: take the code **from the Z50 table** ([`TKERNEL-Z50-SVC-MAP-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL-Z50-SVC-MAP-RU.md)), not
   from `tkfncd.h`. Example: `tk_wai_flg` in the Z50 = `0x80300500`, in T-Kernel 2.0 —
   `0x80360500`. Under the stock kernel the latter code means `tk_ref_mbx`.

---

## 5. T-Kernel/OS: call reference

Format: prototype [SPEC] · Z50 wrapper address [STATIC] · notes. "—" means there is no wrapper in the EG: the call may exist in the kernel, but its code is unknown. The full list of codes is in the SVC-MAP.

### 5.1 Tasks

| prototype | Z50 | notes |
|---|---|---|
| `ID tk_cre_tsk(CONST T_CTSK *pk_ctsk)` | `0x10035fdc` [CAM] | the task is created in DORMANT; see §3.3 |
| `ER tk_del_tsk(ID tskid)` | `0x10036048` | only DORMANT |
| `ER tk_sta_tsk(ID tskid, INT stacd)` | `0x10036444` [CAM] | `stacd` → the task's `r0` |
| `void tk_ext_tsk(void)` | `0x100360e4` [CAM] | exit to DORMANT; **mandatory**, `return` from a task is forbidden |
| `void tk_exd_tsk(void)` | `0x1005223c` [CAM] | exit and delete (frees the name) |
| `ER tk_ter_tsk(ID tskid)` | `0x100364b8` | forcibly terminate another task; the resources are not freed |
| `ER tk_dis_dsp(void)` / `tk_ena_dsp` | `0x1003606c` / `0x100360bc` | disable/enable dispatching (on SMP — only on one's own core) |
| `ER tk_chg_pri(ID tskid, PRI tskpri)` | `0x10035e48` | `TPRI_INI`=0 — restore the original |
| `ER tk_chg_slt(ID tskid, RELTIM slicetime)` | `0x10035e70` | time slice (0 = no slicing) |
| `ER tk_rot_rdq(PRI tskpri)` | — | rotation of the ready queue |
| `ER tk_rel_wai(ID tskid)` | — | release a wait → `E_RLWAI` |
| `ID tk_get_tid(void)` | `0x1003619c` | one's own ID |
| `ER tk_ref_tsk(ID tskid, T_RTSK *pk_rtsk)` | `0x100362c0` [HYP: A] | `tskid`=0 — oneself; `T_RTSK` 0x30 bytes |
| `ER tk_inf_tsk(ID, T_ITSK*, BOOL clr)` | — | the task's CPU time (there is a DS variant `td_inf_tsk`) |
| `ER tk_get_reg/tk_set_reg(ID, T_REGS*, T_EIT*, T_CREGS*)` | — | the task's registers (there is `td_get_reg`) |
| `ER tk_sus_tsk/tk_rsm_tsk/tk_frsm_tsk(ID)` | no wrappers; the codes `0x80180100` / `0x80190100` [QEMU] | suspension (SUSPEND). The codes were derived from the kernel numbering and checked in QEMU (`reports/s139/sus-probe-r2.json`); one's own wrappers are in [`emulator/tools/nka/exclusive.h`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/nka/exclusive.h). On the camera they are used by "Snake without the camera" and the NES emulator [CAM, per camera owner 2026-11-12]. Limitations — §17.5, §18.1 |
| `ER tk_slp_tsk(TMO tmout)` | `0x100363a8` | sleep until `tk_wup_tsk` |
| `ER tk_wup_tsk(ID tskid)` | `0x10036550` | wake up (the requests accumulate) |
| `INT tk_can_wup(ID tskid)` | — | reset the accumulated wakeups |
| `ER tk_dly_tsk(RELTIM dlytim)` | `0x10036094` [CAM] | delay in ms (tick 1 ms) |
| `ER tk_sig_tev(ID, INT tskevt)` / `INT tk_wai_tev(INT waiptn, TMO)` | — | task events 1..8 (1–4 are taken by the system) |
| `ER tk_dis_wai(ID, UINT waitmask)` / `tk_ena_wai(ID)` | — | forbidden wait reasons |

The task form [SPEC, impl §4.6]:
```c
void task(INT stacd, void *exinf);   /* r0 = stacd, r1 = exinf */
```
Initial state: interrupts enabled, the mode per `TA_RNGn` (RNG0 → SVC,
RNG1–2 → SYS, RNG3 → USR), Thumb if bit0 of the address = 1.

### 5.2 Semaphores, eventflags, mutexes

| prototype | Z50 |
|---|---|
| `ID tk_cre_sem(CONST T_CSEM*)` · `ER tk_del_sem(ID)` | `0x10035fb8` · `0x10052b68` |
| `ER tk_sig_sem(ID semid, INT cnt)` · `ER tk_wai_sem(ID, INT cnt, TMO)` | `0x10036384` · `0x1003652c` |
| `ER tk_ref_sem(ID, T_RSEM*)` | — (there is `td_ref_sem 0x10035de8`) |
| `ID tk_cre_flg(CONST T_CFLG*)` · `ER tk_del_flg(ID)` | `0x10035f04` · `0x10052f20` |
| `ER tk_set_flg(ID flgid, UINT setptn)` | `0x10036338` (the Nikon glue `0x10173180`) |
| `ER tk_clr_flg(ID flgid, UINT clrptn)` — **leaves** the masked bits (`flg &= clrptn`) | `0x10035e98` (the glue `0x10173186` passes `~ptn`) |
| `ER tk_wai_flg(ID, UINT waiptn, UINT wfmode, UINT *p_flgptn, TMO)` | `0x10036504` (the glue `0x101731ca`) |
| `ER tk_ref_flg(ID, T_RFLG*)` | — (`td_ref_flg 0x10035d58`) |
| `ID tk_cre_mtx(CONST T_CMTX*)` · `ER tk_del_mtx(ID)` | `0x10035f94` · — |
| `ER tk_loc_mtx(ID, TMO)` · `ER tk_unl_mtx(ID)` | `0x100361e8` · `0x100364e0` |

**The Nikon glue `nk_evf_*`** (`0x10173136–0x10173284`, Thumb) takes not an ID but
a **pointer to an object** `NK_EVF { ID id; char name[8]; }` (`tk/tkernel.h`). One's own
code working with the stock eventflags may call the glue with the same pointer as the stock:

| glue | equivalent |
|---|---|
| `nk_evf_create(evf, iflgptn, fifo, name)` `0x10173136` | `tk_cre_flg` with `TA_WMUL`, `TA_TFIFO`/`TA_TPRI`, `TA_ONAME` |
| `nk_evf_set(evf, ptn)` `0x10173180` | `tk_set_flg(evf->id, ptn)` |
| `nk_evf_clr(evf, ptn)` `0x10173186` | `tk_clr_flg(evf->id, ~ptn)` — clears the bits `ptn` |
| `nk_evf_[t]wait_{or,and}[_clr](evf, ptn, p_flgptn[, tmo])` `0x1017318e…0x10173266` | `tk_wai_flg` with `TWF_ORW`/`TWF_ANDW` [`\|TWF_BITCLR`]; without `t` — `TMO_FEVR`, returns 1; with `t` — returns 1 on `E_OK`, otherwise 0 |

Until 2026-11-10, `0x10173180/86/ca` were named `tk_set_flg/tk_set_evt/tk_wai_flg` in the tree.

### 5.3 Mailboxes, message buffers, rendezvous

| prototype | Z50 |
|---|---|
| `ID tk_cre_mbx(CONST T_CMBX*)` · `ER tk_del_mbx(ID)` | `0x10035f28` · — |
| `ER tk_snd_mbx(ID, T_MSG *pk_msg)` | `0x100363d0` — the message is passed **by pointer**; the first 4 bytes (`T_MSG`, 8 with priority) are service data, the kernel writes them |
| `ER tk_rcv_mbx(ID, T_MSG **ppk_msg, TMO)` | `0x1003620c` |
| `ER tk_ref_mbx(ID, T_RMBX*)` | `0x10036230` |
| `ID tk_cre_mbf(CONST T_CMBF*)` · `ER tk_del_mbf(ID)` | `0x100521f4` · `0x10052218` |
| `ER tk_snd_mbf(ID, CONST void *msg, INT msgsz, TMO)` | `0x100522a8` — the message is **copied** |
| `INT tk_rcv_mbf(ID, void *msg, TMO)` → the length | `0x10052260` |
| `ER tk_ref_mbf(ID, T_RMBF*)` | `0x10052284` |
| rendezvous `tk_cre_por/cal_por/acp_por/fwd_por/rpl_rdv/ref_por/del_por` | — (no wrappers in the EG) |

### 5.4 Memory pools

| prototype | Z50 |
|---|---|
| `ID tk_cre_mpl(CONST T_CMPL*)` · `ER tk_del_mpl(ID)` | `0x10035f70` · — |
| `ER tk_get_mpl(ID, INT blksz, void **p_blk, TMO)` · `ER tk_rel_mpl(ID, void *blk)` | `0x10036150` · `0x10036310` |
| `ER tk_ref_mpl(ID, T_RMPL*)` | `0x10036278` |
| `ID tk_cre_mpf(CONST T_CMPF*)` · `ER tk_del_mpf(ID)` | `0x10035f4c` · — |
| `ER tk_get_mpf(ID, void **p_blf, TMO)` · `ER tk_rel_mpf(ID, void *blf)` | `0x1003612c` · `0x100362e8` |
| `ER tk_ref_mpf(ID, T_RMPF*)` | `0x10036254` |
| `INT tk_get_cfn(CONST UB *name, INT *val, INT max)` (`0x807d0300`, SYSCONF) | `0x10036108` [STATIC] — all 10 calls read `TMax*Id`; the `_u` functions, apparently, are not in the kernel |

In practice Nikon allocates memory with its own `malloc`/`free` (`app_api.h`), not with the kernel pools.

### 5.5 Time, cyclic handlers and alarms

| prototype | Z50 |
|---|---|
| `ER tk_set_tim(CONST SYSTIM*)` · `ER tk_get_tim(SYSTIM*)` · `ER tk_get_otm(SYSTIM*)` | `0x1003635c` · `0x100361c0` · `0x10036174` |
| `ID tk_cre_cyc(CONST T_CCYC*)` · `ER tk_del_cyc(ID)` | `0x10035ee0` · `0x10036024` |
| `ER tk_sta_cyc(ID)` · `ER tk_stp_cyc(ID)` | `0x1003641c` · `0x10036494` |
| `ID tk_cre_alm(CONST T_CALM*)` · `ER tk_sta_alm(ID, RELTIM)` · `ER tk_stp_alm(ID)` | `0x10035ebc` · `0x100363f4` · `0x1003646c` |

`tk_get_otm` — the time since the kernel started (not changed by `tk_set_tim`). This
is the best timestamp for one's own measurements. The `cyc/alm` handlers run in
a task-independent context: waiting is not allowed (`E_CTX`), only
non-blocking calls are permitted (`tk_set_flg`, `tk_wup_tsk`, `tk_sig_sem`,
`tk_snd_mbx`…).

### 5.6 System and subsystems

| prototype | Z50 |
|---|---|
| `ER tk_ref_sys(T_RSYS*)` | `0x1003629c` |
| `ER tk_ref_ver(T_RVER*)` | — |
| `ER tk_def_int(UINT dintno, CONST T_DINT*)` | `0x10036000` (called in the boot loop 40,761 times) |
| `ER tk_def_ssy(ID, CONST T_DSSY*)`, `tk_sta_ssy/cln_ssy/evt_ssy/ref_ssy`, `tk_cre_res/del_res/get_res` | — |
| SMP: `tk_cre_dom/del_dom/ref_dom`, `tk_fnd_xxx(domid, oname)` (an ID by name), `tk_get_prc()` (the core number) | — (only in the kernel, if present) |

---

## 6. Interrupt and exception handlers [SPEC, impl-tef_em1d §2.11, §4.5]

```c
typedef struct t_dint { ATR intatr; FP inthdr; } T_DINT;
ER tk_def_int(UINT dintno, CONST T_DINT *pk_dint);   /* pk_dint = NULL — delete */
```

**`TA_HLNG` (in C):** `void inthdr(UINT dintno, void *sp)`. The kernel switches the CPU to
SVC mode; on entry `I=1`, `A=1`. The return is an ordinary `return`; the kernel will itself
perform the deferred dispatch. Inside, only non-blocking calls may be made.

**`TA_ASM`:** the address is put straight into the vector table. The kernel **does not** set
the "independent part" flag (`taskindp`): one must do `taskindp++` / `taskindp--` oneself (with
interrupts disabled). The exit is `svc #7` (`tk_ret_int`) with the stack
`[R14_svc, ip, lr, SPSR]`, or the `INT_RETURN` macro without dispatching.

**FIQ:** outside the OS. No kernel calls; `TA_HLNG` is not allowed.

Controller control (T-Kernel does not touch the controller itself — the handler does that) [SPEC, `syslib_depend.h`]:
```c
UINT disint(void);  UINT enaint(UINT intsts);        /* DI(x) / EI(x) — CPSR.I,A */
void SetIntMode(INTVEC, UINT mode);   /* IM_ENA 1, IM_DIS 0, IM_LEVEL 0x200, IM_EDGE 0, IM_HI 0, IM_LOW 0x100, IM_BOTH 0x400 */
void EnableInt(INTVEC); void DisableInt(INTVEC); void ClearInt(INTVEC); BOOL CheckInt(INTVEC);
```

**Z50:** the controller is a GIC (the SPI number = INTID). The stock template: `module_init →
tk_def_int(INTID, dispatcher)`; the dispatcher reads the block's cause register and
calls the ISR, the ISR does `tk_set_flg`, and a task waits on the flag
([TASK-ATLAS.md](task-atlas.md), 35 registrations). The EG-RECON v2 port: the CNTP
timer — PPI 29; the kernel IPI — SGI 1 (`TSmpcallIpiIrq`).

---

## 7. T-Kernel/SM

### 7.1 The device manager [SPEC, `tk/devmgr.h`; TEF040-S216 — standard drivers]

From the application side (extended SVC, the DEVICE subsystem = 8):
```c
ID tk_opn_dev(CONST UB *devnm, UINT omode);      /* TD_READ 1, TD_WRITE 2, TD_UPDATE 3, TD_EXCL 0x100 */
ER tk_cls_dev(ID dd, UINT option);
ER tk_srea_dev(ID dd, W start, void *buf, W size, W *asize);    /* synchronous */
ER tk_swri_dev(ID dd, W start, CONST void *buf, W size, W *asize);
ID tk_rea_dev / tk_wri_dev(..., TMO);  ID tk_wai_dev(ID dd, ID reqid, W *asize, ER *ioer, TMO);
ID tk_ref_dev(CONST UB *devnm, T_RDEV*);  INT tk_lst_dev(T_LDEV*, INT start, INT ndev);
```
`start` ≥ 0 — a data block number; `start` < 0 — a device attribute
(`TDN_EVENT −1`, `TDN_DISKINFO −2`, `TDN_DISPSPEC −3`…).

From the driver side:
```c
ID tk_def_dev(CONST UB *devnm, CONST T_DDEV *ddev, T_IDEV *idev);
/* T_DDEV: exinf, drvatr, devatr, nsub, blksz, openfn, closefn, execfn, waitfn, abortfn, eventfn */
ER  openfn (ID devid, UINT omode, void *exinf);
ER  closefn(ID devid, UINT option, void *exinf);
ER  execfn (T_DEVREQ *req, TMO tmout, void *exinf);
INT waitfn (T_DEVREQ *req, INT nreq, TMO tmout, void *exinf);
ER  abortfn(ID tskid, T_DEVREQ *req, INT nreq, void *exinf);
INT eventfn(INT evttyp, void *evtinf, void *exinf);   /* TDV_SUSPEND −1, TDV_RESUME −2 */
```
Ready-made layers (`lib/libdrvif`):
- **SDI** (`device/sdrvif.h`): a synchronous driver; `read/write` run in
  the caller's context. `SDefDevice(&SDefDev, &idev, &sdi)`. An example — the clock
  driver `driver/tef_em1d/clk` (`"CLOCK"`).
- **GDI** (`device/gdrvif.h`): a request queue and the driver task:
  `GDefDevice`, the loop `GDI_Accept(&req, DRP_NORMREQ, tmo)` → processing →
  `GDI_Reply`. An example — the T2EX network driver `"Neta"`.

The driver entry point: `ER XxxDrv(INT ac, UB *av[])` — `ac ≥ 0` start, `ac < 0` stop.

**Z50:** the device manager is not used by the firmware (§2.2). Registering
one's own driver through `tk_def_dev` is possible only if the DEVICE subsystem exists in the kernel
at all. A check: the code `0x00010208` (`tk_opn_dev`) — it will return `E_RSFN` if
the subsystem is absent. Not verified.

### 7.2 Memory, configuration, locks [SPEC, `tk/sysmgr.h`, `tk/util.h`]

```c
void *Vmalloc(size_t) / Vcalloc / Vrealloc / Vfree;   /* task memory (may swap in MMU systems) */
void *Kmalloc(size_t) / Kcalloc / Krealloc / Kfree;   /* resident kernel memory */
ER   tk_get_smb(void **addr, INT nblk, UINT attr);  ER tk_rel_smb(void*);   /* system pages */
INT  tk_get_cfn(CONST UB *name, INT *val, INT max);   /* a number from SYSCONF by name */
INT  tk_get_cfs(CONST UB *name, UB *buf, INT max);    /* a string from SYSCONF */
ER   CreateLock(FastLock*, CONST UB *name); void Lock(FastLock*); void Unlock(FastLock*);  /* fast mutexes */
ER   CreateMLock / MLock(lock, no) / MUnlock;          /* 32 independent locks in one */
void WaitUsec(UINT us); void WaitNsec(UINT ns);        /* busy wait */
```
In the Z50 a `tk_get_cfn`-like parser reads the SYSCONF text @ `0x10552080` from
`0x10038a7c` [STATIC]; no public call site was found.

### 7.3 Cache and addresses [SPEC, `tk/sysext.h`]

```c
ER  FlushMemCache(void *laddr, INT len, UINT mode);   /* TCM_ICACHE 1, TCM_DCACHE 2 */
INT SetCacheMode(void *addr, INT len, UINT mode);     /* CM_OFF 1, CM_WB 2, CM_WT 3 */
INT ControlCache(void *addr, INT len, UINT mode);     /* CC_FLUSH 1, CC_INVALIDATE 2 */
INT CnvPhysicalAddr(CONST void *vaddr, INT len, void **paddr);
ER  MapMemory(CONST void *paddr, INT len, UINT attr, void **laddr);
```
Z50: the two SEG wrappers **are used** (until 2026-11-10 G6 mistakenly considered them
dead) [STATIC, disassembly]:

| wrapper | code | calls | arguments |
|---|---|---|---|
| `seg_svc_010a` `0x10035aac` | `0x010a0411` | `0x1052840e`, `0x1052843e`, `0x105284f8` (module 0x1052, copying a DMA buffer) | `(addr, len, mode, 2)`: mode 2 before reading the buffer, 1 before handing it over — like `CC_INVALIDATE`/`CC_FLUSH` of `ControlCache` |
| `seg_svc_010b` `0x10035ad4` (from Thumb — the thunk `0x10035ad0`) | `0x010b0211` | `lib/cache` `0x101db008`, `0x101db044` (by a tail `b.w`) | `(3, 2)` — an operation over the whole cache when the range is > 0x45000 bytes; less — line by line `mcr p15,0,rX,c7,c10,1` + `dsb` |

The meaning of the 4th argument (always 2) has not been established; the official numbers 0x010a/0x010b
(`FlushMemCache`/`SetCacheMode`, argc 3) do not fit the Z50. For one's own code
the direct sequence `dsb; mcr p15,0,rX,c7,c5,0; dsb; isb` (I-cache)
and `cache_clean_invalidate` from `app_api.h` are more reliable.

### 7.4 Subsystems (extended SVC) [SPEC]

```c
typedef struct { ATR ssyatr; PRI ssypri; FP svchdr, breakfn, startupfn, cleanupfn, eventfn; INT resblksz; } T_DSSY;
ER tk_def_ssy(ID ssid, CONST T_DSSY*);              /* NULL — delete */
INT svchdr(void *pk_para, FN fncd);                 /* the argument packet + the function code */
```
This is how one can add one's own "system call" to the kernel. On the Z50 the `tk_def_ssy`
wrapper is absent, so the code is unknown — do not use.

---

## 8. T-Kernel/DS — debugger support [SPEC, `tk/dbgspt.h`]

The Z50 has **35 DS wrappers** (`svc #9`) with the official numbering (SVC-MAP, table 2).
This is a ready-made tool for debugging one's own patches.

| task | call | Z50 |
|---|---|---|
| the list of all tasks | `INT td_lst_tsk(ID list[], INT nent)` → the number | `0x10035c94` |
| the task state + **the entry address and the stacks** | `ER td_ref_tsk(ID, TD_RTSK*)` (0x44 bytes: …, `task`, `stksz`, `sstksz`, `istack`, `isstack`) | `0x10035e18` |
| the task's CPU time | `ER td_inf_tsk(ID, TD_ITSK*, BOOL clr)` | `0x10035b8c` |
| the task's registers | `ER td_get_reg(ID, T_REGS*, T_EIT*, T_CREGS*)` | `0x10035b28` |
| the object name | `ER td_ref_dsname(UINT type, ID, UB *name)` (`TN_TSK 1, SEM 2, FLG 3, MBX 4, MBF 5, POR 6, MTX 7, MPL 8, MPF 9, CYC 10, ALM 11`) | `0x10035d40` |
| the object states | `td_ref_sem/flg/mbx/mtx/mbf/mpf/mpl/cyc/alm/sys` | `0x10035de8`… |
| who waits on an object | `td_sem_que/flg_que/mbx_que/mtx_que/mpf_que/mpl_que(ID, ID list[], INT)` | `0x10035e30`… |
| the object lists | `td_lst_sem/flg/mbx/mtx/mbf/por/mpf/mpl/cyc/alm` | `0x10035c7c`… |
| **call tracing** | `ER td_hok_svc(CONST TD_HSVC{FP enter; FP leave;}*)` | `0x10035b74` |
| task-switch tracing | `ER td_hok_dsp(CONST TD_HDSP{FP exec; FP stop;}*)` | `0x10035b40` |
| interrupt tracing | `ER td_hok_int(CONST TD_HINT{FP enter; FP leave;}*)` | `0x10035b5c` |

The hook prototypes [SPEC, TEF021-S002 "td_hok_svc", p. ~430]:
```c
void *enter(FN fncd, TD_CALINF *calinf, ...);   /* fncd = the call code; then the arguments; for an extended SVC — VP pk_para */
                                                /* TD_CALINF on ARM: { void *ssp; void *r11; } (impl §4.9) */
void  leave(FN fncd, INT ret, void *exinf);     /* exinf — what enter returned */
void  exec(ID tskid, INT lsid);  void stop(ID tskid, INT lsid, UINT tskstat);
void  enter(UINT dintno); void leave(UINT dintno);
```
The hooks run in the calling context: no kernel calls, only writes into
a ring buffer. The hooks are global; passing `NULL` removes them. On SMP the
`enter` hook is called on both cores; the buffer must be protected atomically (`ldrex/strex`).

Limitations: `TD_HSVC` and the others are debugging ones. Whether their implementation is
enabled in the Z50 kernel is unknown; the check — call `td_hok_dsp` and look at the
return code (`E_OK` or `E_NOSPT`/`E_RSFN`). This would close the CAM-SVC experiment.

---

## 9. T-Monitor [SPEC, `tm/tmonitor.h`, impl-tef_em1d §3]

| fno | call | in the Z50 |
|---|---|---|
| 0 | `void tm_monitor(void)` — enter the monitor | `0x10052180` |
| 1 | `INT tm_getchar(INT wait)` | — |
| 2 | `INT tm_putchar(INT c)` | `0x10052194` |
| 3 | `INT tm_getline(UB *buff)` | — |
| 4 | `INT tm_putstring(const UB *buff)` | `0x100521a8` |
| 5 | `INT tm_command(const UB *buff)` | — |
| 6–8 | `tm_readdisk/tm_writedisk/tm_infodisk` | — |
| 9 | `void tm_exit(INT mode)` — halt/reset the system | `0x100521bc` |
| 255 | `INT tm_extsvc(INT fno, INT p1, INT p2, INT p3)` | — |

The monitor commands (on T-Engine, over RS-232): `D/DB/DH/DW` dump, `M` edit,
`F` fill, `SC` search, `CMP`, `MOV`, `IB/IH/IW`, `OB/OH/OW` ports, `DA`
disassembler, `R` registers, `B/BC` breakpoints, `G` go, `S/N` step,
`BTR` back trace, `LO` load (S-format, XMODEM), `RD/WD/ID/BD` disk,
`KILL`, `WROM`, `FLLO`, `H`.

The English source: T-Monitor Specification 1.00.00
(`pdf_extra/TEF020-S002-01.00.00_en.pdf`; the commands — txt l.255-300, the functions —
l.915-1145, loading §5 — l.1151). Per the spec `tm_putchar/tm_putstring` write "to
the debug console", LF is expanded into CR+LF, Ctrl-C interrupts the output (return −1);
the function numbers of `tm_extsvc` are implementation-dependent. The Japanese edition 1.00.01
(`pdf/th_specifications_ja_TEF020-S002-01.00.01_ja.pdf`) is one minor version newer.
The SMP spec says outright: "T-Monitor is not part of T-Kernel" (TEF021-S002 l.498).

**Z50:** the kernel has its own console on top of the message buffer (`0x1003a80c/910/9a4/a70`,
absent from the tree until 2026-11-10): a task of priority 6 reads with `tk_rcv_mbf` and
outputs through `console_out` (CONSIO); before that task starts, and on error, the text goes
character by character into `tm_putchar` (details — SVC-MAP, the table "other mechanisms").

The monitor is there, but where `tm_putstring` goes is unknown (a UART on the board?).
On fatal errors the kernel does `tm_putstring(message)` (`FUN_100521a8`) and then
`tm_exit` (`FUN_100521bc`); an example is `FUN_10038a14`. The decompiler shows
calls of `FUN_100521a8` inside the "wrappers" (for example, in `tk_cre_tsk`): this is
a function-boundary marking error (Ghidra glued the wrapper together with neighbouring kernel code), not
wrapper logic.

---

## 10. T2EX — the T-Kernel 2.0 extension (for reference; absent from the Z50)

Sources: github.com/tron-forum/t2ex (T-License 2.x; the BSD network stack — under BSD).
Description: `third_party/tron_forum/pdf_extra/github/t2ex_doc_en_t2ex-guide.txt`,
`…impl-t2exl.txt`. It is attached by copying `t2ex_source` over
`tkernel_source` and building in `kernel/sysmain/build_t2ex/tef_em1d`.
Initialization in `usermain`: `dt_main(0,0); pm_main(0,0); fs_main(0,0);
so_main(0,0); libc_stdio_init();`.

Facts from the T2EX documents (added 2026-11-13, `pdf_extra/github/`):
- T2EX requires T-Kernel **2.02.00 or newer** and is installed on top of the unchanged
  kernel code (`t2ex_doc_ja_t2ex-guide.txt` l.83-91). It does not fit the
  Z50 kernel (SMP 1.00.01).
- The T2EX dispatcher executes `clrex` on task switches so that `ldrex/strex`
  work correctly (`t2ex_doc_en_impl-t2exl.txt` l.39-43). Whether the
  Z50 dispatcher does this is not verified [HYP] — see §16.3.
- T-Monitor sets the MMU settings at startup; they must not be changed after that
  (ibid., l.85-87; the values `SCTLR.AFE=1, TRE=1, PRRR=0x000a8aa4,
  NMRR=0x44e048e0` — l.89-99, for the reference board, not for the Z50).
- All the T2EX functions are thread-safe; memory protection works without virtual
  memory (`txt/up_2015_11_t2EX-t2_111214.txt` l.17-21).
- T2EX halts immediately after the exit from `appl_main`
  (`t2ex_doc_en_Ver2.01.00.txt` l.53).

### 10.1 Network (`so_*`, the NET subsystem = 18)

A BSD-like IPv4 TCP/UDP/raw stack. Errors are returned as a negative
`ER`, not through `errno`.
```c
int so_socket(int domain, int type, int protocol);      /* AF_INET 2; SOCK_STREAM 1, DGRAM 2, RAW 3 */
ER  so_bind(int sd, const struct sockaddr*, socklen_t); ER so_listen(int sd, int backlog);
int so_accept(int sd, struct sockaddr*, socklen_t*);    ER so_connect(int sd, const struct sockaddr*, socklen_t);
int so_read/so_write(int sd, void*, size_t);  int so_recv/so_send(int sd, void*, size_t, int flags);
int so_recvfrom/so_sendto(..., struct sockaddr*, socklen_t);  ER so_close(int); ER so_shutdown(int, int how);
int so_select(int nfds, fd_set*, fd_set*, fd_set*, struct timeval*);  /* + _ms(TMO), _us(TMO_U) */
ER  so_getsockopt/so_setsockopt(int sd, int level, int opt, void*, socklen_t*);
int so_getaddrinfo(const char *node, const char *serv, const struct addrinfo *hints,
                   struct addrinfo **res, void *buf, size_t bufsz, struct timeval *tmo);
ER  so_ifattach(const char *devnm);   /* attach a network driver, e.g. "Neta" */
int so_resctl(int cmd, void *buf, size_t);   /* DNS: SO_RES_ADD_SERVER 5, ADD_DOMAIN 9, ADD_TABLE 1 */
int so_rtlist(...);  int so_getifaddrs(...);  ER so_break(ID tskid);  /* interrupt a blocking call */
```
The function code = `fn<<16 | nargs<<8 | 18`, for example `so_socket` = `0x00160312`.
There is no DHCP in the stack: `dhclient.c` is an example on top of BPF. The network driver is a GDI one
with the attributes `DN_NETEVENT −100, DN_NETRESET −103, DN_NETADDR −105 (MAC),
DN_NETDEVINFO −110, DN_NETSTINFO −111, DN_NETRXBUF −113, DN_NETRXBUFSZ −114,
DN_NETMCASTLIST −115`; writing block 0 = sending a frame; `IFC_WLAN = 16`.

**Z50:** the Wi-Fi/BT network lives on a separate ARM926 processor (BCM43455) and
is controlled through the IPCU ([ARM926-RU.md](arm926.md)), not
through T2EX. One's own network code needs a driver on top of the IPCU, not `so_*`.

### 10.2 Files (`fs_*`, FS = 12)

```c
int fs_open(const char *path, int oflag, ...);  /* O_RDONLY 0, O_WRONLY 1, O_RDWR 2, O_APPEND 8, O_CREAT 0x200, O_TRUNC 0x400 */
int fs_read/fs_write(int fd, void*, size_t);  off_t fs_lseek(int, off_t, int);  ER fs_close(int);
ER  fs_stat/fs_fstat, fs_mkdir, fs_rmdir, fs_rename, fs_unlink, fs_sync, fs_getdents, fs_statvfs;
ER  fs_attach(const char *devnm, const char *connm, const char *fimpnm, int flags, void *info);
```
FAT12/16/32 + LFN are built in (`FIMP_FAT`). **Z50:** not used; Nikon has its own
`A:\…` API on top of a 12-word context (`+0` path, `+4` mode, `+8` handle):

| action | address | class |
|---|---|---|
| set the path `file_path(ctx, "A:\\…")` | `0x102e3642` | [CAM] S20 |
| open `file_open(ctx, mode, 0)`; success = `0x04390080` | `0x102e3646` | writing `0x301` [CAM]; reading `0` [CAM] (this is how the S138 loader reads an application); `0x101` in QEMU — refusal |
| **read through the context** `(ctx, buf, len, &got)` | **`0x102e37b8`** | [QEMU] + [CAM] — the verified reading path |
| write `file_write(handle, buf, len, &put)` | `0x102924fa` | [CAM] S20 |
| close `file_close(ctx)` | `0x102e36d2` | [CAM] S20 |
| low-level read by the handle (opcode 8) | `0x102924ca` | [STATIC] — do not use directly, take `0x102e37b8` |

Ready-made helpers: `z50_open_read`, `z50_read` in [`emulator/tools/nka/z50.h`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/nka/z50.h)
(they read in 16 KB chunks into memory from `malloc`). The reading rules — §17.4.

### 10.3 Program loading (`pm_*`, PM = 14) and the calendar (`dt_*`, DT = 15)

```c
ID pm_load(const struct pm *prog, UINT attr, pm_entry_t **entry);  /* PM_FILE 1 / PM_PTR 2; a relocatable ELF */
ID pm_loadspg(const struct pm *prog, INT ac, UB *av[]);           /* a system program (a driver/subsystem) */
ER pm_status(ID, struct pm_stat*);  ER pm_unload(ID);
typedef int pm_entry_t(BOOL startup, void *arg);
ER dt_localtime(time_t, const struct tzinfo*, struct tm*); dt_mktime; dt_strftime; dt_gmtime; dt_tzset;
```
The idea of `pm_load` (a relocatable ELF + the entry point `entry(startup, arg)`) is the model
for our NKA1 format ([LOADER-AND-APPS-RU.md](loader-and-apps.md)).
The approach is the same: load, apply the relocations, flush the cache, call `entry`.
The NKA1 loader is implemented and works on the camera with S138 — see §17.

---

## 11. The Nikon "DebugTool" debugger built into the Z50 [STATIC]

In the module `services/settings` a Nikon diagnostic tool was found,
built on T-Kernel/DS:

| function | address | what it does |
|---|---|---|
| Task Monitor | `FUN_101ab474` (callers 0 — called via a pointer) | walks over the task IDs; for each it calls `td_ref_tsk` (`0x10035e18`) and `td_inf_tsk` (`0x10035b8c`), prints `"name" ID= Core= Pri= Rate=xx.xx` (% CPU), grouping by core 1/2/SMP |
| the task row | `FUN_101ab3fc` | `td_ref_dsname` (`0x10035d40`) → the name; the division of time → percentages |
| Time Measure | `FUN_101ab2e4` (+ `…_End`) | up to 20 named measurements (Max/Min/Ave) |
| writing to a file | `FUN_101ab5ae`, `FUN_101ab5ec` → `FUN_101ab968` | `A:\DEBUG.BIN`, `%s\DEBUG%03u.BIN`, `%s\DEBUG%03u.%s` |
| printing | `FUN_101aaffe` | the printf-like output of DebugTool (where to — not verified) |

This confirms three things:
1. The `svc #9` numbering in the SVC-MAP table is correct (the Nikon code calls DS at our addresses).
2. The DS implementation in the Z50 kernel is **enabled**: otherwise the tool would make no sense [HYP, strong].
3. The byte `+0x10` of the Nikon task descriptor = the core (0 = SMP/any, 1, 2).

Use: call `FUN_101ab474` from one's own task (as the S27 logger does)
and redirect `FUN_101aaffe` into a file. The result is a **ready-made "top" for the camera**:
the CPU load per task. The arguments of `FUN_101ab474(p1,p2,p3)` are not yet analysed;
`FUN_101ab23a` is called at the beginning and at the end (start/stop of the measurement window).
The next step — find the table where the pointer to `0x101ab475` lies.

---

## 12. Recipes for the Z50

### 12.1 One's own task (verified by S27 on the camera)

```c
/* the addresses — stock C2.60, see TKERNEL-Z50-SVC-MAP-RU.md */
typedef int (*cre_tsk_t)(const void *ctsk);
typedef int (*sta_tsk_t)(int tskid, int stacd);
typedef int (*dly_tsk_t)(unsigned ms);
typedef void (*exd_tsk_t)(void);

struct smp_ctsk {                  /* SMP T-Kernel T_CTSK, 0x38 bytes */
    void *exinf; unsigned tskatr; void (*task)(int, void *); int itskpri;
    int stksz, sstksz; void *stkptr, *uatb; int lsid, resid, domid;
    unsigned assprc; char oname[8];
};

static void my_task(int stacd, void *exinf)
{
    for (int i = 0; i < 100 && !stop_requested(); i++) {
        do_work();
        ((dly_tsk_t)0x10036094)(33);       /* tk_dly_tsk, ms */
    }
    ((exd_tsk_t)0x1005223c)();             /* tk_exd_tsk: exit and delete (the name is freed) */
}

int start_my_task(void)
{
    struct smp_ctsk c = {0};
    c.tskatr  = 0x01 | 0x40;               /* TA_HLNG | TA_ONAME */
    c.task    = my_task;                   /* Thumb function: bit0=1 is set by the compiler */
    c.itskpri = 120;                       /* below the stock services; not above 100 without need */
    c.stksz   = 0x2000;
    memcpy(c.oname, "MYAPP\0\0", 8);       /* unique! otherwise E_ONAME 0xffbb0000 */
    int id = ((cre_tsk_t)0x10035fdc)(&c);
    if (id < 0) return id;
    return ((sta_tsk_t)0x10036444)(id, 0);
}
```
It is simpler and more reliable to use the stock helper `task_create_helper` (`0x10172c6a`)
with the Nikon descriptor (§3.3). This is how the S27 task is done
([EMU-EXPERIMENTS-RU.md](emu-experiments.md)).

### 12.2 Synchronizing with the stock through an eventflag

```c
UINT ptn;
ER er = tk_wai_flg(flgid, 0x2, TWF_ORW | TWF_BITCLR, &ptn, 3000);   /* 0x10036504 */
if (er == E_TMOUT) { /* 3 s without the event */ }
```
Do **not** clear other's flags with `TWF_CLR`: the stock waits on those bits. To peek,
use `td_ref_flg` (`0x10035d58`); it changes nothing.

### 12.3 A snapshot of all tasks (for a log)

```c
ID ids[512]; int n = td_lst_tsk(ids, 512);          /* 0x10035c94 */
for (int i = 0; i < n; i++) {
    TD_RTSK r; UB name[8];
    if (td_ref_tsk(ids[i], &r) == E_OK) {           /* 0x10035e18 */
        td_ref_dsname(1 /*TN_TSK*/, ids[i], name);  /* 0x10035d40 */
        log("%3d %.8s pri=%d st=%x wait=%x wid=%d entry=%p\n",
            ids[i], name, r.tskpri, r.tskstat, r.tskwait, r.wid, r.task);
    }
}
```
`TD_RTSK` in SMP T-Kernel may contain additional fields (the domain,
the processor). Take the buffer with a margin (≥ 0x80 bytes) [HYP].

### 12.4 Tracing the system calls (a replacement for the QEMU log on the camera)

```c
static volatile unsigned ring[1024]; static volatile unsigned head;
static void *hk_enter(int fncd, void *calinf, ...) {
    unsigned i = __atomic_fetch_add(&head, 1, __ATOMIC_RELAXED) & 1023;
    ring[i] = fncd; return 0;
}
static void hk_leave(int fncd, int ret, void *exinf) {}
static const struct { void *enter, *leave; } hs = { hk_enter, hk_leave };
td_hok_svc(&hs);     /* 0x10035b74; then td_hok_svc(NULL) */
```
No kernel calls, no printf inside the hook. A short session, then remove it.
Risk: per the pyramid — first QEMU (EG-RECON v2 supports `td_hok_*` if
DS is enabled).

### 12.5 An interrupt handler for one's own block

```c
static void my_isr(UINT dintno, void *sp) { clear_cause(); tk_set_flg(myflg, 1); }
T_DINT d = { 1 /*TA_HLNG*/, (FP)my_isr };
tk_def_int(INTID, &d);   /* 0x10036000. WARNING: it will overwrite the stock handler if the INTID is taken */
```
Before this, look in the TASK-ATLAS whether the INTID is taken: the 35 stock
registrations are listed there.

---

## 13. Pitfalls and safety rules

1. **The Z50 call numbers ≠ T-Kernel 2.0** (the −6 rule). A wrong code almost
   always lands in **another existing** call instead of returning `E_RSFN`.
2. **A task must not `return`**: only `tk_ext_tsk`/`tk_exd_tsk` (the lesson of
   EG-RECON v2: the return jumps through a garbage `lr`).
3. **The names are unique** (`E_ONAME`). `tk_ext_tsk` leaves the task (and the name) behind
   itself; `tk_exd_tsk` frees them.
4. **SMP:** two tasks of your code may run simultaneously on two cores.
   `tk_dis_dsp` and disabling interrupts give no mutual exclusion between the cores.
   Use a kernel mutex/semaphore or `ldrex/strex`.
5. **Cache:** after writing code into RAM — clean D-cache + invalidate I-cache on
   **both** cores (or run through a task pinned with `assprc` to the core where
   the flush was done).
6. **Priorities:** a smaller number — a higher priority. One's own — 120…140, otherwise the
   stock services can be starved to a stop (watchdog/brick). Do not spin loops without
   `tk_dly_tsk`.
7. **The handler context:** in `cyc/alm/int` handlers only non-blocking
   calls; a wait → `E_CTX`.
8. **lr_svc:** `svc` from SVC mode without saving `lr` breaks the return (the lesson of
   EG-RECON v2, `tk_wrappers.S`).
9. **Do not touch** the NVRAM, the blocks `0x2016/0x2017/0x202c`, F001/F02E and the photo
   path ([LOADER-AND-APPS-RU.md](loader-and-apps.md) §2).
10. **`tm_exit`** = camera power-off/reset. Do not call it "just to check".
    What exactly it does on the Z50 is not known: in QEMU the call does not return;
    on the camera it has not been tried (§17.6).
11. **Disabling interrupts gives no atomicity on SMP**: the second core keeps
    running (§16.2).
12. **`tk_dis_dsp` is not nested**: a single `tk_ena_dsp` removes the prohibition, however
    many times `tk_dis_dsp` was called. A waiting call under the prohibition → `E_CTX` (§16.2).
13. **`tk_sus_tsk`/`tk_ter_tsk` on someone else's task** may stop it in the middle
    of a memory allocation and lead to a deadlock (§18.1). Allowed only the
    way done in §17.5.
14. **On task exit the kernel frees only the mutexes.** The semaphores, memory
    blocks, files and `malloc` must be freed by oneself (§18.1).
15. **The wakeups accumulate**: a `tk_wup_tsk` for a non-sleeping task is remembered, and
    the next `tk_slp_tsk` will return immediately. `tk_wup_tsk` does not wake itself (§18.2).
16. **A 1 ms timeout fires on the second tick**, that is, after 1–2 ms; on
    `E_TMOUT` the object states are unchanged (§18.2).
17. **The μITRON error codes `E_NOID`, `E_WBLK`, `E_BOVR` are not defined in T-Kernel**;
    −34 here is `E_LIMIT` (§18.5).
18. **Read the card data only into memory from `malloc`** and after
    `cache_clean_inval`; the screen reads memory bypassing the cache — after drawing,
    `cache_clean` (§17.4).
19. **The firmware area `0x10020000…` is read-only for the processor**: a write
    there causes a Data abort [QEMU] (`emulator/guest_store_probe.py`).

---

## 14. Gaps: what is still not known

| # | question | how to close |
|---|---|---|
| ~~G1~~ | **closed 2026-11-10 [STATIC]:** the task exceptions were cut out (hypothesis A); `0x100362c0` = `tk_ref_tsk` — all 4 calls have a buffer of 0x30–0x34 bytes (`T_RTSK`), after it the task name at +0x30 | SVC-MAP §1 |
| ~~G2~~ | **closed 2026-11-10 [STATIC]:** `0x10036108` = `tk_get_cfn` (neither `get_mpf_u` nor `sta_alm_u`): 10 calls of `("TMax*Id", &val, 3)` | SVC-MAP §6 |
| G3 | the codes of the calls **without wrappers in the EG** (`tk_rel_wai`, `tk_sus_tsk`, `tk_ref_ver`, `tk_def_ssy`, `tk_get_prc`, `tk_fnd_*`…). The specs do not give the codes: "specific values for the function code … are implementation-defined" (TEF021-S002 l.2384; the same in TEF020-S001 l.1756), so the −6 rule remains empirical. But the composition is known: in SMP there are **no** `_u` calls of T-Kernel 2.0 and no `tk_ref_idv`; there **are** `tk_cre/del/ref_dom`, `tk_get_kdm`, `tk_get_prc`, `tk_fnd_*`, `tk_dmi_*` (l.9213-10036) | in the kernel `0x1003xxxx` find the `_svctbl` table (an array of pointers) and match it with the bodies |
| ~~G4~~ | **closed 2026-11-10 [SPEC/STATIC]:** the `T_Cxxx` layouts per the English SMP spec (§3.3); `T_CFLG`, `T_CSEM`, `T_CMTX` cross-checked against the creation sites (`0x10173136`, `0x10172d60`, `0x10172e9c/ede`) | §3.3 |
| G5 | `TD_RTSK` SMP: **per the spec** 17 fields = 0x44 bytes (T_RTSK + `task, stksz, sstksz, istack, isstack`, without domid/oname; TEF021-S002 l.13458) [SPEC]; it remains to check whether the implementation added extra fields | disassemble `FUN_101ab474` (the buffer size `local_74`) |
| G6 | **corrected 2026-11-10 (night):** the earlier conclusion "the SEG wrappers are not used" was wrong — the search did not account for `blx` in ARM and `b.w` into the thunk. `seg_svc_010a(addr, len, mode, 2)` — 3 calls, `seg_svc_010b(3, 2)` — 2 (through `0x10035ad0`); the signatures were entered into Ghidra (§7.3). Open: the meaning of the 4th argument | QEMU: intercept `svc #6` with the code `0x010a0411` |
| G7 | where `tm_putstring` and `FUN_101aaffe` output to (the T-Monitor spec: "to the debug console", the physical port is not specified) | QEMU: intercept `svc #4`; on the camera nothing can be seen without a UART |
| G8 | whether the DEVICE subsystem exists in the kernel | `svc #6` with the code `0x00010208` → `E_RSFN`? (QEMU with the stock kernel) |
| G9 | the DebugTool Task Monitor call (`0x101ab474`): the arguments and the owning table | search for the pointer `0x101ab475` in the data |

Source documents that are **not** available locally: the eSOL eT-Kernel documentation;
the UID910-W001-110324 slides (no snapshot in the Wayback Machine). The English specifications
(SMP T-Kernel, T-Kernel 2.0, T-Monitor etc.) were downloaded on 2026-11-10 from the Web Archive.

---

## 15. Documentation catalogue

Root: `third_party/tron_forum/`. Detailed descriptions are in `SITE-CATALOG.md`
(the site structure, the document numbers, the URLs), `TXT-INDEX.md` (each PDF: the pages,
the start of the text). The text of all the PDFs is in `txt/` (search with `rg`).

**The most useful for the Z50 (in descending order):**

| document | file | language |
|---|---|---|
| **SMP T-Kernel Specification 1.00.01** (TEF021-S002) — the Z50 kernel | `pdf/up_2015_03_TEF021-S002-01.00.01_ja.pdf` (325 pp.) | ja |
| **SMP T-Kernel Specification 1.00.00** (TEF021-S002) — the packages, td_*, SYSCONF | `pdf_extra/TEF021-S002-01.00.00_en.pdf` | **en** |
| SMP T-Kernel **Standard Extension** 1.00.00 (TEF021-S004; the `tkse_*` calls, not the kernel) | `pdf_extra/TEF021-S004-01.00.00_en.pdf`, `pdf/th_specifications_ja_TEF021-S004-01.00.00_ja.pdf` | en, ja |
| **T-Kernel 2.0 Specification 2.01.00** (TEF020-S001) | `pdf/th_specifications_TEF020-S001-02.01.00_ja.pdf` (533 pp.), `pdf_extra/TEF020-S001-02.01.00_en.pdf` | ja, **en** |
| **T-Monitor Specification 1.00.00** (TEF020-S002) | `pdf_extra/TEF020-S002-01.00.00_en.pdf` (ja 1.00.01 — `pdf/th_specifications_ja_TEF020-S002-01.00.01_ja.pdf`) | **en**, ja |
| the μITRON 4.0 → (μ)T-Kernel transition (TEF022-W001): the correspondence of calls, the error codes | `pdf/th_specifications_ja_TEF022-W001-01.00.00_ja.pdf` | ja |
| T-Kernel Standard Extension 1.00.02 (TEF020-S006), T2EX 2.00.00 (TEF020-S009) | `pdf_extra/TEF020-S006-01.00.02_en.pdf`, `pdf_extra/TEF020-S009-02.00.00_en.pdf` | **en** |
| the T-Kernel 1.00.01 specification | `pdf/th_specifications_ja_TEF020-S001-01.00.01_ja.pdf` | ja |
| AMP T-Kernel (TEF021-S001/S003) | `pdf/up_2015_03_TEF021-S001-01.00.01_ja.pdf` | ja |
| the tef_em1d implementation (ARM: svc, vectors, stack, handlers) | `third_party/tkernel_2/doc/en/impl-tef_em1d.txt` | **en** |
| the startup order, the source tree | `third_party/tkernel_2/doc/en/tkernel-startup.html`, `tkernel-source.html` | **en** |
| the standard T-Engine drivers (TEF040-S216) | `pdf_extra/TEF040-S216-01.00.01_en.pdf` | **en** |
| the SDI/GDI driver interface library (TEF040-S215) | `pdf/th_specifications_ja_TEF040-S215-01.00.00_ja.pdf` | ja |
| T2EX: the guide and the implementation | `pdf_extra/github/t2ex_doc_en_t2ex-guide.txt`, `…impl-t2exl.txt` | **en** |
| the course "T-Kernel 2.0 入門" (222 pp., with examples) | `pdf/up_2016_09_TEF071-W003-160910_02.pdf` | ja |
| the course "T-Kernel 入門" | `pdf/up_2016_09_TEF071-W003-160520_01.pdf`, `up_2019_05_TEF071-W003-190515_01.pdf` | ja |
| the course **"MP T-Kernel 入門"** (multicore) | `pdf/up_2016_09_TEF071-W003-160520_03.pdf` | ja |
| the μITRON 4.0 specification | `pdf/th_specifications_ja_TEF024-S001-04.03.03_ja.pdf`, `pdf_extra/TEF024-S001-04.03.00_en.pdf` | ja, **en** |
| the μT-Kernel 2.0 specification (the error codes §8.2) | `pdf/th_specifications_TEF020-S004-02.00.02_ja.pdf`, `pdf_extra/TEF020-S004-02.00.02_en.pdf` | ja, **en** |
| T-Format (3), the C naming rules (TEF040-S103) | `pdf_extra/TEF040-S103-01.01.01_en.pdf` | **en** |
| TRON Safe Kernel WG (kernel safety) | `pdf/up_2015_03_TEF028-W001-01.00.00_en.pdf` | **en** |
| T-License 2.1/2.2 | `pdf/up_2020_03_TEF000-219-200401.pdf` | ja |
| the T-Kernel 2.02.00 sources + the z50a15 port | `third_party/tkernel_2/` | — |

Additional download on 2026-11-10: tron.org answers 429 to everything, so the files were taken from the Web
Archive using real snapshots (`tools/tron_fetch_wayback.py`: a CDX query → `<ts>id_/`),
93 of 94; the log is `_wayback_log.tsv`. Only
`th_en_US_UID910-W001-110324.pdf` was not found (the uID slides, not needed). The sorting of the new
files is described in `tron_forum/README.md`, the section "Sorting 2026-11-10".

### 15.1 Full coverage of the library (2026-11-12/13)

All 300 texts from `txt/` and `pdf_extra/` have been analysed: 86 had already been used in
this manual, the README or SITE-CATALOG; the remaining 214 were read and annotated
automatically (by the Haiku model), the key lines were rechecked by hand. The line-by-line list is
`third_party/tron_forum/COVERAGE-2026-11-12.md`.

| class | files of the 214 | what it is | needed for the Z50 |
|---|---|---|---|
| ORG | 69 | press releases, licences, membership, leaflets | no |
| UID | 41 | ucode, tags, uID | no |
| KERNEL | 31 | the release notes of T-Kernel 2.0 and T2EX, the μT-Kernel 3.0 specification, the FM3 port, TRONWARE articles | yes — it went into §10, §18 |
| ITRON | 23 | μITRON 4.0, the amendments, the TCP/IP API | only for comparison (§18.5) |
| HW | 18 | T-Engine boards, the ST/Renesas/NXP/Infineon slides | no |
| COURSE | 15 | course announcements, micro:bit webinars | no kernel rules |
| OTHER | 11 | Java (T-JV, JTRON, TENeT) | no |
| DRIVER | 3 | the T-Engine audio driver (TEF040-S213), the PDIC guide | for reference (§18.6) |
| UNREADABLE | 3 | a font without a Unicode map | — |

Additionally, beyond the "Most useful" table, the following were used:

| document | file | where in the manual |
|---|---|---|
| the course "μT-Kernel 入門" (RX62N, with code examples) | `txt/up_2018_04_TEF071-W003-171121_02.txt` | §18.1–§18.3 |
| the course "ITRON 中級" (splitting into tasks) | `txt/up_2016_09_TEF071-W003-161026_01.txt` | §18.1, §18.3 |
| the course "μITRON 入門" | `txt/up_2015_03_TEF071-W003-160519_02.txt` (a duplicate — `up_2016_09_…160519_02`) | §18.1, §18.3 |
| the release notes T-Kernel 2.00.01–2.02.00 | `pdf_extra/github/tkernel_2_doc_en_Ver2.0*.txt` (the Japanese `_ja_` ones are duplicates) | §18.4 |
| the release notes μT-Kernel 1.01.00/1.01.01 | `txt/download_image_data_releasenote_utk_TEF020-W012-01.00.0{2,4}.txt` | §18.4 |
| the μT-Kernel 3.0 specification (en, 2019) | `txt/up_2015_03_utk3_30000_191211_en.txt` (`_ja` is a duplicate) | §18.2 |
| the μT-Kernel port to FM3 (Cortex-M3) | `txt/up_2023_04_TEF020-W025-01.01.03_en.txt` | §18.5; do not apply to the Z50 |

Content duplicates: the Japanese and English pairs `impl-tef_em1d`,
`impl-t2exl`, `Ver2.0x`; the introductory courses `160824_01`, `160910_01`, `161109_01`,
`161203_01`, `170125_01` (one course); the micro:bit webinars of 2024/2025/2026.

Related documents of the tree: [TKERNEL-Z50-SVC-MAP-RU.md](tkernel-z50-svc-map.md),
[LOADER-AND-APPS-RU.md](loader-and-apps.md), [TASK-ATLAS.md](task-atlas.md),
[BOOT-SEQUENCE.md](boot-sequence.md), [EMU-EXPERIMENTS-RU.md](emu-experiments.md),
[ARM926-RU.md](arm926.md), [EXTERNAL-RESEARCH-2026-11-07.md](external-research-2026-11-07.md).

---

## 16. SMP rules for one's own code

Sources: SMP T-Kernel Specification 1.00.00
(`third_party/tron_forum/txt/TEF021-S002-01.00.00_en.txt`, below "S002 l.N" —
the line numbers of that file) and the course "MP T-Kernel 入門"
(`txt/up_2016_09_TEF071-W003-160520_03.txt`, below "MP l.N"). Everything in this
section is [SPEC] unless marked otherwise.

### 16.1 How SMP differs from single-core T-Kernel

- Tasks and handlers on different cores run **literally simultaneously**.
  Up to two tasks are in the RUN state (as many as there are cores); a task with
  a lower priority may run while a higher-priority one is running
  (S002 l.605-614).
- Tasks and other handlers keep running while an interrupt handler is running.
  On one core this never happens (S002 l.616-619).
- A program for one core may implicitly rely on the priorities as
  a means of mutual exclusion. On SMP this "does not work in principle": explicit
  synchronization calls are needed (S002 l.625-641). The course puts the same more harshly:
  an ordinary T-Kernel program on SMP will most likely not work without edits
  (MP l.169-174).
- The execution order depends both on the priorities and on the number of cores. Code with explicit
  synchronization is portable between systems with a different number of cores (S002 l.638-641,
  672-674).
- Scheduling is by priority, without time slices: a lower-priority ready
  task gets a core only when there is no higher-priority one (S002 l.1199-1207).
- An application does not need to know on which core it runs; the core numbers
  start at 1 (S002 l.576-581).

### 16.2 Dispatch disabling and interrupt disabling

| fact | source |
|---|---|
| `tk_dis_dsp` forbids task switching **only on its own core**. External interrupts remain enabled: the task may be preempted by a handler, but not by another task | S002 l.9951-9954 |
| A kernel with the prohibition is excluded from scheduling: the task stays on it, other tasks on that core do not run. The second core works as usual | S002 l.9957-9962, 9980-9983 |
| A waiting call (`tk_slp_tsk`, `tk_wai_sem`, `tk_dly_tsk`…) under the prohibition returns `E_CTX` | S002 l.9963-9964 |
| There is no nesting: however many times `tk_dis_dsp` is called, a single `tk_ena_dsp` removes the prohibition. The nesting is the programmer's own bookkeeping | S002 l.9967-9969 |
| A task must not be terminated (`tk_ext_tsk`) while dispatching or interrupts are disabled | S002 l.9973-9976 |
| **Disabling interrupts gives no atomicity**: the other core is not stopped | MP l.401-403 |
| Non-resident memory must not be touched while dispatching/interrupts are disabled and from handlers (in the Z50 all memory is resident; there are no MMU spaces) | S002 l.1868-1870 |
| `td_*` may be called from handlers and under the prohibitions; they do not enable interrupts themselves | S002 l.13288-13295 |

The calls that must work from a handler and while dispatching is disabled
(they do not return `E_CTX`) (S002 l.2314-2340): `tk_sta_tsk`, `tk_wup_tsk`,
`tk_rel_wai`, `tk_sus_tsk`, `tk_sig_sem`, `tk_set_flg`, `tk_rot_rdq`,
`tk_get_tid`, `tk_sta_cyc`, `tk_stp_cyc`, `tk_sta_alm`, `tk_stp_alm`,
`tk_ref_tsk`, `tk_ref_cyc`, `tk_ref_alm`, `tk_get_prc`, `tk_ref_sys`,
`tk_ret_int`; while dispatching is disabled also `tk_fwd_por`, `tk_rpl_rdv`.
About the remaining calls the specification guarantees nothing — assume they are not allowed.

### 16.3 What to protect shared data with

| means | when | remarks |
|---|---|---|
| the mutex `tk_loc_mtx`/`tk_unl_mtx` (`TA_INHERIT` or `TA_CEILING`) | shared data between tasks | the main means; priority inheritance protects against inversion (S002 l.5890-5893). Only the owner releases it; on task exit it is released automatically |
| the semaphore `tk_wai_sem`/`tk_sig_sem` | counted resources, a signal from a handler | works, but is slower than the atomic operations and unusable where one must not wait (MP l.378-381) |
| atomic operations (`__atomic_*` GCC → `ldrex/strex`) | counters, flags, ring-buffer indices | fast, allowed in handlers (MP l.335-342, 424-426). Whether the Z50 dispatcher does `clrex` is not verified [HYP]; an `ldrex/strex` pair must stand close together, without kernel calls between them |
| a spinlock | system code only (drivers) | busy waiting; keep it as short as possible; applications "usually do not use" it (S002 l.12785-12801, MP l.450-456). The spinlock functions were not searched for in the Z50 image [UNKNOWN] |
| `tk_dis_dsp` | **not a means of exclusion on SMP** | protects only from the tasks of one's own core |
| interrupt disabling | **not a means of exclusion on SMP** | see §16.2 |

Memory order: on some processors memory accesses are reordered;
"through memory" synchronization without barriers must not be trusted (MP l.508-527).
The kernel primitives and `__atomic_*` place the barriers themselves.

### 16.4 Binding a task to a core (`TA_ASSPRC`, the `assprc` field)

- Without binding, a task may run on any core; the kernel guarantees only
  that a task remaining in RUN does not migrate — and this guarantee disappears
  as soon as there are bound tasks in the system (S002 l.1216-1222).
- A bound task runs only on the specified cores (S002 l.1263-1267).
- Two tasks bound to one core produce **priority inversion**: the second
  by priority waits in READY while lower-priority tasks work on the free core
  (S002 l.1339-1347, fig. 7). Binding a new task may reshuffle other tasks across the cores (S002 l.1360-1371, fig. 8).
- The course: binding is a tool, not a default rule; it reduces
  performance and portability (MP l.674-681).
- `tk_get_prc` returns the core number at the moment of the call; by the return the task may
  find itself on another core if it is not bound and dispatching is not
  disabled (S002 l.10051-10057).
- The cyclic handlers and alarms run on exactly one core; if
  the core is not specified — at the implementation's discretion (S002 l.8592-8605, 8941-8954).

**Z50** [STATIC]: the stock helper `0x10172c6a` always sets `TA_ASSPRC` and writes
`assprc` 1 or 2 (§3.3), that is, Nikon pins its tasks to cores. One's own
task without binding (`assprc = 3` or without `TA_ASSPRC`) is allowed, but then
the code-cache flush is needed on both cores (§13 item 5).

### 16.5 Handlers on SMP

- Deferred dispatch does not act across cores: a task woken
  by a handler through `tk_wup_tsk` **immediately** starts running on another
  core while the handler is still running (S002 l.1689-1694). Consequence: by the moment
  of the wakeup, all the data for the task must already be written.
- The handlers run at protection level 0 and have access to all objects
  (S002 l.2111-2113).
- `tk_ref_sys` from a handler gives information only about its own core
  (S002 l.10120-10121). `T_RSYS`: `sysstat`, `runtskid`, `schedtskid`
  (l.10082-10084); `runtskid ≠ schedtskid` if, while dispatching was disabled,
  a higher-priority task was woken (l.10109-10111).

### 16.6 Domains and object names

- In SMP there is one kernel domain; an object without `TA_DOMID` is created in it
  (S002 l.1945-1949, 1984-1989, 2760-2763).
- The names are unique among the objects of one type in one domain; a repeat →
  `E_ONAME` (S002 l.2009-2011, 2638). To find an ID by name — `tk_fnd_XXX(domid,
  name)` (l.2012-2014); there are no wrappers in the Z50 image (G3). An object without a name
  is not found by name (MP l.281-295).
- Access protection (private/protected/public) is set at creation and acts
  only on incoming accesses; from a protection level not lower than `TOAPLimit` it does not
  act (S002 l.2026-2113). In the Z50 `TOAPLimit = 0` [STATIC]; per the text
  of the specification this means that object access protection does not act on anyone
  (not verified by execution).
- "Protection against malicious programs is not supported" (S002 l.2072).

### 16.7 What follows from this for an application on the Z50

1. The application task and the camera tasks run simultaneously on two cores.
   Any data the stock reads or writes (the screen layer, the queues, the settings)
   may change between two of your commands.
2. Inside one application with one task, synchronization is not needed. As soon as
   a second task or one's own handler appears — a mutex or `__atomic_*`.
3. Do not use `tk_dis_dsp` and interrupt disabling as a "critical section".
4. In a handler: first write the data, then wake the task.
5. Do not pin one's own task to a core without need.

---

## 17. How to write applications for the Z50: what works and what does not

This is a summary for whoever writes the program (a human or an AI). The full reference is
[`emulator/docs/research/APPS-PLATFORM-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/APPS-PLATFORM-RU.md); the build history is
[`emulator/docs/research/S138-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/S138-RU.md), `S139-RU.md`; sound is
[`emulator/docs/research/AUDIO-STACK-RU.md`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/AUDIO-STACK-RU.md). The format and ABI are in
`firmware/include/fw/app_api.h`. State as of 2026-11-13.

### 17.1 The scheme

```
the camera menu (video mode only) → the "Apps" row → nka_menu (our code in firmware S138+)
   → the kernel task NKAAPP (priority 0x26, a 16 KB stack)
   → reads A:\SNAKE.NKA into the heap, checks the CRC-16, fixes the addresses, flushes the cache
   → calls the application entry: int32_t main(const app_api_t *api, uint32_t argc, const char *arg)
   → after the return the memory is freed, the task is deleted
```

The application is an ordinary T-Kernel task alongside the camera tasks. The loader is flashed
once; the application is a file on the card, changed without reflashing.

### 17.2 What works and what does not

| capability | state | class |
|---|---|---|
| the NKA1 loader from the menu, launching a file from the card | works | [CAM] S138 |
| "Snake" on top of the camera UI | works | [CAM] S138/S139 |
| "Snake without the camera" (the camera UI suspended) | works | [CAM] per camera owner 2026-11-12, without details |
| the NES emulator (mappers 0–3, no sound), a game from `A:\GAME.NES` | works | [CAM] per camera owner 2026-11-12; the speed was not measured |
| `malloc`/`free`, `memcpy`, `bzero`, the cache flush | works | [CAM] |
| `tk_cre_tsk`, `tk_sta_tsk`, `tk_dly_tsk`, `tk_ext_tsk`, `tk_exd_tsk` | works | [CAM] S27 |
| writing a file to the card | works | [CAM] S20 |
| reading a file from the card (`0x102e37b8`) | works | [QEMU] + [CAM] |
| the buttons ▲▼◀▶, OK, MENU | works | [CAM] |
| the buttons Fn1, Fn2, i, AE-L, ISO, ±, trash, REC, shutter | the bits are known from the stock analysis | [STATIC]; on the camera not checked one by one (the NES is controlled with them) |
| drawing into the 720×480 UI layer | works | [CAM] |
| the clock `z50_ms()` (`tk_get_otm`) | works | [QEMU] |
| `tk_sus_tsk`/`tk_rsm_tsk` (suspending the UI) | works | [QEMU]; on the camera — through the applications above |
| the touchscreen (reading the state) | is read | [CAM] over USB; with the UI suspended — [UNKNOWN] |
| **sound** | **no** | the sound stack was analysed statically and over USB; the application does not output sound |
| **running in photo mode** | **no** | the loader works only when the setting `0x158e == 1` (video) [UNI] |
| **choosing among several files** | **no** | the name is single: `A:\SNAKE.NKA`; another application is placed under this name |
| **camera restart at exit** (`tm_exit`) | **not verified** | in QEMU the call does not return; on the camera it was not tried; the camera owner's consent is needed |
| network, Wi-Fi, Bluetooth | no | they live on the second ARM926 processor; there is no API for applications |
| libc, division of 64-bit numbers, floating point via libgcc | no | the build is with `-nostdlib` |
| one's own driver through `tk_def_dev` | not verified | the DEVICE subsystem is not visible in the image (§7.1, G8) |

### 17.3 What the application gets

**The loader table `app_api_t`, version 1** (flashed in; the C2.60 addresses):

| service | address | class |
|---|---|---|
| `malloc(size, 0)`, `free` | `0x10172348`, `0x1017235a` | [CAM] |
| `memcpy`, `bzero` | `0x10172fb4`, `0x10173018` | [CAM] |
| `cache_clean_inval`, `cache_clean`, `cache_inval` | `0x101db080`, `0x101db010`, `0x101db04c` | [CAM] |
| `tk_cre_tsk`, `tk_sta_tsk`, `tk_dly_tsk(ms)`, `tk_ext_tsk`, `tk_exd_tsk` | §5.1 | [CAM] |
| `file_path`, `file_open`, `file_write`, `file_close` | §10.2 | [CAM] |
| `buttons` | `0xc25565e8`, three words | [CAM] |
| `disp_lcd` | `0x20144000`, the screen controller registers | [CAM] |
| `touch` | `0xc18171a4` | [CAM] by reading over USB |
| `stop_request`, `log` | internal | [UNI] |

**The header [`emulator/tools/nka/z50.h`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/nka/z50.h)** (direct C2.60 addresses, no
reflashing needed):

| what | how |
|---|---|
| the buttons | `z50_keys(api)` → the mask `Z50_UP/DOWN/LEFT/RIGHT/OK/MENU/FN1/FN2/I/AEL/ISO/EXPCOMP/DELETE/REC/SHUTTER_HALF/SHUTTER_FULL` |
| the time | `z50_ms()` — milliseconds since power-on |
| reading a file | `z50_open_read(api, &f, "A:\\…")`, `z50_read(api, &f, buf, len)` |
| the screen | `z50_osd(api, &s)` (0 = the layer not recognized), `z50_osd_flush`, `z50_yuv_pair(r,g,b)`, `z50_osd_save/restore` |
| suspending the UI | `ui_suspend(ids)`, `ui_resume(ids)` from `exclusive.h` |

**The screen.** The application draws into the UI layer — the same one where the camera draws
the menu. The plane addresses are read from the registers at every frame. The color
plane: 720×480, 4 bytes per **pair** of neighbouring pixels `[Y0, Y1, U, V]`
(YUV 4:2:2, BT.601), the row pitch is 1440 bytes. The alpha plane: 1 byte per pixel;
0 — live view is visible, 255 — opaque. The live view goes in another plane;
the application does not touch it.

**The buttons.** The state is held while the button is pressed — it is polled. The table
of the bits is in APPS-PLATFORM §5. The Play button never gets into this state (it arrives as
a mode change) [CAM].

### 17.4 Mandatory rules

Do:

1. **In every pass of the loop — `api->tk_dly_tsk(ms)`.** The priority of the
   application task, 0x26 (38), is higher than many camera tasks; a loop without waiting will
   stop them. The usual step is 33 ms (30 frames/s) or 16 ms.
2. **First of all wait 300 ms**: the menu-row handler that launched
   the application must return to its task.
3. **Check `api->version >= NKA_API_VERSION`** and return an error if not.
4. **Memory — only `api->malloc`**; free everything before the exit. Large
   arrays — in bss or in the heap: the stack is 16 KB.
5. **Read from the card only into memory from `malloc`**, before reading —
   `cache_clean_inval` on the buffer (the card writes into memory bypassing the CPU cache).
6. **After drawing — `cache_clean` over the written area** (`z50_osd_flush`):
   the screen reads memory bypassing the cache.
7. **Exit by MENU and a fallback exit by touching the screen.** Before exiting
   wait for MENU to be released, otherwise the camera will receive that press.
8. **Check `*api->stop_request`** and exit if the loader has set 1
   (the menu row chosen again).
9. **Return the screen to its initial state**: `z50_osd_save` at the beginning,
   `z50_osd_restore` at the end.
10. **Finish with a `return` from `main`** — the loader terminates the task. If
    the application creates its own tasks, each of them ends with `tk_exd_tsk`
    (§13 item 2), and their names are unique (§13 item 3).

Do not:

1. Do not write into the firmware area `0x10020000…` (read-only; a write → Data
   abort) or into the registers of the sensor, the recording, the encoder.
2. Do not touch the NVRAM, the blocks `0x2016/0x2017/0x202c`, the service commands
   F001/F02E, the photo shooting path.
3. Do not call `tm_exit`, `tm_monitor`.
4. Do not use `tk_ter_tsk` and do not suspend tasks, except the six
   UI tasks (§17.5).
5. Do not clear other's eventflags (`TWF_CLR`), do not take other's mutexes.
6. Do not define an interrupt handler on a taken INTID (§12.5).
7. Do not take the system-call numbers from `tkfncd.h` — only from
   [`TKERNEL-Z50-SVC-MAP-RU.md`](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/firewere-docs/TKERNEL-Z50-SVC-MAP-RU.md) (§13 item 1).
8. Do not divide 64-bit numbers and do not call libc/libgcc functions: the linking is
   `-nostdlib`, word relocations only.
9. Do not rely on `tk_dis_dsp` and interrupt disabling as data protection (§16).

### 17.5 The "without the camera" mode: the application alone owns the screen and the buttons

While the camera UI tasks are running, they redraw the layer over
the application and react to the buttons [CAM]. To prevent this, the application
suspends the six UI tasks (the names taken off the camera over USB):
`APPIDLE`, `APPMENU`, `APPPLAY`, `APPLV`, `APPMSG`, `APPTHUMB`.

The order ([`emulator/tools/nka/snake_x.c`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/nka/snake_x.c)):

```
tk_dly_tsk(300)            ← the menu handler has returned
read the files from the card    ← BEFORE suspending the UI
ui_suspend(ids)            ← tk_sus_tsk on the six tasks
z50_osd_save               ← a copy of the layer (about 1 MB from malloc)
wait for the buttons to be released
… work …
wait for MENU to be released
z50_osd_restore
ui_resume(ids)             ← tk_rsm_tsk in the reverse order
```

- The task ID by name is found by `task_by_name` in the kernel task table: the pointer
  `0xc18fff98`, cells of `0xd8` bytes, `+8` the ID, `+0xcc` the name [CAM, read over USB].
- Only the UI is stopped. Live view, the sensor, recording, USB keep
  working.
- **The risk per the specification:** `tk_sus_tsk` may stop a task in the middle
  of a memory allocation, and then a deadlock is possible (§18.1). Therefore
  the UI is stopped at a quiet moment (300 ms after the row is chosen,
  when the menu is doing nothing), the files are read in advance, and
  between `ui_suspend` and `ui_resume` no camera services are called that may wait on
  these tasks.
  In practice the applications work [CAM], but there is no guarantee.
- Not known [UNKNOWN]: what the camera does with the presses accumulated in the queues
  of the stopped tasks; whether the memory suffices for the layer copy in all modes;
  whether the auto power-off fires during a game; whether the touch works with
  the UI suspended.

### 17.6 What is missing and what is not verified

- **Sound.** The camera's signal is a tone generator of two pitches, unfit for music.
  PCM playback goes through the same stream as the microphone (the messages
  `0x42040105` open → `0x42040109` buffer → `0x42040107` start; the buffer
  parameters are at the address `0xc1d497dc`). In shooting mode the stream is busy
  with the microphone level indicator. Not known: the protocol for refilling
  the buffer (the event `0x4314001b`) and how to stop and give back the microphone stream.
  Details — [AUDIO-STACK-RU.md](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/docs/research/AUDIO-STACK-RU.md).
- **Restart at exit.** The kernel chain `0x1003ac2c` → `0x10038a14`
  (`<< SYSTEM RESTART >>`) → `tm_exit(-1)` was found statically. What `tm_exit`
  does on this camera is not known; the watchdog timer in the production firmware
  is disabled. The worst expected outcome of the trial — a hang until the battery is removed.
- **Super Mario Bros.** was not run by us in the NES emulator (there is no game file);
  the 6502 processor was checked against a reference, and the picture on our own test
  cartridge.
- **Photo mode, several applications, a selection menu** — not done.

### 17.7 An application template

```c
#include <stdint.h>
#include "fw/app_api.h"
#include "z50.h"          /* emulator/tools/nka */
#include "exclusive.h"    /* only if the "without the camera" mode is needed */

static int32_t ui[UI_TASK_COUNT];

int32_t my_main(const app_api_t *api, uint32_t argc, const char *arg)
{
    z50_osd_save_t saved;
    (void)argc; (void)arg;
    if (api->version < NKA_API_VERSION) { return -1; }
    api->tk_dly_tsk(300);                               /* the menu handler has returned */
    if (!z50_osd(api, &saved.s)) { return -2; }         /* the screen layer not recognized */
    /* here: reading the files from the card (z50_open_read / z50_read) */
    ui_suspend(ui);
    z50_osd_save(api, &saved);
    for (int i = 0; i < 90 && z50_keys(api); i++) { api->tk_dly_tsk(33); }

    while (!(z50_keys(api) & Z50_MENU) && !*api->stop_request) {
        z50_osd_t s;
        api->tk_dly_tsk(33);                            /* mandatory in every pass */
        if (!z50_osd(api, &s)) { break; }
        /* drawing into s.color (the pairs [Y0,Y1,U,V]) and s.alpha */
        z50_osd_flush(api, &s);                         /* cache_clean over the layer */
    }

    for (int i = 0; i < 60 && (z50_keys(api) & Z50_MENU); i++) { api->tk_dly_tsk(33); }
    z50_osd_restore(api, &saved);
    ui_resume(ui);
    return 0;
}
```

The exact signatures and the fields of `z50_osd_t` are in `z50.h`. Working samples:
`snake_main.c` (on top of the UI), `snake_x.c` (without the camera), `nes/nes_main.c`
(file reading, fast frame output), `hello.c` (a check of the loader in QEMU),
`sustest.c` (a trial call of the kernel in QEMU).

### 17.8 Building and the verification order

1. The source `emulator/tools/nka/<name>.c`, a line in the `APPS` dictionary in
   [`emulator/tools/build_nka.py`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/tools/build_nka.py); the build `build_nka.py <name> --output <file>`
   (arm-none-eabi-gcc, Thumb, address 0; the image and the bss — no more than 512 KB each).
2. The logic without the camera — as a separate file and a test on the PC (like `snake_core.c` and
   `tools/test_snake_host.py`).
3. The application as a whole — in Unicorn with substitute services
   ([`emulator/test_apps_s140.py`](https://github.com/n510z/z50-qemu-emulator/blob/main/workspace-2026-12-16/emulator/test_apps_s140.py), the `Machine` class).
4. A new firmware or kernel call — first in QEMU on the real kernel: the probe
   writes the result into a file on the card (`sustest.c`, `emulator/diag_task_probe.py
   --mounted-sd`; on a busy computer — `emulator/slow_host.py K …`).
5. Only after that — the file onto the card under the name `SNAKE.NKA`, the video mode,
   the "Apps" row.

Mark the result of each step with its class ([UNI], [QEMU], [CAM]); passing a test in
Unicorn does not prove it works on the camera.

---

## 18. Lessons from the courses, release notes and related specifications

Here is collected what was found in the TRON Forum training courses and in the release
notes. The courses describe the single-core T-Kernel 2.0, μT-Kernel and μITRON; the rules
are common for the family, but before applying them to the Z50 cross-check with §16 (SMP) and with the
SVC-MAP. The file abbreviations (`third_party/tron_forum/txt/`): "μTK" —
`up_2018_04_TEF071-W003-171121_02.txt`; "K2" —
`up_2016_09_TEF071-W003-160910_02.txt`; "K19" —
`up_2019_05_TEF071-W003-190515_01.txt`; "UI" —
`up_2015_03_TEF071-W003-160519_02.txt`; "IT" —
`up_2016_09_TEF071-W003-161026_01.txt`; "TEF022" —
`th_specifications_ja_TEF022-W001-01.00.00_ja.txt`; "μTK3" —
`up_2015_03_utk3_30000_191211_en.txt`.

### 18.1 Tasks

- A task in C ends with `tk_ext_tsk` or `tk_exd_tsk`; a plain `return`
  is not allowed — the return address is undefined (μTK l.893-899, K2 l.1786-1794).
- **On task termination the kernel does not free its resources, except the mutexes**:
  the application frees the semaphores, memory blocks and the rest (μTK l.849-851).
- **`tk_ter_tsk` and `tk_sus_tsk` "must not be used in principle"**: the task
  may be in a transient state (for example, inside a call that allocates or
  frees memory). Forced termination in such a state is not
  guaranteed, and suspension may lead to a deadlock. The calls
  are intended for debuggers and similar OS-close subsystems (μTK
  l.368-374; the same in K2 l.1799-1805). Instead of terminating someone else's task — `tk_rel_wai`,
  `tk_dis_wai` or a "stop yourself" flag that the task checks itself (K2
  l.1826-1835). How this is accounted for by us — §17.5.
- The suspension requests nest: as many times as `tk_sus_tsk` was called, that
  many `tk_rsm_tsk` are needed (μTK l.1017-1025).
- Task switching happens only on an event, that is, on a system
  call. A task that makes no calls does not give up the processor (K2 l.458-463).
  Hence the rule "`tk_dly_tsk` in every loop".
- Equal priority — an FCFS queue; a task that leaves a wait joins
  the end of its group (μTK l.249-259, 291-293).
- Make the tasks event-driven: wait while there is no event. Do not split into too
  fine tasks — the switches cost time. Distribute processing with a different rhythm
  across different tasks (IT l.843-859; UI l.2266-2304).
- Priorities: at first the same for everyone, then raise only the critical ones;
  the background ones get the lowest (IT l.804-828).

### 18.2 Waiting and timeouts

- The wakeup requests **accumulate**: a `tk_wup_tsk` for a non-sleeping task
  is remembered, and the next `tk_slp_tsk` does not wait. The counter is zeroed at
  task start (μTK l.1017-1021; μTK3 l.2913-2915). To reset —
  `tk_can_wup` (there is no wrapper in the Z50).
- `tk_wup_tsk` cannot wake the calling task (TEF022 l.3255-3257).
- For a simple delay — `tk_dly_tsk`, not `tk_slp_tsk`. `tk_slp_tsk`
  is intended for applications; intermediate code should not use it:
  the wakeups from different places will get mixed up (μTK3 l.2921-2935).
- `tk_slp_tsk(tmout ≤ −2)` → `E_PAR` (μTK3 l.2901-2904).
- The timeout: `TMO_POL = 0` — polling, `TMO_FEVR = −1` — wait forever, otherwise
  milliseconds. A timeout will not fire earlier than the specified time; with a 1 ms tick
  **a 1 ms timeout fires on the second tick** (μTK3 l.1792-1794, 1842-1845).
  In the Z50 the tick is 1 ms (§1.1), so `tk_dly_tsk(1)` gives from 1 to 2 ms.
- A call that returned `E_TMOUT` must not change the system state (μTK3
  l.1775-1782).
- The `_u` types (microseconds) are available only with `TK_SUPPORT_USEC` (μTK3
  l.1838-1840); the Z50 kernel has no `_u` calls (§14, G3).
- The "periodic work" pattern: the cyclic handler does `tk_wup_tsk`,
  the task spins `while (1) { tk_slp_tsk(TMO_FEVR); … }` (μTK l.1078-1082,
  3117-3155).

### 18.3 Synchronization and handlers

- A semaphore — counted resources; an eventflag — notification by bits; a mailbox —
  passing a **pointer** (after `tk_snd_mbx` the sender does not touch the message);
  a message buffer — a copy; a mutex — exclusion with protection from priority
  inversion (K2 l.768-967; UI l.1151-1154, 2417).
- A mutex: `TA_INHERIT` or `TA_CEILING` (`ceilpri` — the highest base
  priority among the users; a violation → `E_ILUSE`). Only the
  owner may release it (μTK l.1628-1696). For data protection — a mutex, not a semaphore
  (UI l.2190-2192).
- A deadlock: free the resources in the order reverse to their acquisition
  (UI l.2149-2152).
- A semaphore with `TA_TFIFO`: the first task in the queue with a large request holds
  everyone behind itself; `TA_CNT` does not mean "the smaller request first" (μTK l.1119-1141).
- An eventflag: `TA_WSGL` — a single waiting task; the one released is not
  necessarily the first in the queue (μTK l.1271-1293). Data transfer from
  a handler: `tk_set_flg` in the handler, `tk_wai_flg(…, TWF_ORW | TWF_CLR, …)`
  in the task (μTK l.1391-1405). A zero value cannot be passed by the flag — an offset is added (μTK l.2937, 3367-3374).
- A handler in C (`TA_HLNG`) **does not call `tk_ret_int`** — the kernel does the return
  (K2 l.1159-1162). Matches §6.
- A handler is short: only clear the cause and signal the task. Heavy
  computation in a handler led to lost interrupts (IT l.889-899; UI
  l.1781-1786). An overflow check is useful: whether the previous
  interrupt has been processed by the time the next one arrives.
- Two driver styles: all the work in the handler (fast, but disturbs the others) or
  the handler wakes the driver task (safer, a bit slower) (UI l.2919-2930).
- A cyclic handler: the period counts from creation; `cyctim` is not equal to
  0; `TA_PHS` keeps the phase after `tk_sta_cyc`. An alarm is one-shot
  (μTK l.2426-2487, 2563-2568).
- The object name for the debugger — up to 8 bytes (μTK l.907-909); in the Z50 this is `TA_ONAME`.
- Write the error codes with the `E_xxx` macros, not with numbers (μTK l.665-670).

### 18.4 Known bugs of the family kernels (from the release notes)

The Z50 kernel is a separate branch (SMP 1.00.01), and whether these bugs are present
in it is not verified [HYP]. The list is useful as a catalogue of the places where boundary
cases should not be trusted.

| bug in an old version | source |
|---|---|
| `tk_get_mpl`/`tk_cre_mpl` with a size of `0x7ffffff9…0x7fffffff` succeeded (the size was rounded down to 0) | T-Kernel 2.01.00, `pdf_extra/github/tkernel_2_doc_en_Ver2.01.00.txt` l.21-33 |
| `tk_opn_dev`/`tk_cls_dev` from several tasks without `TDA_OPENREQ` could return earlier than the driver function had finished | ibid., l.39-72 |
| `tk_srea_dev`/`tk_swri_dev` left the request unfinished on `E_ABORT` or when another task was waiting in `tk_wai_dev` | ibid., l.80-90 |
| `tk_ena_dsp` with a switch woke a task with interrupts disabled | μT-Kernel 1.01.00, `txt/download_image_data_releasenote_utk_TEF020-W012-01.00.02.txt` l.11 |
| `tk_ref_tsk`/`td_ref_tsk` for a waiting task returned the RUN state | ibid., l.12 |
| `tk_sig_sem` did not notice the counter overflow | ibid., l.13 |
| a message larger than the buffer left the following senders in the queue | ibid., l.14 |
| `tk_ref_mbf` showed the size of the next message as 0 with waiting senders | ibid., l.15 |
| `tk_get_mpl` with a size larger than the pool went into a wait instead of an error | ibid., l.17 |
| alarms started at the same time in the order ALM1, ALM2 fired in the reverse order | ibid., l.18 |
| kernel memory leaks and leaks of the variable-size pool blocks | μT-Kernel 1.01.01, `…TEF020-W012-01.00.04.txt` l.12-17 |
| `bms_printf` replaced by `tm_printf`/`tm_sprintf`; `BOOL` became `UINT`; `tkse/` removed, the bit functions moved into `libsys` | T-Kernel 2.01.03 and 2.02.00, `tkernel_2_doc_en_Ver2.01.03.txt` l.10, `…Ver2.02.00.txt` l.29-62 |

### 18.5 Differences from μITRON and other family kernels

- T-Kernel has no static API: the objects are created by calls, the IDs are issued by the kernel
  (μTK l.157-158; TEF022 l.717-718).
- Both `stacd` and `exinf` are passed to the task (in μITRON `sta_tsk` substituted `exinf`)
  (TEF022 l.608-622).
- There is no analogue of `act_tsk` with a launch queue: use
  `tk_slp_tsk`/`tk_wup_tsk` or `tk_ext_tsk`/`tk_sta_tsk` (TEF022 l.699-702).
- `E_NOID`, `E_WBLK`, `E_BOVR` are **not defined** in T-Kernel (TEF022 l.3143-3145);
  −34 in T-Kernel is `E_LIMIT`. There is no `MERCD`/`SERCD` in μT-Kernel.
- Polling (`TMO_POL`) from a handler and while dispatching is disabled —
  at the implementation's discretion (TEF022 l.2075-2076, 2692-2693).
- μT-Kernel for Cortex-M (the FM3 port) is another world: Thumb-2 only, a single
  SVC mode, the protection levels 1–3 equated to 0, no separate interrupt stack
  (`txt/up_2023_04_TEF020-W025-01.01.03_en.txt` l.99-117). Do not apply to the Z50.
- TRON Safe Kernel (`pdf/up_2015_03_TEF028-W001-01.00.00_en.pdf`) — a separate
  specification with the `ts_`/`tn_` calls; it has no relation to the Z50.
- T-Format (3), the C naming rules (TEF040-S103): the name of an exported symbol
  includes the manufacturer code, parts of 2–8 characters `a-z0-9`. Not mandatory
  for our code.

### 18.6 Drivers and applications on the T-Engine model (for reference)

- A sample application structure from the TRONWARE 89 article
  (`txt/th_specifications_ja_TW89_P.23-29.txt` l.84-116, partially readable):
  `usermain()` only starts the application's initial task; the initial task
  starts the main one and sleeps (`tk_slp_tsk(TMO_FEVR)`); the main one ends with
  `tk_rel_wai(initial)` and `tk_exd_tsk()`. Adding one's own system calls
  is recommended through an extended SVC (a subsystem).
- The standard T-Engine audio driver (`txt/TEF040-S213-01.00.00_en.txt` l.84-88):
  `tk_opn_dev`, `tk_cls_dev`, `tk_wai_dev`, the pairs `tk_wri_dev`/`tk_swri_dev` for
  playback and `tk_rea_dev`/`tk_srea_dev` for recording. In the Z50 the device
  manager is not used by the firmware (§7.1); the sound goes through the Nikon
  services (§17.6).
- The μT-Kernel 3.0 BSP2 courses (2024–2026): busy polling blocks the other
  tasks; the notification from a handler to a task should be done with the OS means
  (`txt/up_2024_06_c5760983d1943ea4980f3e200d420e10.txt` l.398-402).
