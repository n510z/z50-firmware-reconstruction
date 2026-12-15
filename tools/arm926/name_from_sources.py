#!/usr/bin/env python3
"""name_from_sources.py — имена функций ARM926 по открытым исходникам (third_party/).

Как с T-Kernel для главного CPU: в ARM926 вшиты iperf 2.0.2 и Wi-Fi Test Suite
DUT (third_party/README-ARM926-SOURCES.md). Строковые литералы функции исходника
сравниваются со строками, на которые ссылается функция дерева ARM926 (метки
s_…_c1xxxxxx и DAT_-литералы, раскрытые по arm926.bin). Имя ставится, если
  - у лучшего кандидата >= 2 общих «редких» строк (evidence S), или
    1 общая строка >= 16 символов, которая во всех исходниках есть только у него (H);
  - кандидат один (без ничьей), и на это имя не претендует функция с большим счётом.
Редкая строка — >= 6 значащих символов и не чистый формат ("%s\\n", "%d").

Результат: build/arm926-source-match.json и записи origin="source-match" в
symbols/symbols-arm926.json (прежние source-match заменяются; ручные имена
не трогаются). Затем: python tools/import_ghidra.py --fresh --target arm926 ...

Запуск: python tools/arm926/name_from_sources.py <arm926.bin>
"""
import json
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TREE = ROOT / "firmware" / "auto-arm926"
SYMS = ROOT / "symbols" / "symbols-arm926.json"
SOURCES = {
    "iperf-2.0.2": ROOT / "third_party" / "iperf-2.0.2",
    "wfa-dut": ROOT / "third_party" / "wifi-test-suite-linux-dut",
}
LINK = 0xc1000000
# имена, которые нельзя брать как есть (конфликт с libc/входом программы)
CLASH = {"main", "error", "delay", "signal", "snprintf", "vsnprintf", "strcpy", "strlen",
         "inet_ntop", "inet_pton", "gettimeofday", "getopt", "getopt_long", "usage", "warn"}

STR_RE = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
# + K&R-определения (iperf src/gnu_getopt*.c): `f (a, b)\n int a; char *b;\n{`
FUNC_RE = re.compile(r"^[A-Za-z_][\w \t\*&:<>,]*?\b([A-Za-z_]\w*(?:::~?\w+)?)\s*\(([^;{}]*)\)\s*(?:const\s*)?"
                     r"(?:[^{}();]{1,80};\s*){0,8}\{", re.M)
REF_RE = re.compile(r"\b(?:s|u|DAT|PTR_DAT|PTR_s)_(?:\w*?_)?(c1[0-9a-f]{6})\b")


def unescape(s: str) -> str:
    return (s.replace("\\n", "\n").replace("\\r", "\r").replace("\\t", "\t")
             .replace('\\"', '"').replace("\\\\", "\\"))


def norm(s: str) -> str:
    return re.sub(r"\s+", " ", s).strip()


def significant(s: str) -> bool:
    core = re.sub(r"%[-+ #0-9.]*[lhzq]*[a-zA-Z]|\\.|[^A-Za-z]", "", s)
    return len(core) >= 6


GLOBAL_STR_RE = re.compile(r"\bconst\s+char\s*(?:\*\s*)?(\w+)\s*(?:\[\s*\])?\s*=\s*((?:\"(?:[^\"\\\n]|\\.)*\"\s*)+);")


def read_src(p: Path) -> str:
    t = p.read_text(encoding="latin-1")
    return re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), t, flags=re.S)


def global_strings(d: Path):
    """iperf держит сообщения в глобальных `const char x[] = "..."` (src/Locale.c):
    функция ссылается на имя, а не на литерал. {имя: строка}"""
    g = {}
    for p in d.rglob("*"):
        if p.suffix in (".c", ".cpp"):
            for m in GLOBAL_STR_RE.finditer(read_src(p)):
                g[m.group(1)] = norm(unescape("".join(STR_RE.findall(m.group(2)))))
    return g


def source_functions():
    """{(проект, файл, функция): set(строк)}"""
    out = {}
    for proj, d in SOURCES.items():
        glob = global_strings(d)
        for p in sorted(d.rglob("*")):
            if p.suffix not in (".c", ".cpp"):
                continue
            t = read_src(p)
            for m in FUNC_RE.finditer(t):
                name = m.group(1)
                if name in ("if", "while", "for", "switch", "return", "sizeof"):
                    continue
                # тело: до парной скобки
                i, depth = m.end() - 1, 0
                for j in range(i, len(t)):
                    if t[j] == "{":
                        depth += 1
                    elif t[j] == "}":
                        depth -= 1
                        if depth == 0:
                            break
                body = t[i:j]
                # склейка соседних литералов "a" "b"
                body = re.sub(r'"\s*\n\s*"', "", body)
                ss = {norm(unescape(x)) for x in STR_RE.findall(body)}
                ss |= {glob[w] for w in set(re.findall(r"\b\w+\b", body)) if w in glob}
                ss = {s for s in ss if significant(s)}
                if ss:
                    rel = p.relative_to(d).as_posix()
                    out[(proj, rel, name)] = ss
    return out


