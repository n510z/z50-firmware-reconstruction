#!/usr/bin/env python3
"""qemu_kernel_diag.py — диагностический прогон EG-RECON-V2: ловит либо
checkpoint, либо z50_dabort_park (данные abort), либо timer-хендлер.

Читает: dabort_info, ctxtsk/schedtsk, kernel_results, recon_results.
"""
import json
import os
import re
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
try:
    from paths import EMU  # единая точка (env Z50_EMU_ROOT)
except ImportError:
    import sys, pathlib
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
    from paths import EMU

sys.path.insert(0, str(EMU / "upstream/z30-qemu/tools"))
from rsp import Remote  # noqa: E402

QEMU = EMU / "emulator" / ".build" / "build" / "qemu-system-arm.exe"
IMAGE = ROOT / "build" / "EG-RECON-V2.BIN"
MANIFEST = ROOT / "build" / "EG-RECON-V2-manifest.json"
MAP = ROOT / "build" / "EG-RECON-V2.map"


def sym_addr(name):
    if not MAP.exists():
        return None
    m = re.search(rf"^\s+0x([0-9a-f]+)\s+{re.escape(name)}\b",
                  MAP.read_text(encoding="utf-8", errors="replace"), re.M)
    return int(m.group(1), 16) if m else None


def u32(remote, addr):
    return int.from_bytes(remote.memory(addr, 4), "little")


def read_results(remote, addr, magic_expected, max_items=32):
    blob = remote.memory(addr, 8 + max_items * 16)
    magic, count, passed, failed = struct = __import__("struct").unpack_from("<4I", blob, 0)
    items = []
    for i in range(min(count, max_items)):
        import struct as st
        tid, ok, expect, got = st.unpack_from("<4I", blob, 8 + i * 16)
        items.append(dict(id=tid, ok=bool(ok), expect=expect, got=got))
    return dict(magic=hex(magic), count=count, passed=passed, failed=failed,
                items=items,
                verdict="PASS" if (magic == magic_expected and failed == 0
                                   and passed == count and count > 0) else "FAIL")


def main() -> int:
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    checkpoint = int(manifest["checkpoint"], 16)
    da = sym_addr("dabort_info") or 0xc1802300
    park = sym_addr("z50_dabort_park")
    timer = sym_addr("timer_handler_startup")
    ctxtsk_a = sym_addr("ctxtsk")
    schedtsk_a = sym_addr("schedtsk")
    kr_addr = int(manifest["symbols"]["kernel_results"], 16)
    rc_addr = int(manifest["symbols"]["recon_results"], 16)
    print(f"checkpoint={checkpoint:#x} dabort_park={park:#x} "
          f"timer={timer:#x} dabort_info={da:#x}")

    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]
    command = [
        str(QEMU), "-M", "nikon-z50-display", "-smp", "2",
        "-accel", "tcg,thread=single", "-display", "none", "-serial", "none",
        "-monitor", "none", "-chardev", "stdio,id=z50uart",
        "-bios", str(IMAGE),
        "-device", "loader,addr=0x10020000,cpu-num=0",
        "-device", "loader,addr=0x10020000,cpu-num=1",
        "-gdb", f"tcp:127.0.0.1:{port}", "-S",
        "-icount", "shift=6,align=off,sleep=off", "-d", "guest_errors",
    ]
    out_dir = ROOT / "build" / "qemu-evidence"
    out_dir.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
    env["Z50_MMIO_QUIET"] = "1"
    env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
    env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])

    report = {}
    proc = subprocess.Popen(command, stdin=subprocess.DEVNULL,
                            stdout=(out_dir / "diag-boot.log").open("w", encoding="utf-8"),
                            stderr=subprocess.STDOUT, env=env,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    remote = None
    try:
        remote = Remote(port)
        remote.command("?")
        for name, a in (("checkpoint", checkpoint), ("dabort_park", park),
                        ("timer1st", timer)):
            if a:
                assert remote.command(f"Z1,{a:x},4") == "OK", name
        remote.send("c")
        remote.sock.settimeout(120)
        packet = remote.receive()
        if "thread:" in packet:
            remote.command("Hg" + packet.split("thread:")[1].split(";")[0])
        remote.send("s")
        remote.receive()
        regs = remote.registers()
        pc = int(regs["r15"], 16)
        report["stop_pc"] = hex(pc)
        if pc == park or (pc & ~1) == (park & ~1):
            dfar, dfsr, lrabt = u32(remote, da), u32(remote, da + 4), u32(remote, da + 8)
            report["dabort"] = dict(dfar=hex(dfar), dfsr=hex(dfsr),
                                    lr_abt=hex(lrabt))
            report["verdict"] = "DABORT"
        elif (pc & ~1) == (timer & ~1):
            report["verdict"] = "TIMER_FIRST_TICK"
            report["regs"] = {k: regs[k] for k in
                              ("r0", "r1", "r2", "r9", "r10", "r11", "r12",
                               "r13", "r14", "r15")}
        elif (pc & ~1) == (checkpoint & ~1):
            report["verdict"] = "CHECKPOINT"
            report["selftest"] = read_results(remote, rc_addr, 0x5245434F)
            report["kernel"] = read_results(remote, kr_addr, 0x4B524E31)
            report["verdict"] = ("PASS" if report["selftest"]["verdict"] == "PASS"
                                 and report["kernel"]["verdict"] == "PASS"
                                 else "RESULTS_FAIL")
        else:
            report["verdict"] = f"OTHER_STOP {pc:#x}"
        if ctxtsk_a:
            report["ctxtsk"] = hex(u32(remote, ctxtsk_a))
            report["schedtsk"] = hex(u32(remote, schedtsk_a))
    except Exception as exc:
        report["error"] = repr(exc)
        report["verdict"] = "ERROR"
    finally:
        if remote:
            remote.sock.close()
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
    (out_dir / "diag.json").write_text(json.dumps(report, indent=2),
                                       encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0 if report.get("verdict") in ("PASS",) else 1


if __name__ == "__main__":
    sys.exit(main())
