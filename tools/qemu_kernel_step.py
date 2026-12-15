#!/usr/bin/env python3
"""qemu_kernel_step.py — пошаговая диагностика окна между возвратом K1
(tk_get_tid) и вторым syscall (tk_cre_flg) в EG-RECON-V2/QEMU.

Запускает образ, ловит l_retsvc call_entry 2-й раз, дальше пошагово
(--steps инструкций) логирует pc/r9/r10/fp/sp/lr/cpsr/[ctxtsk].
"""
import json
import os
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

CE = 0x10031DB0          # call_entry (текущая сборка)
L_RETSVC = CE + 0xD4     # 0x10031e84
TIMER = 0x10032160       # timer_handler_startup


def main() -> int:
    steps = int(sys.argv[1]) if len(sys.argv) > 1 else 260
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    checkpoint = int(manifest["checkpoint"], 16)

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
    out = ROOT / "build" / "qemu-trace" / "step-trace.log"
    out.parent.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
    env["Z50_MMIO_QUIET"] = "1"
    env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
    env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])

    log = out.open("w", encoding="utf-8")
    proc = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=log,
                            stderr=subprocess.STDOUT, env=env,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    remote = None
    lines = []
    try:
        remote = Remote(port)
        remote.command("?")
        assert remote.command(f"Z1,{L_RETSVC:x},4") == "OK"
        assert remote.command(f"Z1,{TIMER:x},4") == "OK"
        remote.send("c")
        remote.sock.settimeout(120)
        hits = 0
        while hits < 2:                       # 1-й hit = K1 l_retsvc, 2-й = K2
            remote.receive()
            thread = "p1"                     # не критично: Hg по строке
            hits += 1
            remote.send("s")                  # шаг поверх re-trap
            remote.receive()
            regs = remote.registers()
            lines.append(f"# l_retsvc hit #{hits}: pc={regs['r15']} "
                         f"r9={regs['r9']} sl={regs['r10']} fp={regs['r11']} "
                         f"sp={regs['r13']} lr={regs['r14']} cpsr={regs.get('cpsr')}")
            if hits == 1:
                remote.send("c")              # K1 дальше не интересует
        # ---- пошаговое окно ----
        for i in range(steps):
            regs = remote.registers()
            pc = int(regs["r15"], 16)
            line = (f"{i:03d} pc={regs['r15']} r9={regs['r9']} "
                    f"sl={regs['r10']} fp={regs['r11']} sp={regs['r13']} "
                    f"lr={regs['r14']} r0={regs['r0']} r2={regs['r2']} "
                    f"cpsr={regs.get('cpsr')}")
            lines.append(line)
            if pc == TIMER:
                lines.append(">>> TIMER HANDLER HIT")
                break
            if pc == checkpoint:
                lines.append(">>> CHECKPOINT")
                break
            remote.send("s")
            remote.sock.settimeout(30)
            remote.receive()
    except Exception as exc:
        lines.append(f"ERROR {exc!r}")
    finally:
        if remote:
            remote.sock.close()
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
        log.close()
    text = "\n".join(lines)
    out.with_suffix(".txt").write_text(text, encoding="utf-8")
    print(text[-6000:])
    return 0


if __name__ == "__main__":
    sys.exit(main())
