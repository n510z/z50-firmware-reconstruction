#!/usr/bin/env python3
"""qemu_svc_journal.py — ЖУРНАЛ СИСКОЛЛОВ ядра со стокового EG в QEMU (Этап 5).

Идея: все 61 обёрток tk_* — ARM с ИДЕНТИЧНЫМ раскладом
    +0x00 push {r4}; +0x04 add r4,sp,#4; +0x08 push {r4}
    +0x0c ldr ip, [pc,#0xc]   <- код услуги (0x80NNAA00)
    +0x10 svc #6
Брейкпоинт на +0x10 (svc) даёт: ip = код услуги, r0..r3 = аргументы.
Через GDB-RSP ставим брейк на каждый svc-сайт, гоним бут, логируем попадания.

Это ПРЯМАЯ проверка понимания: реальная последовательность вызовов ядра
бутом сравнивается с нашей картой (tkfncd-имена, task/IRQ таблицы).
Расхождение = дыра понимания [метод «сверка с CALL-MAP»].

Запуск: python tools/qemu_svc_journal.py [--seconds 45]
Выход : build/svc-journal.json + сводка в stdout.
"""
import argparse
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
STOCK = EMU / "firmware" / "extracted" / "z50-eg-stock.bin"
WRAPPERS = EMU / "docs" / "reports" / "tkernel-svc-wrappers.json"
OUT = ROOT / "build" / "svc-journal.json"
BASE = 0x10020000

SVC_PATTERN = bytes.fromhex("0cc09fe5") + bytes.fromhex("060000ef")  # ldr ip + svc #6


def find_svc_sites() -> dict:
    """wrapper -> (svc_site, код услуги) только для обёрток с каноничным
    раскладом; код услуги сверяется с байтом в литеральном пуле."""
    data = STOCK.read_bytes()
    wrappers = json.loads(WRAPPERS.read_text(encoding="utf-8"))
    sites = {}
    for w in wrappers:
        addr = int(w["wrapper"], 16)
        off = addr - BASE
        if data[off + 0x0C: off + 0x14] != SVC_PATTERN:
            continue
        site = addr + 0x10
        # код услуги лежит в литеральном пуле функции; достаём из дампа:
        # ldr ip,[pc,#0xc] читает слово по (site+8)&~3 + 0xc — ищем 0x80xxxxxx
        # в +0x14..+0x30 области (по факту сразу после svc)
        code = None
        for d in range(0x14, 0x34, 4):
            v = struct.unpack_from("<I", data, off + d)[0]
            if (v >> 16) == 0x80:
                code = v
                break
        sites[site] = (addr, code, w.get("code", "?"))
    return sites


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seconds", type=float, default=45)
    args = ap.parse_args()

    sites = find_svc_sites()
    print(f"svc-сайтов с каноничным раскладом: {len(sites)}")
    if not sites:
        return 2

    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]

    command = [
        str(QEMU), "-M", "nikon-z50-display", "-smp", "2",
        "-accel", "tcg,thread=single", "-display", "none", "-serial", "none",
        "-monitor", "none", "-chardev", "stdio,id=z50uart",
        "-bios", str(STOCK),
        "-device", "loader,addr=0x10020000,cpu-num=0",
        "-device", "loader,addr=0x10020000,cpu-num=1",
        "-gdb", f"tcp:127.0.0.1:{port}", "-S",
        "-icount", "shift=6,align=off,sleep=off", "-d", "guest_errors",
    ]
    out_dir = ROOT / "build" / "qemu-evidence"
    out_dir.mkdir(exist_ok=True)
    log_path = out_dir / "svc-journal-qemu.log"

    import hashlib
    stock_data = STOCK.read_bytes()
    env = dict(os.environ)
    env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
    env["Z50_MMIO_QUIET"] = "1"
    env["Z50_RESEARCH_SHA256"] = hashlib.sha256(stock_data).hexdigest()
    env["Z50_RESEARCH_LENGTH"] = str(len(stock_data))

    hits = []
    stats = Counter()
    args_hist = defaultdict(Counter)
    start = time.monotonic()

    with log_path.open("w", encoding="utf-8") as log:
        proc = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=log,
                                stderr=log, env=env,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        remote = None
        try:
            remote = Remote(port)
            remote.command("?")
            # ставим брейки на все svc-сайты (software breakpoint, длина 2 = Thumb
            # стиль; QEMU arm gdbstub принимает длину 4 для ARM)
            n_ok = 0
            for site in sites:
                r = remote.command(f"Z1,{site:x},4")
                if r == "OK":
                    n_ok += 1
            print(f"брейков установлено: {n_ok}/{len(sites)}")

            remote.send("c")
            remote.sock.settimeout(max(5.0, args.seconds))
            while time.monotonic() - start < args.seconds:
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
                    wrapper, code, code_str = info
                    ip = int(regs["r12"], 16)
                    a = (int(regs["r0"], 16), int(regs["r1"], 16),
                         int(regs["r2"], 16), int(regs["r3"], 16))
                    hits.append(dict(pc=hex(pc), wrapper=hex(wrapper), ip=hex(ip),
                                     code=hex(ip), args=[hex(x) for x in a]))
                    stats[hex(ip)] += 1
                    args_hist[hex(ip)][hex(a[0])] += 1
                if len(hits) % 500 == 0 and hits:
                    print(f"  попаданий: {len(hits)} "
                          f"({time.monotonic()-start:.0f} c)", flush=True)
                remote.send("c")
        except Exception as exc:
            print("ошибка/останов:", repr(exc))
        finally:
            if remote:
                try:
                    remote.sock.close()
                except OSError:
                    pass
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

    # сводка
    summary = []
    for code_hex, n in stats.most_common():
        summary.append(dict(code=code_hex, hits=n,
                            first_args=args_hist[code_hex].most_common(3)))
    report = dict(
        generated=time.strftime("%Y-%m-%d %H:%M:%S"),
        wall_seconds=round(time.monotonic() - start, 1),
        svc_sites=len(sites), hit_count=len(hits), distinct_codes=len(stats),
        summary=summary, hits=hits[:2000],
    )
    OUT.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"\nИТОГ: {len(hits)} попаданий, {len(stats)} разных кодов "
          f"за {report['wall_seconds']} c -> {OUT}")
    for s in summary[:12]:
        print(f"  {s['code']}: {s['hits']} раз, r0: {s['first_args']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
