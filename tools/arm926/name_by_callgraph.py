#!/usr/bin/env python3
"""name_by_callgraph.py — имена функций ARM926 по графу вызовов открытых исходников.

Продолжение name_from_sources.py: у функций без строк имени по строкам нет, но
если функция ARM926 A уже сопоставлена функции исходника S, то вызываемые A
(в модулях test/*) идут в том же порядке, что вызываемые S (определённые в том
же проекте). Правила (повторяются до неподвижной точки):
  - вызываемые: списки «по первому появлению в тексте» у A и у S; уже названные
    пары — якоря; отрезки между якорями равной длины сопоставляются по порядку;
    если хоть один якорь не на своём месте — функция пропускается целиком;
  - вызывающие: у S ровно один вызывающий в проекте и у A ровно один вызывающий
    в test/* -> они пара;
  - предложение отбрасывается, если имя или адрес предложены дважды за проход.
Нужен уже импортированный firmware/auto-arm926 (имена source-match в тексте).

Результат: записи origin="callgraph" (evidence H) в symbols/symbols-arm926.json
и отчёт build/arm926-callgraph-match.json. Затем import_ghidra --target arm926.
Запуск: python tools/arm926/name_by_callgraph.py
"""
import csv
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import name_from_sources as nfs  # noqa: E402

ROOT = nfs.ROOT
TREE, SYMS = nfs.TREE, nfs.SYMS
INDEX = ROOT / "firmware" / "INDEX-arm926.csv"
CALL_RE = re.compile(r"\b([A-Za-z_]\w*)\s*\(")
KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "else", "case"}


def source_graph():
    """{key: [ключи вызываемых по порядку]}, key = (проект, файл, имя)"""
    bodies, defs = {}, defaultdict(list)
    for proj, d in nfs.SOURCES.items():
        for p in sorted(d.rglob("*")):
            if p.suffix not in (".c", ".cpp"):
                continue
            t = nfs.read_src(p)
            rel = p.relative_to(d).as_posix()
            for m in nfs.FUNC_RE.finditer(t):
                name = m.group(1)
                if name in KEYWORDS:
                    continue
                i, depth = m.end() - 1, 0
                for j in range(i, len(t)):
                    if t[j] == "{":
                        depth += 1
                    elif t[j] == "}":
                        depth -= 1
                        if depth == 0:
                            break
                key = (proj, rel, name)
                bodies[key] = t[i:j]
                defs[(proj, name.split("::")[-1])].append(key)
    graph = {}
    for key, body in bodies.items():
        proj, rel, name = key
        cls = name.split("::")[0] if "::" in name else None
        seq = []
        for m in CALL_RE.finditer(body):
            ks = defs.get((proj, m.group(1)), [])
            if len(ks) > 1:   # перегрузка/одноимённые: тот же класс, затем тот же файл
                ks = ([k for k in ks if cls and k[2].startswith(cls + "::")]
                      or [k for k in ks if k[1] == rel])
            if len(ks) == 1 and ks[0] != key and ks[0] not in seq:
                seq.append(ks[0])
        graph[key] = seq
    lines = {k: sum(1 for x in b.splitlines() if re.sub(r"//.*", "", x).strip() not in ("", "{", "}"))
             for k, b in bodies.items()}
    return graph, lines


def arm_graph():
    rows = list(csv.DictReader(open(INDEX, encoding="utf-8")))
    by_name = {r["name"]: int(r["addr"], 16) for r in rows}
    module = {int(r["addr"], 16): r["module"] for r in rows}
    graph = {}
    for p in TREE.rglob("*.c"):
        a = int(p.name[:8], 16)
        t = p.read_text(encoding="utf-8", errors="replace")
        body = t[t.find("{"):]
        seq = []
        for m in CALL_RE.finditer(body):
            n = m.group(1)
            # переходник thunk_<адрес>_<цель>: цель — FUN_<адрес> или имя (import_ghidra)
            tm = re.match(r"thunk_[0-9a-f]{8}_(?:FUN_([0-9a-f]{8})|(\w+))$", n)
            if tm:
                b = int(tm.group(1), 16) if tm.group(1) else by_name.get(tm.group(2))
            else:
                b = by_name.get(n)
            if b is not None and b != a and b not in seq:
                seq.append(b)
        graph[a] = seq
    size = {int(r["addr"], 16): int(r["size"] or 0) for r in rows}
    return graph, module, size


