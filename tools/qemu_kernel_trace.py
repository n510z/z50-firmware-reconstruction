#!/usr/bin/env python3
"""qemu_kernel_trace.py — трассировка первого svc-окна EG-RECON-V2 в QEMU.

Цель: поймать момент повреждения r9/r10/fp между входом в call_entry и
l_retsvc (диагноз bring-up: abort str r2,[r9,#220] при r9=0).

Точки останова (адреса из build/EG-RECON-V2.map текущей сборки):
  call_entry, call_entry+0xD4 (l_retsvc), call_entry+0xE0 (зона падежа),
  timer_handler_startup, _tk_ret_int, dispatch_entry.
На каждом попадании — полный дамп регистров + верх SVC/IRQ стеков.

Запуск: python tools/qemu_kernel_trace.py [--max-steps N]
"""
import argparse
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
OUT_DIR = ROOT / "build" / "qemu-trace"

REG_NAMES = ["r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8",
             "r9", "r10", "r11", "r12", "r13", "r14", "r15"]
# человеческие имена для печати
ALIAS = {"r13": "sp", "r14": "lr", "r15": "pc"}


def reg(regs: dict, name: str) -> str:
    return regs.get(name, "?")


def sym_addr(name: str) -> int | None:
    if not MAP.exists():
        return None
    pat = re.compile(rf"^\s+0x([0-9a-f]+)\s+{re.escape(name)}\b", re.M)
    m = pat.search(MAP.read_text(encoding="utf-8", errors="replace"))
    return int(m.group(1), 16) if m else None


def fmt_regs(regs: dict) -> dict:
    out = {n: regs.get(n) for n in REG_NAMES}
    out["cpsr"] = regs.get("cpsr")
    return out


def dump_mem(remote, addr: int, words: int = 16) -> list:
    try:
        blob = remote.memory(addr, words * 4)
        return [hex(int.from_bytes(blob[i * 4:i * 4 + 4], "little"))
                for i in range(words)]
    except Exception as exc:
        return [f"ERR {exc!r}"]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--max-events", type=int, default=40)
    args = ap.parse_args()

    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    checkpoint = int(manifest["checkpoint"], 16)

    addrs = {}
    for s in ("call_entry", "timer_handler_startup", "_tk_ret_int",
              "dispatch_entry", "ctxtsk", "schedtsk", "recon_checkpoint"):
        a = sym_addr(s)
        addrs[s] = a
        print(f"{s:24s} {hex(a) if a else 'NOT FOUND'}")
    if not addrs["call_entry"]:
        print("call_entry не найден в map — пересобрать", file=sys.stderr)
        return 2

    ce = addrs["call_entry"]
    bps = {
        "call_entry": ce,
        "l_retsvc": ce + 0xD4,
        "fault_zone": ce + 0xE0,
        "timer_handler_startup": addrs["timer_handler_startup"],
        "_tk_ret_int": addrs["_tk_ret_int"],
        "dispatch_entry": addrs["dispatch_entry"],
    }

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
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    log_path = OUT_DIR / "trace-boot.log"
    events = []
    env = dict(os.environ)
    env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
    env["Z50_MMIO_QUIET"] = "1"
    env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
    env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])

    proc = subprocess.Popen(command, stdin=subprocess.DEVNULL,
                            stdout=log_path.open("w", encoding="utf-8"),
                            stderr=subprocess.STDOUT, env=env,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    remote = None
    verdict = "INCOMPLETE"
    try:
        remote = Remote(port)
        remote.command("?")
        for name, addr in bps.items():
            if addr:
                assert remote.command(f"Z1,{addr:x},4") == "OK", name
        remote.send("c")
        remote.sock.settimeout(180)

        for ev_i in range(args.max_events):
            packet = remote.receive()
            if "thread:" not in packet:
                events.append(dict(event="no-thread-packet", packet=packet[:160]))
                break
            thread = packet.split("thread:")[1].split(";")[0]
            remote.command("Hg" + thread)
            remote.send("s")           # шаг поверх re-trap
            remote.receive()
            regs = remote.registers()
            pc = int(regs["r15"], 16)
            hit = None
            for name, addr in bps.items():
                if addr and (pc & ~1) == (addr & ~1):
                    hit = name
            if hit is None:
                # pc после шага — фиксируем как промежуточную точку
                hit = f"pc:{hex(pc)}"
            ev = dict(n=ev_i, hit=hit, pc=hex(pc), regs=fmt_regs(regs))
            # верх SVC-стека (контекст call_entry) и ctxtsk
            try:
                sp = int(regs["r13"], 16)
                if 0xc3000000 <= sp < 0xc8000000:
                    ev["stack@sp"] = dump_mem(remote, sp, 12)
                if addrs["ctxtsk"]:
                    ctxt = int.from_bytes(
                        remote.memory(addrs["ctxtsk"], 4), "little")
                    ev["ctxtsk"] = hex(ctxt)
                    if ctxt:
                        ev["tcb_svc_ssp"] = hex(int.from_bytes(
                            remote.memory(ctxt + 220, 4), "little"))
            except Exception as exc:
                ev["mem_err"] = repr(exc)
            events.append(ev)
            print(f"[{ev_i:02d}] {hit} pc={hex(pc)} sp={reg(regs,'r13')} "
                  f"r9={regs['r9']} r10={regs['r10']} fp={regs['r11']} "
                  f"lr={reg(regs,'r14')} cpsr={regs.get('cpsr')}")

            if pc == addrs["recon_checkpoint"]:
                verdict = "CHECKPOINT"
                break
            if int(regs.get("cpsr", "0"), 16) & 0x1f == 0x17:
                ev["note"] = "ABORT MODE"
            remote.send("c")

        if verdict == "INCOMPLETE":
            # дожимаем до checkpoint без трассировки
            remote.send("c")
            try:
                remote.sock.settimeout(60)
                remote.receive()
                regs = remote.registers()
                pc = int(regs["r15"], 16)
                verdict = "CHECKPOINT" if pc == addrs["recon_checkpoint"] \
                    else f"STOP:{hex(pc)}"
                events.append(dict(event="final", pc=hex(pc),
                                   regs=fmt_regs(regs)))
            except Exception as exc:
                verdict = f"TIMEOUT/{exc!r}"
    except Exception as exc:
        events.append(dict(event="error", error=repr(exc)))
        verdict = f"ERROR {exc!r}"
    finally:
        if remote:
            remote.sock.close()
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()

    (OUT_DIR / "trace.json").write_text(
        json.dumps(dict(verdict=verdict, bps={k: hex(v) if v else None
                                              for k, v in bps.items()},
                        events=events), indent=2, ensure_ascii=False),
        encoding="utf-8")
    print("verdict:", verdict)
    return 0 if verdict in ("CHECKPOINT",) else 1


if __name__ == "__main__":
    sys.exit(main())