def arm926_functions(blob: bytes):
    def cstr(a):
        o = a - LINK
        if not 0 <= o < len(blob) - 1:
            return ""
        e = blob.find(b"\0", o, o + 400)
        s = blob[o:e if e > 0 else o]
        if len(s) < 3 or any(not (32 <= c < 127 or c in (9, 10, 13)) for c in s):
            return ""
        return s.decode("latin-1")

    out = {}
    for p in TREE.rglob("*.c"):
        a = int(p.name[:8], 16)
        t = p.read_text(encoding="utf-8", errors="replace")
        body = t[t.find("{"):]
        ss = set()
        for m in REF_RE.finditer(body):
            x = int(m.group(1), 16)
            s = cstr(x)
            if not s and x % 4 == 0 and 0 <= x - LINK < len(blob) - 4:
                s = cstr(struct.unpack_from("<I", blob, x - LINK)[0])
            if s and significant(s):
                ss.add(norm(s))
        if ss:
            out[a] = (ss, p.parent.relative_to(TREE).as_posix(), p.stem[9:])
    return out


def main() -> int:
    blob = Path(sys.argv[1]).read_bytes()
    src = source_functions()
    owners = defaultdict(set)
    for k, ss in src.items():
        for s in ss:
            owners[s].add(k)
    arm = arm926_functions(blob)
    print(f"source functions with strings: {len(src)}; ARM926 functions with strings: {len(arm)}")

    cands = []
    for a, (ss, mod, cur) in arm.items():
        score = defaultdict(list)
        for s in ss:
            hits = set(owners.get(s, ()))
            if not hits and len(s) >= 16:          # строка Nikon = литерал + обрамление макроса
                hits = {k for o, ks in owners.items() if len(o) >= 16 and o in s for k in ks}
            for k in hits:
                score[k].append(s)
        if not score:
            continue
        ranked = sorted(score.items(), key=lambda kv: -len(kv[1]))
        best, strs = ranked[0]
        if len(ranked) > 1 and len(ranked[1][1]) == len(strs):
            continue                                  # ничья
        unique_long = any(len(s) >= 16 and len(owners.get(s, {best})) == 1 for s in strs)
        if len(strs) >= 2:
            ev = "S"
        elif unique_long:
            ev = "H"
        else:
            continue
        cands.append((len(strs), a, best, ev, strs, mod, cur))

    cands.sort(key=lambda c: (-c[0], c[1]))
    taken, result = set(), []
    # source-match и производные от них callgraph пересчитываются (после этого
    # скрипта — tools/arm926/name_by_callgraph.py); ручные имена неприкосновенны
    AUTO_ORIGINS = ("source-match", "callgraph")
    manual = {k for k, v in json.loads(SYMS.read_text(encoding="utf-8"))["symbols"].items()
              if v.get("origin") not in AUTO_ORIGINS}
    for n, a, (proj, rel, fname), ev, strs, mod, cur in cands:
        name = fname.replace("::~", "_dtor_").replace("::", "_")
        if name in CLASH:
            name = f"{proj.split('-')[0]}_{name}"
        if name in taken or f"0x{a:08x}" in manual:
            continue
        taken.add(name)
        result.append({"addr": f"0x{a:08x}", "name": name, "evidence": ev, "module": mod,
                       "source": f"{proj}/{rel}:{fname}", "matched": sorted(strs)[:4], "n": n})

    (ROOT / "build" / "arm926-source-match.json").write_text(
        json.dumps(sorted(result, key=lambda r: r["addr"]), ensure_ascii=False, indent=1), encoding="utf-8")
    j = json.loads(SYMS.read_text(encoding="utf-8"))
    j["symbols"] = {k: v for k, v in j["symbols"].items() if v.get("origin") not in AUTO_ORIGINS}
    for r in result:
        j["symbols"][r["addr"]] = {"name": r["name"], "kind": "func", "evidence": r["evidence"],
                                   "origin": "source-match",
                                   "note": f"{r['source']}; общих строк {r['n']}"}
    SYMS.write_text(json.dumps(j, ensure_ascii=False, indent=1), encoding="utf-8")
    by = defaultdict(int)
    for r in result:
        by[r["source"].split("/")[0]] += 1
    print(f"named: {len(result)} ({dict(by)}); S={sum(r['evidence'] == 'S' for r in result)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
