#!/usr/bin/env python3
"""qemu_svc_journal_v2.py — svc#6-журнал нашего v2-образа (стретч плана Я2).

Наши обёртки tk_wrappers.S имеют расклад:
    +0x00 push {r4, lr}
    +0x04 add  r4, sp, #8
    +0x08 ldr  ip, =code
    +0x0c svc  #6
    +0x10 pop  {r4, pc}
Брейкпоинт на +0x0c (svc) даёт ip = код услуги (0x80NNAA00) и r0–r3.
Журнал сравнивается с картой tksvctbl.h: какие сервисы реально зовёт
наша задача при selftest+K1–K8. Расхождение = дыра карты.

Запуск: python tools/qemu_svc_journal_v2.py
Выход : build/svc-journal-v2.json
"""
import json
import os
import re
import socket
import struct
import subprocess
import sys
import time
from collections import Counter, defaultdict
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
WRAPPERS_S = ROOT / "firmware" / "image" / "tk_wrappers.S"
MAP = ROOT / "build" / "EG-RECON-V2.map"
OUT = ROOT / "build" / "svc-journal-v2.json"
BASE = 0x10020000

SVC_PATTERN = bytes.fromhex("04c09fe5") + bytes.fromhex("060000ef")  # ldr ip,[pc,#4] + svc 6


def parse_wrapper_sites():
    """(name -> (fncd, site_addr)) из tk_wrappers.S + map"""
    src = WRAPPERS_S.read_text(encoding="utf-8")
    fncd = {}
    for m in re.finditer(r"TKWRAP\s+(\w+),\s*(0x[0-9a-fA-F]+)", src):
        fncd[m.group(1)] = int(m.group(2), 16)
    mw = re.search(r"Csym\(tk_wai_flg\):.*?ldr\s+ip,\s*=(0x[0-9a-fA-F]+)",
                   src, re.S)
    if mw:
        fncd["tk_wai_flg"] = int(mw.group(1), 16)
    mp = MAP.read_text(encoding="utf-8", errors="replace")
    sites = {}
    for name, code in fncd.items():
        m = re.search(rf"^\s+0x([0-9a-f]+)\s+{re.escape(name)}\b", mp, re.M)
        if not m:
            continue
        wrapper = int(m.group(1), 16)
        off = wrapper - BASE
        img = IMAGE.read_bytes()
        if img[off + 0x08: off + 0x10] == SVC_PATTERN:
            sites[wrapper + 0x0C] = (name, code)   # bp на svc (+0x0c)
    return sites


def main() -> int:
    sites = parse_wrapper_sites()
    print(f"обёрток распознано (имя/код/site): {len(sites)}")
    for site, (name, code) in sorted(sites.items()):
        print(f"  {name:12s} {code:#010x} site={site:#x}")
    if not sites:
        return 2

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
    out_dir = ROOT / "build"
    log_path = out_dir / "qemu-evidence" / "svc-journal-v2.log"
    log_path.parent.mkdir(exist_ok=True)
    env = dict(os.environ)
    env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
    env["Z50_MMIO_QUIET"] = "1"
    env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
    env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])

    hits, stats, seq = [], Counter(), []
    start = time.monotonic()
    with log_path.open("w", encoding="utf-8") as log:
        proc = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=log,
                                stderr=log, env=env,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        remote = None
        try:
            remote = Remote(port)
            remote.command("?")
            n_ok = 0
            for site in sites:
                if remote.command(f"Z1,{site:x},4") == "OK":
                    n_ok += 1
            print(f"брейков установлено: {n_ok}/{len(sites)}")
            remote.send("c")
            remote.sock.settimeout(60)
            while True:
                try:
                    packet = remote.receive()
                except (socket.timeout, TimeoutError):
                    break
                if not packet.startswith("T"):
                    break
                m = re.search(r"thread:([0-9a-f]+)", packet)
                if m:
                    remote.command("Hg" + m.group(1))
                regs = remote.registers()
                pc = int(regs["r15"], 16)
                info = sites.get(pc)
                if info:
                    name, code = info
                    ip = int(regs["r12"], 16)
                    a = [int(regs[f"r{i}"], 16) for i in range(4)]
                    hits.append(dict(pc=hex(pc), name=name, ip=hex(ip),
                                     args=[hex(x) for x in a]))
                    stats[name] += 1
                    seq.append(name)
                # gdbstub re-trap на том же bp после 'c' — шагаем поверх
                remote.send("s")
                remote.receive()
                remote.send("c")
                if len(hits) > 5000:
                    break
        except Exception as exc:
            print("останов:", repr(exc))
        finally:
            if remote:
                remote.sock.close()
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

    report = dict(
        generated=time.strftime("%Y-%m-%d %H:%M:%S"),
        wall_seconds=round(time.monotonic() - start, 1),
        wrappers=len(sites), hit_count=len(hits), by_name=dict(stats),
        sequence=seq[:200],
    )
    OUT.write_text(json.dumps(report, indent=2, ensure_ascii=False),
                   encoding="utf-8")
    print(f"\nИТОГ: {len(hits)} вызовов -> {OUT}")
    for name, n in stats.most_common():
        print(f"  {name:12s} {n}")
    print("последовательность:", " ".join(seq[:40]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
