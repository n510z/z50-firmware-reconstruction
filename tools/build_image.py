#!/usr/bin/env python3
"""build_image.py — сборка EG-RECON.BIN ИЗ ИСХОДНИКОВ (не из стокового образа).

Вход : image/start.S + image/selftest.c + src/{drivers,lib}
Выход: build/EG-RECON.BIN (raw, грузится на 0x10020000) + build/EG-RECON.elf +
       build/EG-RECON-manifest.json (SHA-256, адреса символов: checkpoint/results).

Тулчейн: .toolchain/xpack-arm-none-eabi-gcc-*/bin
или arm-none-eabi-gcc в PATH.
"""
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IMG = ROOT / "image"
OUT = ROOT / "build"
TC_GLOB = ".toolchain/xpack-arm-none-eabi-gcc-*/bin"

ARM_FLAGS = ["-mcpu=cortex-a15", "-mfloat-abi=soft", "-O2",
             "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
             "-fomit-frame-pointer", "-Wall", "-Werror"]


def find_gcc() -> str:
    p = shutil.which("arm-none-eabi-gcc")
    if p:
        return p
    cands = sorted((ROOT / ".toolchain").glob("xpack*/bin/arm-none-eabi-gcc*.exe"),
                   key=lambda p: len(p.name))
    if cands:
        return str(cands[0])
    print("ERROR: arm-none-eabi-gcc не найден", file=sys.stderr)
    sys.exit(2)


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        print(r.stdout, file=sys.stderr)
        print(r.stderr, file=sys.stderr)
        sys.exit(1)
    return r


def main() -> int:
    gcc = find_gcc()
    def binutil(name):
        program = "arm-none-eabi-" + name
        found = shutil.which(program, path=str(Path(gcc).parent)) or shutil.which(program)
        if not found:
            raise SystemExit(f"Missing {program} in the Arm toolchain or PATH")
        return found

    OUT.mkdir(exist_ok=True)
    elf = OUT / "EG-RECON.elf"
    binf = OUT / "EG-RECON.BIN"

    sources = [IMG / "start.S", IMG / "selftest.c",
               ROOT / "src" / "drivers" / "imp_tiles.c",
               ROOT / "src" / "lib" / "stage_dims.c",
               ROOT / "src" / "drivers" / "sensor_request.c",
               ROOT / "src" / "lib" / "stage_select.c"]
    objs = []
    for src in sources:
        obj = OUT / (src.stem + ".o")
        run([gcc, *ARM_FLAGS, "-nostdlib", "-c", str(src), "-o", str(obj)])
        objs.append(obj)

    run([gcc, *ARM_FLAGS, "-nostdlib",
         "-Wl,-T," + str(IMG / "recon.ld"), "-Wl,--build-id=none",
         "-Wl,-Map," + str(OUT / "EG-RECON.map"),
         "-o", str(elf), *[str(o) for o in objs]])

    run([binutil("objcopy"), "-O", "binary", str(elf), str(binf)])

    # Символы верификации из ELF-карты
    syms = {}
    nm = run([binutil("nm"), str(elf)]).stdout
    for line in nm.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] in ("recon_checkpoint", "recon_results",
                                            "_vector_start", "memcpy", "memset",
                                            "imp_tiles_compute", "stage_dims_prepare",
                                            "sensor_request_type_build",
                                            "resizer_stage_t1_select",
                                            "resizer_stage_t2_select"):
            syms[parts[2]] = int(parts[0], 16)

    data = binf.read_bytes()
    code_size = len(data)
    # Контракт загрузчика модели [S, prepare_z50.py]: Z50_RESEARCH_LENGTH ∈
    # [31404090, 32MiB]. Паддинг 0xFF = стёртая flash (модель сама определяет
    # отсутствующую flash как erased_ff) — НИКАКИХ байтов стокового EG.
    EG_FLASH_SIZE = 31404090
    if len(data) < EG_FLASH_SIZE:
        data = data + b"\xFF" * (EG_FLASH_SIZE - len(data))
        binf.write_bytes(data)
    manifest = {
        "image": "EG-RECON.BIN",
        "built_from": " + ".join(p.relative_to(ROOT).as_posix() for p in sources),
        "origin": "source-only; stock EG bytes were NOT used",
        "code_size": code_size,
        "padding": "0xFF erased-flash fill to EG flash partition size (loader contract)",
        "entry": hex(syms.get("_vector_start", 0x10020000)),
        "load_address": "0x10020000",
        "size": len(data),
        "sha256": __import__("hashlib").sha256(data).hexdigest(),
        "symbols": {k: hex(v) for k, v in syms.items()},
        "checkpoint": hex(syms.get("recon_checkpoint", 0)),
        "results_symbol": "recon_results",
        "toolchain": run([gcc, "-dumpversion"]).stdout.strip(),
    }
    (OUT / "EG-RECON-manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(json.dumps(manifest, indent=2))

    # Сanity: первые байты — ARM-ветка (как в стоке 0xEA002F20)
    first = struct.unpack_from("<I", data, 0)[0]
    assert (first >> 24) == 0xEA, f"vector 0 is not an ARM branch: {first:#010x}"
    print("OK: EG-RECON.BIN built from source, vector0 =", hex(first))
    return 0


if __name__ == "__main__":
    sys.exit(main())
