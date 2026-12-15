#!/usr/bin/env python3
"""extract_payloads.py — груз, который ARM926 передаёт другим ядрам.

За концом кода ARM926 (0xc110c000) в блобе лежат не его функции, а прошивки
чипа Murata 1MW = Broadcom BCM43455c0 (Wi-Fi + Bluetooth), которые ARM926
загружает в чип (docs/ARM926-RU.md §7):
  - патч Bluetooth BCM4345C0 в формате .hcd (HCI Write_RAM / Launch_RAM);
  - два образа Wi-Fi 7.45.244 (STA и APSTA) для RAM чипа с базой 0x198000;
  - NVRAM-переменные платы.
Границы — symbols/modules-arm926.json "payload". Здесь они вырезаются в
build/arm926-payloads/ с manifest.json (адреса в EG и ARM926, база загрузки,
sha256) и проверяются: цепочка HCI-записей .hcd и база 0x198000 по
указателям на строки.

Запуск: python tools/arm926/extract_payloads.py <stock.bin>
"""
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BASE = 0x10020000
IMAGE = 0x119ec030
LINK = 0xc1000000
WLAN_RAM = 0x198000


def hcd_segments(b: bytes):
    """HCI-записи .hcd: opcode u16, len u8, данные. Write_RAM 0xfc4c — адрес u32 + байты."""
    p, n, segs = 0, 0, []
    while p + 3 <= len(b):
        op, ln = struct.unpack_from("<HB", b, p)
        if op == 0xfc4c:
            a = struct.unpack_from("<I", b, p + 3)[0]
            if segs and segs[-1][1] == a:
                segs[-1][1] = a + ln - 4
            else:
                segs.append([a, a + ln - 4])
        p += 3 + ln
        n += 1
        if op == 0xfc4e:          # Launch_RAM — конец патча
            break
    return n, p, segs


def string_ptr_hits(img: bytes, base: int):
    """Сколько 32-битных слов образа в [base, base+len) указывают на начало строки."""
    hit = tot = 0
    for (w,) in struct.iter_unpack("<I", img[:len(img) & ~3]):
        if base <= w < base + len(img):
            tot += 1
            o = w - base
            if o > 0 and img[o - 1] == 0 and all(32 <= c < 127 for c in img[o:o + 3]):
                hit += 1
    return hit, tot


def main() -> int:
    d = Path(sys.argv[1]).read_bytes()
    j = json.loads((ROOT / "symbols" / "modules-arm926.json").read_text(encoding="utf-8"))
    out = ROOT / "build" / "arm926-payloads"
    out.mkdir(parents=True, exist_ok=True)
    manifest = []
    for r in j["payload"]:
        lo, hi = int(r["lo"], 16), int(r["hi"], 16)
        eg = lo - LINK + IMAGE
        b = d[eg - BASE:eg - BASE + (hi - lo)]
        name = r["name"]
        check = ""
        if name.endswith(".hcd"):
            z = b.find(b"\0") + 1                     # имя патча, затем записи
            n, end, segs = hcd_segments(b[z:])
            b = b[z:z + end]
            check = (f"{n} HCI-записей, Write_RAM: "
                     + ", ".join(f"0x{s:06x}..0x{e:06x}" for s, e in segs if e - s >= 0x100))
        elif name.endswith(".bin"):
            hit, tot = string_ptr_hits(b, WLAN_RAM)
            alt = max(string_ptr_hits(b, x)[0] for x in (WLAN_RAM - 4, WLAN_RAM + 4, 0x180000))
            check = (f"база 0x{WLAN_RAM:x}: {hit}/{tot} литералов на начало строки "
                     f"(соседние базы <= {alt})")
        elif name.endswith(".txt"):
            b = b.rstrip(b"\0")
            s = b.find(b"bcm943455")
            b = b[s:] if s >= 0 else b
            check = f"{b.count(bytes(1)) + 1} переменных"
            b = b.replace(b"\0", b"\n")
        (out / name).write_bytes(b)
        manifest.append({**r, "eg": f"0x{eg:08x}", "size": f"0x{len(b):x}",
                         "sha256": hashlib.sha256(b).hexdigest(), "check": check})
        print(f"{name:60s} EG 0x{eg:08x} 0x{len(b):6x}  {check}")
    (out / "manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"-> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
