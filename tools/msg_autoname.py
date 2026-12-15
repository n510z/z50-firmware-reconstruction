#!/usr/bin/env python3
"""msg_autoname.py — авто-разметка docs/MESSAGES.md (489 сообщений).

Для каждого id собирает ссылающиеся функции (колонка «ссылается»),
сопоставляет их модули из build/callgraph.json и INDEX.csv, выводит
домен-префикс + топ-2 модуля в колонку «смысл» в формате
`<домен> (мод1/мод2) [С]`. Конкретику НЕ выдумывает — только домен по
модулям. Якорные id из firmware/src (imp_job и диспетчеры) приоритетны.

Запуск: python tools/msg_autoname.py [--dry]
"""
import csv
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MESSAGES = ROOT / "docs" / "MESSAGES.md"
CALLGRAPH = ROOT / "build" / "callgraph.json"
INDEX = ROOT / "firmware" / "INDEX.csv"

# Домены по префиксу модуля (module из callgraph.json / INDEX.csv)
DOMAIN_RULES = [
    ("services/imp", "imp"),
    ("services/capture", "cap"),
    ("services/movie", "movie"),
    ("services/display", "disp"),
    ("services/settings", "set"),
    ("services/ptp", "ptp"),
    ("services/storage", "storage"),
    ("services/power", "pwr"),
    ("services/usb", "usb"),
    ("services/wireless", "wl"),
    ("drivers/sensor", "sensor"),
    ("drivers/videopipe", "vp"),
    ("drivers/resizer", "rsz"),
    ("drivers/lens", "lens"),
    ("drivers/flash", "flash"),
    ("drivers/card", "card"),
    ("drivers/fileio", "fileio"),
    ("kernel/core", "kern"),
    ("modules/gen", "gen"),
]

# Якоря [К/S] из курированных источников (приоритет над авто-доменом)
ANCHORS = {
    "0x42180810": "imp: acquire-запрос ступени IMP [К: imp_job.c]",
    "0x42180804": "imp: старт обработки [К: imp_job.c]",
    "0x42180803": "imp: завершение обработки [К: imp_job.c]",
    "0x42180806": "imp: abort обработки [К: imp_job.c]",
    "0x4218080b": "imp: fatal IMP [К: imp_job.c]",
}

ROW_RE = re.compile(
    r"^\| (0x[0-9a-fA-F]+) \|([^|]*)\|([^|]*)\|([^|]*)\|([^|]*)\|([^|]*)\|")


def module_of(fn: str, nodes: dict, index_mods: dict) -> str:
    key = "0x" + fn.lower().removeprefix("0x")
    n = nodes.get(key, {})
    if n and n.get("module"):
        return n["module"]
    m = index_mods.get(fn.lower(), "")
    if m:
        return m
    # функция не декомпилирована (module=null) — модуль её ВЫЗЫВАЮЩИХ
    for c, _ in (n or {}).get("callers", [])[:4]:
        cn = nodes.get(c, {})
        if cn.get("module"):
            return cn["module"] + "(via caller)"
    return ""


def domain_of(module: str) -> str:
    for prefix, dom in DOMAIN_RULES:
        if module.startswith(prefix):
            return dom
    if module:
        top = module.split("/")[0]
        return {"services": "svc", "drivers": "drv", "modules": "mod",
                "kernel": "kern", "core": "core"}.get(top, top[:6])
    return ""


def main() -> int:
    dry = "--dry" in sys.argv
    nodes = json.loads(CALLGRAPH.read_text(encoding="utf-8"))["nodes"]
    index_mods = {}
    with INDEX.open(encoding="utf-8", errors="replace") as f:
        for row in csv.DictReader(f):
            index_mods[row["name"].lower()] = row["module"]

    lines = MESSAGES.read_text(encoding="utf-8").splitlines()
    out, named, skipped = [], 0, 0
    for line in lines:
        m = ROW_RE.match(line)
        if not m:
            out.append(line)
            continue
        mid, meaning, sites, refs, senders, waiters = m.groups()
        mid_l = mid.lower()
        if meaning.strip():
            out.append(line)
            continue
        # якорь?
        if mid_l in ANCHORS:
            new = ANCHORS[mid_l]
            out.append(f"| {mid} | {new} |{sites}|{refs}|{senders}|{waiters} |")
            named += 1
            continue
        # функции-ссылатели
        fns = [x.strip() for x in refs.split(",") if x.strip() and
               x.strip() != "—"]
        mods = []
        for fn in fns:
            mod = module_of(fn, nodes, index_mods)
            if mod:
                mods.append(mod)
        if not mods:
            out.append(line)
            skipped += 1
            continue
        cnt = Counter(mods)
        top = [m2 for m2, _ in cnt.most_common(2)]
        dom = domain_of(top[0])
        label = f"{dom}: {top[0]}" + (f"/{top[1]}" if len(top) > 1 else "")
        out.append(f"| {mid} | {label} [С] |{sites}|{refs}|{senders}|{waiters} |")
        named += 1

    if not dry:
        MESSAGES.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"размечено: {named}, без модуля (пропущено): {skipped}, "
          f"dry={dry}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
