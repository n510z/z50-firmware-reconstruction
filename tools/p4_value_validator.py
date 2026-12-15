#!/usr/bin/env python3
"""p4_value_validator.py — value-level валидатор П4 (без камеры).

Моделирует семантику стока в Python ([S] resizer_stage.c):
  select(area,mode) → запись из {base,count}-таблицы;
  gate = T1[+8]==T2[+0x6e] && !=0;
  dims = stage_dims (dim>>3, min 0x100, cap);
  прямоугольник записи: (h<<16)|w — w==0 ⇒ «мёртвая» конфигурация.

Проверяет: (1) известные живые записи дают ненулевой rect/гейт;
(2) null-записи — мёртвые (воспроизводит П4);
(3) кандидат A (патч 1920x1080) оживляет выбранную запись.

Запуск: python tools/p4_value_validator.py [area mode]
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
T1_AREAS, T2_AREAS = 0x1136E4DC, 0x1136E564
NULL_RECT = 0x0E900000


def u16(b, va):
    return struct.unpack_from("<H", b, va - BASE)[0]


def u32(b, va):
    return struct.unpack_from("<I", b, va - BASE)[0]


def select(b, areas, area, mode, stride):
    base, count = struct.unpack_from("<II", b, areas - BASE + area * 8)
    if base == 0 or mode >= count:
        return None
    return base + mode * stride


def record_state(b, area, mode):
    t1 = select(b, T1_AREAS, area, mode, 0x178)
    t2 = select(b, T2_AREAS, area, mode, 0x94)
    if t1 is None or t2 is None:
        return dict(live=False, why="select→0 (гейт закрыт, регистры не пишутся)")
    a8, t2_6e = u16(b, t1 + 8), u16(b, t2 + 0x6E)
    gate = (a8 == t2_6e and a8 != 0)
    # выходной прямоугольник: первое u32-слово (h<<16)|w в T1-записи
    out = u32(b, t1)
    h, w = out >> 16, out & 0xFFFF
    null_words = sum(1 for o in range(0, 0x178, 4) if u32(b, t1 + o) == NULL_RECT)
    return dict(live=gate and w != 0, gate=gate, gate_byte=a8,
                rect=(h, w), null_words=null_words,
                why=None if (gate and w) else
                    ("null-rect (плеер оставляет заглушку)" if w == 0
                     else "гейт закрыт"))


def patched_state(area, mode):
    """кандидат A: null-слова → (1080<<16)|1920"""
    b = bytearray(STOCK.read_bytes())
    t1 = select(b, T1_AREAS, area, mode, 0x178)
    if t1 is None:
        return dict(live=False, why="записи нет — A неприменим")
    for o in range(0, 0x178, 4):
        if u32(b, t1 + o) == NULL_RECT:
            struct.pack_into("<I", b, t1 + o - BASE, (1080 << 16) | 1920)
    st = record_state(b, area, mode)
    st["patched"] = True
    return st


def main() -> int:
    img = STOCK.read_bytes()
    print("=== живость записей T1 (rect=(h,w), gate=T1[+8]==T2[+0x6e]) ===")
    total, live, dead = 0, 0, 0
    for area in range(14):
        for mode in range(3):
            st = record_state(img, area, mode)
            if st.get("gate_byte") is None and not st["live"] and \
                    st["why"].startswith("select"):
                continue
            total += 1
            tag = "ЖИВАЯ" if st["live"] else "МЁРТВАЯ"
            if st["live"]:
                live += 1
            else:
                dead += 1
            print(f"  T1[{area}][{mode}]: {tag} gate={st['gate']} "
                  f"rect={st['rect']} null_words={st['null_words']}"
                  + (f" — {st['why']}" if st.get('why') else ""))
    print(f"итого: {total} записей, живых {live}, мёртвых {dead}")

    if len(sys.argv) == 3:
        area, mode = int(sys.argv[1]), int(sys.argv[2])
        st0 = record_state(img, area, mode)
        st1 = patched_state(area, mode)
        print(f"\nкандидат A на T1[{area}][{mode}]:")
        print(f"  до:    live={st0['live']} rect={st0['rect']} "
              f"null_words={st0['null_words']}")
        print(f"  после: live={st1['live']} rect={st1['rect']} "
              f"null_words={st1['null_words']}")
        verdict = st1["live"] and not st0["live"]
        print("  ВЕРДИКТ:", "A оживляет запись ✓" if verdict else
              ("уже живая — A не нужен" if st0["live"] else
               "A не оживил (гейт/структура иная) — нужен кандидат B"))
        return 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