def main() -> int:
    sg, slines = source_graph()
    ag, module, asize = arm_graph()
    # большая функция исходника не может быть крошечной обёрткой в ARM926
    # (ловит сдвиг порядка, если парсер не увидел определение исходника)
    # (Settings_Interpret ~200 строк -> обёртка getopt 0x14 Б — отказ; wfa_itime_diff 0x2c Б — да)
    plausible = lambda b, k: not (slines.get(k, 0) >= 15 and asize.get(b, 0) < 0x20)
    in_test = lambda a: module.get(a, "").startswith("arm926/test/")
    j = json.loads(SYMS.read_text(encoding="utf-8"))
    j["symbols"] = {k: v for k, v in j["symbols"].items() if v.get("origin") != "callgraph"}
    # известные пары из source-match (ключ исходника — в note: "проект/файл:имя; ...")
    a2s, s2a = {}, {}
    for k, v in j["symbols"].items():
        if v.get("origin") == "source-match":
            src = v["note"].split(";")[0]
            proj, rest = src.split("/", 1)
            rel, name = rest.rsplit(":", 1)
            key = (proj, rel, name)
            if key in sg:
                a2s[int(k, 16)] = key
                s2a[key] = int(k, 16)
    named = {int(k, 16) for k in j["symbols"]}
    s_callers, a_callers = defaultdict(set), defaultdict(set)
    for k, seq in sg.items():
        for c in seq:
            s_callers[c].add(k)
    for a, seq in ag.items():
        for c in seq:
            a_callers[c].add(a)

    new, rounds = {}, 0
    while True:
        rounds += 1
        props = []
        for a, s in list(a2s.items()):
            al = [b for b in ag.get(a, []) if in_test(b)]
            sl = [k for k in sg.get(s, []) if k[0] == s[0]]
            # якоря
            anchors = [(i, sl.index(a2s[b])) for i, b in enumerate(al) if b in a2s and a2s[b] in sl]
            if any(b in a2s and a2s[b] not in sl for b in al):
                continue
            if any(x2 <= x1 or y2 <= y1 for (x1, y1), (x2, y2) in zip(anchors, anchors[1:])):
                continue
            cuts = [(-1, -1)] + anchors + [(len(al), len(sl))]
            for (x1, y1), (x2, y2) in zip(cuts, cuts[1:]):
                seg_a, seg_s = al[x1 + 1:x2], sl[y1 + 1:y2]
                if seg_a and len(seg_a) == len(seg_s):
                    props += [(b, k, f"вызываемый #{x1 + 2 + i} из {s[2]}")
                              for i, (b, k) in enumerate(zip(seg_a, seg_s))]
            # вызывающие
            sc = [k for k in s_callers.get(s, ()) if k[0] == s[0]]
            ac = [b for b in a_callers.get(a, ()) if in_test(b)]
            if len(sc) == 1 and len(ac) == 1:
                props.append((ac[0], sc[0], f"единственный вызывающий {s[2]}"))
        props = [(b, k, why) for b, k, why in props
                 if b not in a2s and k not in s2a and b not in named and in_test(b) and plausible(b, k)]
        cnt_b = defaultdict(set)
        cnt_k = defaultdict(set)
        for b, k, _ in props:
            cnt_b[b].add(k)
            cnt_k[k].add(b)
        added = 0
        for b, k, why in props:
            if len(cnt_b[b]) == 1 and len(cnt_k[k]) == 1 and b not in a2s:
                a2s[b], s2a[k] = k, b
                new[b] = (k, why)
                added += 1
        if not added:
            break

    taken = {v["name"] for v in j["symbols"].values()}
    report = []
    for b, ((proj, rel, name), why) in sorted(new.items()):
        nm = name.replace("::~", "_dtor_").replace("::", "_")
        if nm in nfs.CLASH:
            nm = f"{proj.split('-')[0]}_{nm}"
        if nm in taken:
            continue
        taken.add(nm)
        j["symbols"][f"0x{b:08x}"] = {"name": nm, "kind": "func", "evidence": "H", "origin": "callgraph",
                                      "note": f"{proj}/{rel}:{name}; {why}"}
        report.append({"addr": f"0x{b:08x}", "name": nm, "module": module.get(b), "source": f"{proj}/{rel}:{name}",
                       "why": why})
    SYMS.write_text(json.dumps(j, ensure_ascii=False, indent=1), encoding="utf-8")
    (ROOT / "build" / "arm926-callgraph-match.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"rounds {rounds}; named by call graph: {len(report)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
