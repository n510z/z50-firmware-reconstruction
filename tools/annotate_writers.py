#!/usr/bin/env python3
"""annotate_writers.py — «регистр = значение ← кто пишет»: привязка живых
значений из камерных дампов к функциям EG и цепочкам вызова.

Вход:
  - значения из hardware-evidence/camera/s112-imp-deep-diff.json (+статические
    известные константы ниже) — то, что реально виделось на камере [К];
  - атлас (imm movw / literals) — где в коде эти значения встречаются;
  - build/callgraph.json — контекст владельцев (кто зовёт/зовёт).

Выход: docs/WRITERS-MAP.md — таблицы «значение → сайты → функции → роль».

Отдельный блок П1: кандидаты 0x11dc* — кто ссылается на константы
2236/2160/3446/4000 (поиск финального масштабатора превью).

Запуск: python tools/annotate_writers.py
"""
import json
import sqlite3
import sys
from collections import defaultdict
from pathlib import Path
try:
    from paths import EMU, MSYS_BIN  # tools/paths.py: env Z50_EMU_ROOT / ../emulator
except ImportError:
    from tools.paths import EMU, MSYS_BIN

ROOT = Path(__file__).resolve().parent.parent
ATLAS = (EMU / "reports" / "eg-atlas" / "57e834fac8f9.sqlite")
CG = ROOT / "build" / "callgraph.json"
OUT = ROOT / "docs" / "WRITERS-MAP.md"

# Известные значения из камерных сессий [К] + статических законов.
# Формат: (подпись, значение, комментарий)
TARGETS = [
    ("stride 4K (6000)", 0x1770, "imp-deep запись 4K→3280 [К]"),
    ("rows 2268", 0x8dc, "imp-deep / дескриптор 4K [К]"),
    ("out_w 3446", 0xd76, "imp-deep out [К]"),
    ("in_w 5600", 0x15e0, "imp-deep in [К]"),
    ("tile 736", 0x2e0, "тайлы 736/736/720 [К S88]"),
    ("tile 720", 0x2d0, "тайлы 736/736/720 [К S88]"),
    ("slot 0x82800000", 0x82800000, "live-слоты out-channel [К]"),
    ("frame_size 0xcfa440", 0xcfa440, "4000×2268×1.5 [К]"),
    ("bitrate 160", 160, "лимит битрейта [К]"),
    ("width 4000", 0xfa0, "4K-ширина / П1-константа"),
    ("width 3280", 0xcd0, "open-gate ширина"),
    ("width 2160", 0x870, "П1-константа (превью)"),
    ("width 2236", 0x8bc, "П1-константа (превью)"),
    ("width 1866", 0x74a, "тайлы 1866→2 [К S88]"),
]

# П1-кандидаты: функции, у которых проверить связь с превью-масштабированием
P1_CANDIDATES = [0x11dc1c3e, 0x11dc8416, 0x11dc8d06, 0x11dc9f2e]


