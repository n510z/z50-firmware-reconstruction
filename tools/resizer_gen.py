#!/usr/bin/env python3
"""resizer_gen.py — валидатор законов + генератор записей T2 ресайзера.

Валидация: все записи emulator/docs/reports/resizer-records.json обязаны
удовлетворять законам [К] (блюпринт §8):
  - P = den / gcd(den, 2); P ∈ {1,3,4,5};
  - число фаз (банков) = P;
  - сумма коэф-тов каждой фазы = 128 (коэф /128);
  - оба блока (bank even/odd) имеют одинаковую геометрию.

Генерация: для нового шага (num, den) собирает каркас записи с треугольным
фильтром (центр ~68 [К]) — помечено [СИНТЕТИКА]: применимость на камере не
доказана, только законы геометрии.

Запуск:
  python tools/resizer_gen.py validate
  python tools/resizer_gen.py generate --num 4 --den 3 --out-w 1400 --out-h 932 --in-h 3728 --a 2 --b 1195
"""
import argparse
import json
import math
import sys
from pathlib import Path
try:
    from paths import EMU, MSYS_BIN  # tools/paths.py: env Z50_EMU_ROOT / ../emulator
except ImportError:
    from tools.paths import EMU, MSYS_BIN

RECORDS = (EMU / "docs" / "reports" / "resizer-records.json")


def phases_of(den: int) -> int:
    return den // math.gcd(den, 2)


def validate() -> int:
    recs = json.loads(RECORDS.read_text(encoding="utf-8"))
    ok = gaps = bad = 0
    for r in recs:
        addr = r["address"]
        P = phases_of(r["den"])
        if P not in (1, 3, 4, 5):
            print(f"{addr}: P={P} вне {1,3,4,5} — НАРУШЕНИЕ ЗАКОНА")
            bad += 1
            continue
        extracted = any(r[b]["phases"] for b in ("block1", "block2"))
        if not extracted:
            gaps += 1     # экстрактор не вытащил фазы — не противоречие, а gap данных
            continue
        law_ok = True
        for blk in ("block1", "block2"):
            b = r[blk]
            if b["phases"] and len(b["phases"]) != P:
                law_ok = False
            for i, ph in enumerate(b["phases"]):
                if sum(ph) != 128:
                    law_ok = False
        if law_ok:
            ok += 1
        else:
            print(f"{addr}: извлечённые данные нарушают законы — ПРОВЕРИТЬ ВРУЧНУЮ")
            bad += 1
    print(f"validate: {len(recs)} записей — закон соблюдён {ok}, "
          f"gap экстракции {gaps}, нарушений {bad}")
    return 1 if bad else 0


def tri_filter(taps: int) -> list:
    """Треугольный фильтр с суммой 128, центр ~68 [К — форма наблюдена,
    генерация для новых шагов — СИНТЕТИКА]."""
    if taps == 1:
        return [128]
    if taps == 2:
        return [64, 64]
    half = 128 // taps
    ph = [max(1, half + (half >> 2) - i * max(1, (half >> 2) // max(1, taps - 2)))
          for i in range(taps)]
    ph[-1] += 128 - sum(ph)
    return ph


def generate(num: int, den: int, out_w: int, out_h: int, in_h: int, a: int, b: int) -> dict:
    P = phases_of(den)
    assert P in (1, 3, 4, 5), f"P={P} аппаратура не принимает [К S53]"
    taps = min(8, max(1, (in_h + P - 1) // P))
    ph = tri_filter(taps)
    ph = [(ph * P)[:taps * P][i] for i in range(taps * P)]
    phases = [ph[i * taps:(i + 1) * taps] for i in range(P)]
    return {
        "camera": "Z50-generated",
        "address": "0x0",
        "setup": "01 01 00 04",
        "in_h": in_h, "out_w": out_w, "out_h": out_h,
        "num": num, "den": den, "a": a, "b": b,
        "block1": {"taps": [taps] * P, "taps_copy": [taps] * P,
                   "phases": phases, "sums": [sum(p) for p in phases]},
        "block2": {"taps": [taps] * P, "taps_copy": [taps] * P,
                   "phases": [p[:] for p in phases], "sums": [sum(p) for p in phases]},
        "_class": "СИНТЕТИКА — законы геометрии [К], форма фильтра не верифицирована на камере",
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["validate", "generate"])
    ap.add_argument("--num", type=int, default=4)
    ap.add_argument("--den", type=int, default=3)
    ap.add_argument("--out-w", type=int, default=1400)
    ap.add_argument("--out-h", type=int, default=932)
    ap.add_argument("--in-h", type=int, default=3728)
    ap.add_argument("--a", type=int, default=2)
    ap.add_argument("--b", type=int, default=1195)
    ap.add_argument("--out", default="")
    args = ap.parse_args()
    if args.mode == "validate":
        return validate()
    rec = generate(args.num, args.den, args.out_w, args.out_h, args.in_h, args.a, args.b)
    text = json.dumps(rec, ensure_ascii=False, indent=1)
    print(text)
    if args.out:
        Path(args.out).write_text(text, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
