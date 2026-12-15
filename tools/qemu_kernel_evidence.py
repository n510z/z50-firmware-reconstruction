#!/usr/bin/env python3
"""qemu_kernel_evidence.py — загрузка EG-RECON-V2.BIN (ядро T-Kernel 2.0 из
официальных исходников + наши функции) в нативный QEMU проекта и чтение:
  - recon_results @recon_results   (19 selftest-контрактов [К])
  - kernel_results @kernel_results (ОС-тесты: задачи/флаг/тик через tk_*)

Команда QEMU идентична boot_z50.py (nikon-z50-display, 2 CPU, icount shift=6).
Запуск: python tools/qemu_kernel_evidence.py
"""
import json
import os
import socket
import struct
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


def read_results(remote, addr, magic_expected, max_items=32):
    blob = remote.memory(addr, 8 + max_items * 16)
    magic, count, passed, failed = struct.unpack_from("<4I", blob, 0)
    items = []
    for i in range(min(count, max_items)):
        tid, ok, expect, got = struct.unpack_from("<4I", blob, 8 + i * 16)
        items.append(dict(id=tid, ok=bool(ok), expect=expect, got=got))
    return dict(magic=hex(magic), count=count, passed=passed, failed=failed,
                items=items,
                verdict="PASS" if (magic == magic_expected and failed == 0
                                   and passed == count and count > 0) else "FAIL")


def main() -> int:
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    checkpoint = int(manifest["checkpoint"], 16)
    results_addr = int(manifest["symbols"]["recon_results"], 16)
    kr_addr = int(manifest["symbols"].get("kernel_results", "0xc1801000"), 16)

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
    log_path = out_dir / "kernel-boot.log"

    report = dict(image=manifest["image"], checkpoint=hex(checkpoint))
    start = time.monotonic()
    with log_path.open("w", encoding="utf-8") as log:
        env = dict(os.environ)
        env["PATH"] = str(EMU / ".toolchain/msys64/mingw64/bin") + os.pathsep + env.get("PATH", "")
        env["Z50_MMIO_QUIET"] = "1"
        env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
        env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])
        proc = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=log,
                                stderr=log, env=env,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        remote = None
        try:
            remote = Remote(port)
            remote.command("?")
            assert remote.command(f"Z1,{checkpoint:x},4") == "OK"
            remote.send("c")
            remote.sock.settimeout(120)
            packet = remote.receive()
            report["stop_packet"] = packet[:120]
            if "thread:" in packet:
                thread = packet.split("thread:")[1].split(";")[0]
                remote.command("Hg" + thread)
            # QEMU gdbstub re-traps на том же bp после 'c' — шагаем поверх
            remote.send("s")
            remote.receive()
            regs = remote.registers()
            pc = int(regs["r15"], 16)
            report["pc"] = hex(pc)
            report["checkpoint_reached"] = (pc == checkpoint or
                                            (pc & ~1) == checkpoint)
            if report["checkpoint_reached"]:
                report["selftest"] = read_results(remote, results_addr, 0x5245434F)
                report["kernel"] = read_results(remote, kr_addr, 0x4B524E31)
                v1 = report["selftest"]["verdict"]
                v2 = report["kernel"]["verdict"]
                report["verdict"] = "PASS" if (v1 == "PASS" and v2 == "PASS") else "FAIL"
            else:
                report["verdict"] = "FAIL"
        except Exception as exc:
            report["error"] = repr(exc)
            report["verdict"] = "FAIL"
        finally:
            if remote:
                remote.sock.close()
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
            report["elapsed_seconds"] = round(time.monotonic() - start, 3)
    (out_dir / "qemu-kernel.json").write_text(json.dumps(report, indent=2),
                                              encoding="utf-8")
    slim = {k: v for k, v in report.items() if k not in ("stop_packet",)}
    print(json.dumps(slim, indent=2, ensure_ascii=False))
    return 0 if report.get("verdict") == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
