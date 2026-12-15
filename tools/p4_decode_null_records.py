#!/usr/bin/env python3
"""p4_decode_null_records.py — декод null-записей (0x0E900000) в таблицах
ресайзера T1/T2 и шаблонах 0x11dc* стока Nikon Z50 (П4).

Таблицы [S]: T1 = 0x1136e4dc (stride 0x178, hw0 = input H),
            T2 = 0x1136e564 (stride 0x94, hw11 = resizer input H,
                             hw13 = out W, hw54 = out H),
            П1-шаблоны 0x11dc* (stride 0x40, u16-поля).
0x0E900000 = (3728<<16)|0 — null-прямоугольник «высота полного сенсора,
ширина 0» (та же семантика, что записи 22/23 сенсорного блоба).

Запуск: python tools/p4_decode_null_records.py
"""
import struct
import sys
from pathlib import Path
try:
    from paths import EMU, MSYS_BIN  # tools/paths.py: env Z50_EMU_ROOT / ../emulator
except ImportError:
    from tools.paths import EMU, MSYS_BIN

ROOT = Path(__file__).resolve().parent.parent
STOCK = (EMU / "firmware" / "extracted" / "z50-eg-stock.bin")
BASE = 0x10020000

T1_BASE, T1_STRIDE = 0x1136e4dc, 0x178
T2_BASE, T2_STRIDE = 0x1136e564, 0x94
P1_RECS = {  # [S: WRITERS-MAP П1]
    0x11dc1c3e: "full open-gate dstW=3984",
    0x11dc1c7e: "small preview dstW=1024",
    0x11dc8416: "variant +0x0c=0/+0x10=290",
    0x11dc8d06: "1080p preview dstW=1920",
    0x11dc9f2e: "full dstW=3984",
    0x11dc9f6e: "small dstW=1024",
}

NULL_SITES = [0x11369B1A, 0x1136B29E, 0x1136B316, 0x1136C412, 0x1136D8A2,
              0x1136DBA8, 0x1136DC3C, 0x1136E3C0, 0x11DCE2A2]


def u32_at(img, va):
    return struct.unpack_from("<I", img, va - BASE)[0]


def u16_at(img, va):
    return struct.unpack_from("<H", img, va - BASE)[0]


def rel_table(va, base, stride, name):
    """индекс записи, содержащей va, и смещение внутри записи"""
    off = va - base
    idx = off // stride
    rem = off % stride
    if 0 <= off < 200 * stride:
        return f"{name}[{idx}]+{rem:#x}"
    if -3 * stride <= off < 0:
        return f"{name}[{idx}]+{rem:#x} (ДО базы)"
    return None


def main() -> int:
    img = STOCK.read_bytes()
    print(f"образ: {STOCK.name} ({len(img)} B) base {BASE:#x}")
    print("=" * 78)

    for site in NULL_SITES:
        val = u32_at(img, site)
        tag = []
        for name, base, stride in (("T1", T1_BASE, T1_STRIDE),
                                   ("T2", T2_BASE, T2_STRIDE)):
            r = rel_table(site, base, stride, name)
            if r:
                tag.append(r)
        # П1: внутри 0x11dc-области
        if 0x11dc0000 <= site < 0x11e00000:
            tag.append("0x11dc-область")
        print(f"0x{site:08X}: {val:#010x}  ({', '.join(tag) or 'вне таблиц'})")

        # контекст: 8 слов до/после
        lo, hi = site - 16, site + 20
        row = []
        for a in range(lo, hi, 4):
            v = u32_at(img, a)
            mark = "*" if a == site else " "
            row.append(f"{mark}{a:08X}:{v:08X}")
        print("   " + " ".join(row))

        # декод как (высота<<16)|ширина
        h, w = val >> 16, val & 0xFFFF
        print(f"   декод: h={h} w={w}"
              + ("  <- NULL-прямоугольник" if w == 0 and h else ""))

    print("=" * 78)
    # П1-шаблоны: полный дамп записей (stride 0x40) вокруг 0x11DCE2A2
    recs = sorted(P1_RECS)
    print("П1-шаблоны (stride 0x40, u16):")
    for rec in P1_RECS:
        words = [u16_at(img, rec + i) for i in range(0, 0x40, 2)]
        print(f"  {rec:08X} [{P1_RECS[rec]}]:")
        for j in range(0, 32, 8):
            print("    " + " ".join(f"+{j*2+i*2:#05x}:{words[j+i]:5d}"
                                    for i in range(8) if j + i < 32))
    return 0


if __name__ == "__main__":
    sys.exit(main())