def main() -> int:
    con = sqlite3.connect(ATLAS)
    cg = json.loads(CG.read_text(encoding="utf-8"))
    nodes = cg["nodes"]
    names = {}
    syms = json.loads((ROOT / "symbols" / "symbols.json").read_text(encoding="utf-8"))["symbols"]
    for a, x in syms.items():
        names[int(a, 16)] = x["name"]

    def nm(a):
        if a in names:
            return names[a]
        n = nodes.get(hex(a))
        return n["name"] if n else f"FUN_{a:08x}"

    lines = ["# WRITERS-MAP — кто пишет живые значения (привязка камеры → код)",
             "",
             "Значения из камерных сессий [К] и статических законов найдены в коде",
             "через атлас (movw-иммедиаты + литеральные пулы). «Владелец» — функция,",
             "содержащая сайт; контекст — из build/callgraph.json. Это прямой ответ",
             "на «что как менять»: менять значение — менять его источник (writer).",
             ""]

    # imm-значения (movw) и literal-значения
    hits = defaultdict(lambda: defaultdict(list))  # value -> func -> [sites]
    for site, _k, value, func in con.execute(
            "select site,kind,value,func from imm where kind='movw'"):
        hits[value][func].append(site)
    for site, _la, value, func in con.execute(
            "select site,lit_addr,value,func from literals"):
        hits[value][func].append(site)

    for label, value, note in TARGETS:
        funcs = hits.get(value)
        lines.append(f"## {label} = 0x{value:x} ({value})")
        lines.append(f"*{note}*")
        lines.append("")
        if not funcs:
            lines.append("_в коде (imm/литералы) не встречается напрямую — значение "
                         "вычисляется или приходит из данных_")
            lines.append("")
            continue
        lines.append("| функция | сайтов | контекст (callgraph) |")
        lines.append("|---|---|---|")
        for func, sites in sorted(funcs.items(), key=lambda kv: -len(kv[1]))[:10]:
            n = nodes.get(hex(func))
            ctx = ""
            if n:
                ins = "; ".join(f"{nodes.get(r, {}).get('name', r)}" for r, _c in n["callers"][:3])
                outs = "; ".join(f"{nodes.get(r, {}).get('name', r)}" for r, _c in n["callees"][:3])
                ctx = f"зовут: {ins or '—'} · зовёт: {outs or '—'}"
            lines.append(f"| `{nm(func)}` (`0x{func:08x}`) | {len(sites)} | {ctx} |")
        lines.append("")

    # П1: область шаблонов 0x11dc* — это ДАННЫЕ (вне кодовых регионов),
    # сырой поиск указателей на них по всему образу + дамп значений.
    lines += ["## П1: таблица выходных прямоугольников 0x11dc* (ДАННЫЕ)", "",
              "Адреса-кандидаты лежат вне кодовых регионов — записи-шаблоны.",
              "СТРУКТУРА (установлено сканом 2026-11-07): записи stride **0x40**,",
              "заголовок u16: **src 3840×2160 (4K UHD) + 2304**, +0x0a u16 1,",
              "затем u32-пары dst W. 6 записей с 4K-заголовком:", ""]
    stock = (EMU / "firmware" / "extracted" / "z50-eg-stock.bin")
    BASE = 0x10020000
    if stock.exists():
        import struct
        data = stock.read_bytes()
        cands = [0x11dc1c3e, 0x11dc1c7e, 0x11dc8416, 0x11dc8d06, 0x11dc9f2e, 0x11dc9f6e]
        W = {0x0f90: "3984 full-width (open gate)", 0x0400: "1024 малое превью",
             0x0122: "290 миниатюра?", 0x0780: "1920 превью 1080p"}
        for c in cands:
            off = c - BASE
            if 0 <= off < len(data) - 0x40:
                u16 = struct.unpack_from("<16H", data, off)
                w1, w2 = u16[7], u16[9]
                lines.append(f"- `0x{c:08x}`: dstW = {w1} ({W.get(w1, '?')}), "
                             f"второе поле {w2}")
        lines += ["",
                  "- КОРРЕЛЯЦИЯ [К+С]: при 4K→3280 записи imp0 **+0x4c8 = 0xf90 = 3984** —",
                  "  точно dst W из шаблонов full-пути (s112-imp-deep-diff.json).",
                  "- ПАРЫ по сценариям: (3984 full + 1024 малое) ×2, (290, 1920) —",
                  "  «запись + превью» каждой ветки; 1920 = путь 1080p-превью (П4).",
                  "- Указателей на записи НЕТ (0 сырых xref) — доступ базой+индексом",
                  "  (вычисляемый адрес); базу таблицы ещё пинить (кандидаты в 0x11dc0042-семье,",
                  "  244 ссылки области, топ-читатель 0x101806xx).",
                  "- 0x11dc8416: dst хранится в +0x10 (=290), а +0x0c = 0 — вариант записи.",
                  ""]
    con.close()

    OUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"OK {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
