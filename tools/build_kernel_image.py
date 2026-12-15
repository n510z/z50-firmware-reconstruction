#!/usr/bin/env python3
"""build_kernel_image.py — сборка EG-RECON v2: ОФИЦИАЛЬНЫЙ T-Kernel 2.0
(third_party/tkernel_2, T-License 2.0) + наш порт z50a15 + main-задача.

Без make/perl: прямые вызовы arm-none-eabi-gcc. Результат:
  build/EG-RECON-V2.BIN (0xFF-паддинг до контракта загрузчика)
  build/EG-RECON-V2-manifest.json (sha256, символы верификации)
Запуск: python tools/build_kernel_image.py
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TK = ROOT / "third_party" / "tkernel_2"
OUT = ROOT / "build"
IMG = ROOT / "firmware" / "image"

GCC_CANDIDATES = [
    ROOT / ".toolchain/xpack-arm-none-eabi-gcc-15.2.1-1.1/bin/arm-none-eabi-gcc.exe",
    Path("arm-none-eabi-gcc"),
]

ARM_FLAGS = ["-mcpu=cortex-a15", "-marm", "-mfloat-abi=soft",
             "-mno-unaligned-access", "-O2",
             "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
             "-fomit-frame-pointer", "-Wall", "-Wno-unused-function"]

# Ядро: официальные исходники (kernel core)
TK_SRC = TK / "kernel" / "tkernel" / "src"
KERNEL_CORE = [
    "tkstart.c", "timer.c", "wait.c", "task.c", "klock.c",
    "task_manage.c", "task_sync.c",
    "semaphore.c", "mutex.c", "eventflag.c",
    "mailbox.c", "messagebuf.c", "rendezvous.c",
    "mempool.c", "mempfix.c", "time_calls.c", "misc_calls.c",
    "subsystem.c", "objname.c", "version.c",
]
CPU_PORT = TK / "kernel" / "sysdepend" / "cpu" / "z50a15"
CPU_SRC = ["cpu_calls.c", "cpu_init.c", "cpu_support.S", "vectors.S", "cache.c", "chkplv.c"]
SMGR_SRC = TK / "kernel" / "sysmgr" / "src"
SMGR = ["system.c", "imalloc.c"]
LIBSTR = TK / "lib" / "libstr" / "src"
LIBSYS = TK / "lib" / "libsys" / "src"
LIBSYS_SRC = ["bitset.c", "bitsset.c", "bitclr.c", "bitsclr.c",
              "bitsearch0.c", "bitsearch1.c", "bitnot.c", "bittest.c"]
DEV_PORT = TK / "kernel" / "sysdepend" / "device" / "z50a15"
DEV_SRC = ["tkdev_init.c", "cntwus.c", "power.c"]

INCLUDES = [
    TK / "include",
    SMGR_SRC,
    TK / "kernel" / "tkernel" / "src",
    CPU_PORT,
    DEV_PORT,
    TK / "kernel" / "sysdepend" / "device" / "z50a15",
]

STD_KRNL = ["-std=gnu89"]
STD_OUR  = ["-std=gnu11"]

DEFINES = ["-D_Z50A15_", "-DTKERNEL=1", "-DDEBUGMODE=1"]

EG_FLASH_SIZE = 31404090
VERIFY_SYMS = ("_vector_start", "recon_checkpoint", "recon_results",
               "kernel_results", "init_task", "t_kernel_main",
               "kernel_main_task", "vectors_start")


def find_gcc() -> str:
    for c in GCC_CANDIDATES:
        if Path(c).exists():
            return str(c)
        import shutil
        w = shutil.which(str(c))
        if w:
            return w
    print("arm-none-eabi-gcc не найден", file=sys.stderr)
    sys.exit(2)


def run(cmd) -> str:
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print("FAIL:", " ".join(map(str, cmd[:6])), "…")
        print(r.stderr[-4000:])
        sys.exit(1)
    return r.stdout


def main() -> int:
    gcc = find_gcc()
    bindir = str(Path(gcc).parent)
    import os
    env_path = bindir + os.pathsep + os.environ.get("PATH", "")

    OUT.mkdir(exist_ok=True)
    objs = []

    def compile_one(src: Path, extra=()):
        obj = OUT / "kernel" / (src.stem + ".o")
        obj.parent.mkdir(exist_ok=True)
        cmd = [gcc, *ARM_FLAGS, *extra, "-nostdlib", "-c", str(src), "-o", str(obj)]
        for inc in INCLUDES:
            cmd += ["-I", str(inc)]
        cmd += DEFINES
        r = subprocess.run(cmd, capture_output=True, text=True,
                           env={**os.environ, "PATH": env_path})
        if r.returncode != 0:
            print("COMPILE FAIL:", src.name)
            print(r.stderr[-5000:])
            sys.exit(1)
        objs.append(obj)

    for f in KERNEL_CORE:
        compile_one(TK_SRC / f, extra=STD_KRNL)
    for f in CPU_SRC:
        compile_one(CPU_PORT / f, extra=STD_KRNL)
    for f in DEV_SRC:
        compile_one(DEV_PORT / f, extra=STD_KRNL)
    compile_one(LIBSTR / "string.c", extra=STD_KRNL)
    compile_one(IMG / "kernel_libc.c", extra=STD_OUR)
    for f in LIBSYS_SRC:
        compile_one(LIBSYS / f, extra=STD_KRNL)

    # наш main + selftest (selftest включает mem.c/stubs.c)
    compile_one(IMG / "selftest.c", extra=STD_OUR)
    compile_one(IMG / "kernel_main.c", extra=STD_OUR)
    compile_one(ROOT / "firmware" / "src" / "drivers" / "imp_tiles.c", extra=STD_OUR)
    compile_one(IMG / "tk_syslib.S")
    compile_one(IMG / "tk_wrappers.S")

    # start_v2.S
    obj = OUT / "kernel" / "start_v2.o"
    r = subprocess.run([gcc, *ARM_FLAGS, "-nostdlib", "-c",
                        str(IMG / "start_v2.S"), "-o", str(obj)],
                       capture_output=True, text=True,
                       env={**os.environ, "PATH": env_path})
    if r.returncode != 0:
        print("COMPILE FAIL: start_v2.S")
        print(r.stderr[-5000:])
        sys.exit(1)
    objs.insert(0, obj)

    # конфиги (SYSCONF/DEVCONF -> C)
    sysconf_c = OUT / "kernel" / "sysconf.c"
    devconf_c = OUT / "kernel" / "devconf.c"
    compile_one(sysconf_c)
    compile_one(devconf_c)

    # линк
    elf = OUT / "EG-RECON-V2.elf"
    binf = OUT / "EG-RECON-V2.BIN"
    run([gcc, *ARM_FLAGS, "-nostdlib",
         "-Wl,-T," + str(IMG / "recon_v2.ld"), "-Wl,--build-id=none",
         "-Wl,-Map," + str(OUT / "EG-RECON-V2.map"),
         "-o", str(elf), *[str(o) for o in objs], "-lgcc"])
    run([str(Path(bindir) / "arm-none-eabi-objcopy.exe"), "-O", "binary",
         str(elf), str(binf)])

    # символы
    syms = {}
    nm = run([str(Path(bindir) / "arm-none-eabi-nm.exe"), str(elf)])
    for line in nm.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] in VERIFY_SYMS:
            syms[parts[2]] = int(parts[0], 16)

    data = binf.read_bytes()
    code_size = len(data)
    if len(data) < EG_FLASH_SIZE:
        data = data + b"\xFF" * (EG_FLASH_SIZE - len(data))
        binf.write_bytes(data)

    import hashlib
    manifest = {
        "image": "EG-RECON-V2.BIN",
        "built_from": "third_party/tkernel_2 (T-License) + firmware/kernel port z50a15 + firmware/image/{start_v2.S,selftest.c,kernel_main.c}",
        "origin": "source-only; stock EG bytes were NOT used",
        "code_size": code_size,
        "padding": "0xFF erased-flash fill to EG flash partition size (loader contract)",
        "entry": hex(syms.get("_vector_start", 0x10020000)),
        "load_address": "0x10020000",
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "symbols": {k: hex(v) for k, v in sorted(syms.items())},
        "checkpoint": hex(syms.get("recon_checkpoint", 0)),
        "results_symbol": "recon_results",
        "kernel_results_symbol": "kernel_results",
        "toolchain": "15.2.1",
    }
    (OUT / "EG-RECON-V2-manifest.json").write_text(
        json.dumps(manifest, indent=2), encoding="utf-8")
    print(json.dumps(manifest, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
