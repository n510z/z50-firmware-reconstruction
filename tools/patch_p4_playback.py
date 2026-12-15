#!/usr/bin/env python3
"""patch_p4_playback.py — ПАТЧ-КАРКАС П4 (playback-preview) для стоковой EG.

Механика П4 [К+С, docs/P4-TABLE-MAP-RU.md]: при playback-wide плеер заливает
блок конфигурации ресайзера заглушкой 0x0E900000, а валидная конфигурация не
применяется (выбор записи mode>=count → t1/t2_select→0 → гейт закрыт).

ДВА кандидата правки (выбор по runtime-трассе msg->pad0[0]/[1] с камеры):

  A) ПРАВКА ЗАПИСИ: если playback выбирает фиксированную запись (area, mode),
     заменить null-поля выбранной записи геометрией 1920 (шаблон П1
     0x11dc8d06). В скрипте правка задаётся через --record AREA MODE.
  B) ПРАВКА СЕЛЕКТОРА: t1/t2_select (0x10100efa/0x10100f24) при «не нашли»
     возвращают дефолт-запись вместо 0 — кодовая правка (Thumb), размораживает
     превью для всех режимов; рисково, готовится отдельно.

Движок — официальный (upstream/wonder-lantern-z30 patch.py): равные длины,
expected-байты, SHA-256-гейт, CRC16 (big-endian) на выходе.

Запуск (после камерной трассы):
  python tools/patch_p4_playback.py --record AREA MODE [--out build/EG-P4.BIN]
Dry-режим (просто показать кандидатов):
  python tools/patch_p4_playback.py --dry
"""
import argparse
import struct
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

sys.path.insert(0, str(EMU / "upstream/wonder-lantern-z30/src"))
from z30_extensions.patch import Edit, apply_patch  # noqa: E402

STOCK = EMU / "firmware" / "extracted" / "z50-eg-stock.bin"
OUT_DEFAULT = ROOT / "build" / "EG-P4.BIN"
BASE = 0x10020000
CAPACITY = 31_404_092  # размер декодированного EG-модуля (+CRC)

# [S] таблицы выбора (дескрипторы площадей {base, count})
T1_AREAS = 0x1136E4DC
T2_AREAS = 0x1136E564
# [S] П1-шаблон 1080p-превью (dstW=1920) — источник геометрии для (A)
P1_1920 = 0x11DC8D06

NULL_RECT = 0x0E900000  # (3728<<16)|0


def u16(b, va):
    return struct.unpack_from("<H", b, va - BASE)[0]


def u32(b, va):
    return struct.unpack_from("<I", b, va - BASE)[0]


def record_addr(area: int, mode: int, t2: bool) -> int:
    areas = T2_AREAS if t2 else T1_AREAS
    stride = 0x94 if t2 else 0x178
    img = STOCK.read_bytes()
    base, count = struct.unpack_from("<II", img, areas - BASE + area * 8)
    if base == 0 or mode >= count:
        raise SystemExit(f"area {area}: base={base:#x} count={count} — "
                         f"mode {mode} вне диапазона")
    return base + mode * stride


def edit_a(rec_addr: int, t2: bool) -> list[Edit]:
    """(A): null-поля записи → геометрия 1920x1080 из П1-шаблона."""
    img = STOCK.read_bytes()
    stride = 0x94 if t2 else 0x178
    edits = []
    # В T1: выходной прямоугольник — u32-слова вида (h<<16)|w; меняем каждое
    # null-слово записи на (1080<<16)|1920. В T2 трогаем только hw11/hw13/hw54
    # зону (+0x16..). Подход保守ный: заменяем РОВНО null-слова.
    repl = struct.pack("<I", (1080 << 16) | 1920)
    for off in range(0, stride, 4):
        va = rec_addr + off
        if u32(img, va) == NULL_RECT:
            edits.append(Edit(off=va - BASE, expected=struct.pack("<I", NULL_RECT),
                              replacement=repl,
                              name=f"null_rect@{va:08X}->{t2 and 'T2' or 'T1'}"))
    if not edits:
        raise SystemExit(f"в записи {rec_addr:#x} null-слов нет")
    return edits


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--record", nargs=2, metavar=("AREA", "MODE"), type=int)
    ap.add_argument("--t2", action="store_true",
                    help="править T2-запись (по умолчанию T1)")
    ap.add_argument("--out", type=Path, default=OUT_DEFAULT)
    ap.add_argument("--dry", action="store_true",
                    help="показать area-таблицы и выйти")
    args = ap.parse_args()

    img = STOCK.read_bytes()
    if args.dry or not args.record:
        print("area-таблицы стока:")
        for name, tab in (("T1", T1_AREAS), ("T2", T2_AREAS)):
            for i in range(14):
                base, count = struct.unpack_from("<II", img, tab - BASE + i * 8)
                if base:
                    hw0 = u16(img, base)
                    print(f"  {name}[{i:2d}] base={base:#010x} count={count} "
                          f"rec0.hw0={hw0}")
        print("\n(--record AREA MODE [--t2] применит кандидата A)")
        return 0

    area, mode = args.record
    rec = record_addr(area, mode, args.t2)
    edits = edit_a(rec, args.t2)
    print(f"кандидат A: {('T2' if args.t2 else 'T1')}[{area}][{mode}] "
          f"@ {rec:#x}: {len(edits)} null-слов → 1920x1080")
    for e in edits:
        print(f"  {e.name}: {e.offset:#x}")
    output, report = apply_patch(
        img, edits, b"",
        expected_sha256=__import__("hashlib").sha256(img).hexdigest(),
        base=BASE, capacity=CAPACITY)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(output)
    import json
    (args.out.with_suffix(".patch-report.json")).write_text(
        json.dumps(report, indent=2), encoding="utf-8")
    print(f"записано {args.out} ({len(output)} B), sha256={report['sha256']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
