#!/usr/bin/env python3
"""qemu_recon_evidence.py — загрузка EG-RECON.BIN (собран из исходников) в
нативный QEMU проекта и чтение результатов самотеста через GDB-RSP.

Команда QEMU повторяет boot_z50.py проекта-эмулятора дословно
(машина nikon-z50-display, 2 CPU, loader на 0x10020000, icount shift=6).
Через Remote (upstream/z30-qemu/tools/rsp.py) ставится брейкпоинт на
recon_checkpoint, CPU запускается, затем из памяти читается recon_results.

Запуск: python tools/qemu_recon_evidence.py
"""
import json
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
try:
    from paths import EMU, MSYS_BIN  # единая точка (env Z50_EMU_ROOT / Z50_MSYS_BIN)
except ImportError:
    import sys, pathlib
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
    from paths import EMU, MSYS_BIN

sys.path.insert(0, str(EMU / "upstream/z30-qemu/tools"))
from rsp import Remote  # noqa: E402

QEMU = EMU / "emulator" / ".build" / "build" / "qemu-system-arm.exe"
IMAGE = ROOT / "build" / "EG-RECON.BIN"
MANIFEST = ROOT / "build" / "EG-RECON-manifest.json"


def main() -> int:
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    checkpoint = int(manifest["checkpoint"], 16)
    results_addr = int(manifest["symbols"]["recon_results"], 16)

    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]

    command = [
        str(QEMU), "-M", "nikon-z50-display", "-smp", "2",
        "-accel", "tcg,thread=single", "-display", "none", "-serial", "none",
        "-monitor", "none", "-chardev", "stdio,id=z50uart",
        "-bios", str(IMAGE),
        "-device", f"loader,addr=0x10020000,cpu-num=0",
        "-device", f"loader,addr=0x10020000,cpu-num=1",
        "-gdb", f"tcp:127.0.0.1:{port}", "-S",
        "-icount", "shift=6,align=off,sleep=off", "-d", "guest_errors",
    ]
    out_dir = ROOT / "build" / "qemu-evidence"
    out_dir.mkdir(parents=True, exist_ok=True)
    log_path = out_dir / "devices.log"

    report = dict(command=command[1:], firmware=manifest, checkpoint=hex(checkpoint))
    start = time.monotonic()
    with log_path.open("w", encoding="utf-8") as log:
        import os
        env = dict(os.environ)
        # PATH тулчейна эмулятора — как в boot_z50.py (ROOT/.toolchain/msys64/...)
        env["PATH"] = str(MSYS_BIN) + os.pathsep + env.get("PATH", "")
        env["Z50_MMIO_QUIET"] = "1"
        env["Z50_FRAME_DIR"] = str(out_dir / "graphics")
        # Идентичность образа — как boot_z50.research_env(): модель сверяет
        # -bios файл с этими переменными (контракт prepare_z50.py).
        env["Z50_RESEARCH_SHA256"] = manifest["sha256"]
        env["Z50_RESEARCH_LENGTH"] = str(manifest["size"])
        (out_dir / "graphics").mkdir(exist_ok=True)
        proc = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=log, stderr=log,
                                env=env, creationflags=subprocess.CREATE_NO_WINDOW)
        remote = None
        try:
            remote = Remote(port)
            report["initial_stop"] = remote.command("?")
            assert remote.command(f"Z1,{checkpoint:x},2") == "OK"
            remote.send("c")
            remote.sock.settimeout(60)
            packet = remote.receive()
            report["stop_packet"] = packet
            if "thread:" in packet:
                thread = packet.split("thread:")[1].split(";")[0]
                assert remote.command("Hg" + thread) == "OK"
            registers = remote.registers()
            pc = int(registers["r15"], 16)
            report["pc"] = hex(pc)
            report["checkpoint_reached"] = pc == checkpoint
            if report["checkpoint_reached"]:
                blob = remote.memory(results_addr, 16 + 24 * 16)
                import struct
                magic, count, passed, failed = struct.unpack_from("<4I", blob, 0)
                items = []
                for i in range(min(count, 24)):
                    tid, ok, expect, got = struct.unpack_from("<4I", blob, 16 + i * 16)
                    items.append(dict(id=tid, ok=ok, expect=expect, got=got))
                report["results"] = dict(magic=hex(magic), count=count,
                                         passed=passed, failed=failed, items=items)
                report["verdict"] = ("PASS" if magic == 0x5245434F and failed == 0
                                     and passed == count and count > 0 else "FAIL")
            else:
                report["verdict"] = "FAIL"
        except Exception as exc:
            report["error"] = repr(exc)
            report["verdict"] = "FAIL"
        finally:
            if remote:
                remote.sock.close()
            report["host_terminated_after_probe"] = proc.poll() is None
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
            report["elapsed_seconds"] = round(time.monotonic() - start, 3)
    (out_dir / "qemu-recon.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "command"}, indent=2))
    return 0 if report.get("verdict") == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
