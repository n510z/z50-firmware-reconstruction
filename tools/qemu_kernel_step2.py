#!/usr/bin/env python3
"""qemu_kernel_step2.py — ловит заданную точку и прошагывает от неё.

Использование: python tools/qemu_kernel_step2.py <bp_hex> <steps> [skip_hits]
  bp_hex    — адрес точки останова (напр. 10031e84 = l_retsvc)
  steps     — сколько инструкций прошагать
  skip_hits — сколько попаданий пропустить до начала шагания (по умолч. 1)
"""
import json
import os
import socket
import subprocess
import sys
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

TIMER = 0x10032160


def mem_words(remote, addr, n):
    try:
        blob = remote.memory(addr, n * 4)
        return [f"{int.from_bytes(blob[i*4:i*4+4],'little'):08x}" for i in range(n)]
    except Exception as e:
        return [f"ERR{e!r}"]


def main() -> int:
    bp = int(sys.argv[1], 16)
    steps = int(sys.argv[2]) if len(sys.argv) > 2 else 200
    skip = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))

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
    out = ROOT / "build" / "qemu-trace" / "step2.txt"
    out.parent.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
    env["Z50_MMIO_QUIET"] = "1"
    env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
    env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])

    proc = subprocess.Popen(command, stdin=subprocess.DEVNULL,
                            stdout=out.with_suffix(".log").open("w", encoding="utf-8"),
                            stderr=subprocess.STDOUT, env=env,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    remote = None
    lines = []
    try:
        remote = Remote(port)
        remote.command("?")
        assert remote.command(f"Z1,{bp:x},4") == "OK"
        remote.send("c")
        remote.sock.settimeout(120)
        hits = 0
        while hits < skip:
            remote.receive()
            hits += 1
            if hits < skip:
                remote.send("s")
                remote.receive()
                remote.send("c")
        # ---- стоим на bp: дамп ----
        regs = remote.registers()
        lines.append(f"=== bp {bp:#x} (hit #{hits}) ===")
        for k in ("r0", "r1", "r2", "r3", "r4", "r9", "r10", "r11", "r12",
                  "r13", "r14", "r15"):
            lines.append(f"  {k}={regs[k]}")
        lines.append(f"  cpsr={regs.get('cpsr')}")
        sp = int(regs["r13"], 16)
        lines.append(f"  stack@sp: {' '.join(mem_words(remote, sp, 10))}")
        lines.append(f"  ctxtsk: {mem_words(remote, 0xc18002c4, 1)}")
        # ---- пошагово ----
        for i in range(steps):
            remote.send("s")
            remote.sock.settimeout(30)
            remote.receive()
            regs = remote.registers()
            pc = int(regs["r15"], 16)
            line = (f"{i:03d} pc={regs['r15']} r0={regs['r0']} r1={regs['r1']} "
                    f"r2={regs['r2']} r3={regs['r3']} r4={regs['r4']} "
                    f"r9={regs['r9']} sl={regs['r10']} fp={regs['r11']} "
                    f"ip={regs['r12']} sp={regs['r13']} lr={regs['r14']} "
                    f"cpsr={regs.get('cpsr')}")
            if i < 8 or pc == bp or pc == TIMER or pc < 0x10020000:
                sp2 = int(regs["r13"], 16)
                line += f"  [sp]={' '.join(mem_words(remote, sp2, 6))}"
            lines.append(line)
            if pc == TIMER:
                lines.append(">>> TIMER HIT")
                break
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
    text = "\n".join(lines)
    out.write_text(text, encoding="utf-8")
    print(text[:5500])
    return 0


if __name__ == "__main__":
    sys.exit(main())
