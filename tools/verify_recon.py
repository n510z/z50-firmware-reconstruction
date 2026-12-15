#!/usr/bin/env python3
"""verify_recon.py — верификация EG-RECON.BIN (собран из исходников) в Unicorn.

Режимы:
  selftest — загрузить образ на 0x10020000, исполнить вход в ARM-режиме,
             дождаться recon_checkpoint, прочитать recon_results и проверить,
             что все тесты прошли.
  diff     — дифференциальный тест: memcpy/memset ИЗ ОРИГИНАЛЬНОГО EG
             (0x10172fb4 / 0x10173018) против функций, собранных из
             восстановленных исходников (EG-RECON.BIN). Одинаковые входы
             (детерминированный fuzz), сравнение содержимого памяти.

Конвенции исполнения повторяют emulator/tools/z50_native.py:
Cortex-A15, Thumb/ARM, стек с выравниванием, LR на STOP, чистый возврат.
"""
import json
import random
import struct
import sys
from pathlib import Path

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_PROT_READ, UC_PROT_EXEC, UC_PROT_ALL
from unicorn.arm_const import *
try:
    from paths import EMU, MSYS_BIN  # tools/paths.py: env Z50_EMU_ROOT / ../emulator
except ImportError:
    from tools.paths import EMU, MSYS_BIN

ROOT = Path(__file__).resolve().parent.parent
BASE = 0x10020000
RAM = 0xc1800000            # RAM модели QEMU (nikon-z30.c) — совпадает с линкером
STACK = 0xc2800000
STOP = STACK + 0xff000      # внутри отображённого стека (как в z50_native.py)

STOCK_EG = (EMU / "firmware" / "extracted" / "z50-eg-stock.bin")
ORIG_MEMCPY = 0x10172fb4
ORIG_MEMSET = 0x10173018

SAVED = (UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
         UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11)


def load_image(u, path: Path, base=BASE, prot=UC_PROT_READ | UC_PROT_EXEC):
    data = path.read_bytes()
    size = (len(data) + 0xffff) & ~0xffff
    u.mem_map(base, size, prot)
    u.mem_write(base, data)
    return len(data)


def call(u, address, args=(), limit=2_000_000, thumb=False):
    """Вызов функции. ВНИМАНИЕ [S]: memcpy 0x10172fb4 и memset 0x10173018
    оригинального EG — ARM-код (0xE92D4010 = push {r4,lr}); compiled-from-source
    тоже ARM (GCC по умолчанию). Thumb вызывается только с thumb=True."""
    saved = [0x11223300 + i for i in range(8)]
    for r, v in zip(SAVED, saved):
        u.reg_write(r, v)
    for r, v in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3), args[:4]):
        u.reg_write(r, v)
    if len(args) > 4:
        # AAPCS: аргументы с 5-го лежат в стеке по [sp], [sp+4], …
        overflow = b"".join(struct.pack("<I", v & 0xFFFFFFFF) for v in args[4:])
        u.mem_write(STACK, overflow)
    u.reg_write(UC_ARM_REG_SP, STACK)
    u.reg_write(UC_ARM_REG_LR, STOP | 1)
    u.emu_start(address | (1 if thumb else 0), STOP, timeout=5_000_000, count=limit)
    pc = u.reg_read(UC_ARM_REG_PC)
    assert pc == STOP, f"no clean return: pc={pc:#x}"
    return u.reg_read(UC_ARM_REG_R0)


def make_uc(image_path: Path, ram_mb: int = 16) -> Uc:
    u = Uc(UC_ARCH_ARM, UC_MODE_ARM)
    u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A15)
    load_image(u, image_path)
    u.mem_map(RAM, ram_mb * 1024 * 1024, UC_PROT_ALL)
    u.mem_map(STACK, 0x100000, UC_PROT_ALL)
    return u


def read_results(u, results_addr=RAM) -> dict:
    header = u.mem_read(results_addr, 16)
    magic, count, passed, failed = struct.unpack("<4I", header)
    items = []
    blob = u.mem_read(results_addr + 16, min(count, 24) * 16)
    for i in range(min(count, 24)):
        tid, ok, expect, got = struct.unpack_from("<4I", blob, i * 16)
        items.append(dict(id=tid, ok=ok, expect=expect, got=got))
    return dict(magic=magic, count=count, passed=passed, failed=failed, items=items)


def run_selftest() -> dict:
    manifest = json.loads((ROOT / "build" / "EG-RECON-manifest.json").read_text(encoding="utf-8"))
    checkpoint = int(manifest["checkpoint"], 16)
    u = make_uc(ROOT / "build" / "EG-RECON.BIN")
    u.mem_write(STOP, b"\x00" * 4)
    # Исполнение входа: ARM-режим на 0x10020000 (как в модели QEMU)
    try:
        u.emu_start(BASE, checkpoint, timeout=60_000_000, count=0)
    except Exception as exc:
        return dict(mode="selftest", checkpoint_reached=False,
                    pc=hex(u.reg_read(UC_ARM_REG_PC)),
                    fault=repr(exc), verdict="FAIL")
    pc = u.reg_read(UC_ARM_REG_PC)
    results = read_results(u)
    ok = (pc == checkpoint) and results["magic"] == 0x5245434F and \
         results["failed"] == 0 and results["count"] > 0 and \
         results["passed"] == results["count"]
    return dict(mode="selftest", checkpoint_reached=pc == checkpoint, pc=hex(pc),
                results=results, verdict="PASS" if ok else "FAIL")


# ---------------- дифференциальный режим ----------------

def fuzz_cases(seed=20261106):
    rng = random.Random(seed)
    sizes = [0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65,
             127, 128, 129, 255, 256, 300] + [rng.randrange(1, 512) for _ in range(8)]
    cases = []
    for n in sizes:
        pattern = bytes(rng.randrange(256) for _ in range(max(n, 1)))[:max(n, 1)]
        cases.append((n, pattern))
    return cases


def mem_pair_run(u, func, n, pattern, off=0x1000, thumb=False):
    """Возвращает снятый буфер dst после вызова func(dst, src, n)."""
    src = RAM + off
    dst = RAM + off + 1024
    u.mem_write(src, pattern if n else b"")
    u.mem_write(dst, b"\xCC" * max(n, 1))
    call(u, func, (dst, src, n), thumb=thumb)
    return bytes(u.mem_read(dst, n)) if n else b""


def run_diff() -> dict:
    manifest = json.loads((ROOT / "build" / "EG-RECON-manifest.json").read_text(encoding="utf-8"))
    mine_memcpy = int(manifest["symbols"]["memcpy"], 16)
    mine_memset = int(manifest["symbols"]["memset"], 16)
    report = dict(mode="diff",
                  mine_image="EG-RECON.BIN (source-only build)",
                  cases=0, equal=0, unequal=0, funcs={})

    u_orig = make_uc(STOCK_EG)          # оригинальный EG
    u_mine = make_uc(ROOT / "build" / "EG-RECON.BIN")   # собран из исходников

    # Режимы команд сняты по первым байтам [S]:
    #   memcpy 0x10172fb4 = E92D4010 (ARM push {r4,lr}); memset 0x10173018 = Thumb (4F F0 00 02).
    for name, orig_f, orig_thumb, mine_f, mine_thumb in (
            ("memcpy", ORIG_MEMCPY, False, mine_memcpy, False),
            ("memset", ORIG_MEMSET, True, mine_memset, False)):
        rows = []
        for n, pattern in fuzz_cases():
            if name == "memcpy":
                a = mem_pair_run(u_orig, orig_f, n, pattern, thumb=orig_thumb)
                b = mem_pair_run(u_mine, mine_f, n, pattern, thumb=mine_thumb)
            else:
                # [S] 0x10173018 = bzero(dst, n) — 2 аргумента, заполнение НУЛЁМ
                # (декомпил: FUN_10173018(undefined4 *param_1, uint param_2), пишет 0).
                # Эквивалент: мой memset(dst, 0, n).
                dst_o, dst_m = RAM + 0x1000 + 1024, RAM + 0x1000 + 1024
                u_orig.mem_write(dst_o, b"\xCC" * max(n, 1))
                u_mine.mem_write(dst_m, b"\xCC" * max(n, 1))
                call(u_orig, orig_f, (dst_o, n), thumb=orig_thumb)
                call(u_mine, mine_f, (dst_m, 0, n), thumb=mine_thumb)
                a = bytes(u_orig.mem_read(dst_o, n)) if n else b""
                b = bytes(u_mine.mem_read(dst_m, n)) if n else b""
            eq = (a == b)
            rows.append(dict(n=n, equal=eq))
            report["cases"] += 1
            report["equal" if eq else "unequal"] += 1
        bad = [r for r in rows if not r["equal"]]
        report["funcs"][name] = dict(cases=len(rows), mismatched=len(bad),
                                     first_bad=bad[0] if bad else None,
                                     equivalent=(len(bad) == 0))
    report["verdict"] = "PASS" if report["unequal"] == 0 else "FAIL"
    return report


def run_diff_funcs() -> dict:
    """Дифференциальный тест чистых функций (паттерн imp_tiles/memcpy).

    Реестр: (имя символа моей сборки, адрес оригинала, thumb, генератор кейсов).
    Кейс = (аргументы, размер выходного буфера для сравнения)."""
    manifest = json.loads((ROOT / "build" / "EG-RECON-manifest.json").read_text(encoding="utf-8"))
    u_orig = make_uc(STOCK_EG)
    u_mine = make_uc(ROOT / "build" / "EG-RECON.BIN")
    scratch = RAM + 0x2000     # вход
    out_addr = RAM + 0x2100    # выход
    rows_all, funcs_rep = {}, {}

    def gen_tiles():
        widths = [0, 1, 100, 0x3ff, 0x400, 0x401, 0x7b0, 0x7b1, 1000, 1866, 2000,
                  3446, 3999, 4000, 4001, 5000]
        for w in widths:
            for t in (2, 0):
                for dual in (0, 1):
                    desc = bytes([t, 0, 0, 0, w & 0xff, (w >> 8) & 0xff, 0, 0])
                    yield (f"w={w},t={t},dual={dual}", (desc_addr_tile := scratch, dual, out_addr),
                           desc, 10)

    def gen_dims():
        vals = [0, 1, 0x800, 0x1770, 0x15e0, 0xfa0, 0xfff, 0x1000, 0x1001,
                0x2000, 0x8000, 0xffffffff]
        for t in (0, 1):
            for w in vals:
                for h in vals:
                    args = (t, w, h, out_addr)
                    yield (f"t={t},w={w:#x},h={h:#x}", args, b"", 8)

    def _stage_tables():
        """дескрипторы площадей из стока: T1 (0x1136e4dc) и T2 (0x1136e564),
        по 14 пар {base,count} + хвост до 0x100 байт контекста"""
        img = STOCK_EG.read_bytes()
        t1 = (0x1136e4dc, img[0x1136e4dc - BASE:0x1136e4dc - BASE + 0x100])
        t2 = (0x1136e564, img[0x1136e564 - BASE:0x1136e564 - BASE + 0x100])
        # в моём образе этих таблиц нет — пишем и туда тоже (pre_in-кортеж);
        # зоны u_mine RAM: make_uc мапит RAM отдельно — таблицы в ROM-области
        # образа (0x1136xxxx) недоступны на запись => дублируем в RAM-слепок?
        return t1, t2

    def gen_t1_select():
        t1, _ = _stage_tables()
        for area in range(0, 18):          # 0..15 в таблице + 16/17 за ней
            for mode in range(0, 5):       # mode 4: фильтр 4->1 (area 0/3/0xf)
                yield (f"area={area},mode={mode}", (area, mode), t1, 0)

    def gen_t2_select():
        _, t2 = _stage_tables()
        for area in range(0, 18):
            for mode in range(0, 5):
                yield (f"area={area},mode={mode}", (area, mode), t2, 0)

    def gen_sensor_req():
        # полная карта классов 0..8 × параметров (6-арг вызов: r0-r3 + стек)
        for cls in range(0, 9):
            for p2 in (0, 1, 2, 3):
                for p3 in (0, 1, 2, 3):
                    for p5 in (0, 1, 3, 6, 7):
                        for p6 in (0, 1, 2):
                            args = (cls, p2, p3, 0xAA, p5, p6)
                            yield (f"cls={cls},p2={p2},p3={p3},p5={p5},p6={p6}",
                                   args, b"", 0)

    REGISTRY = [
        # (имя символа, адрес оригинала, orig Thumb?, генератор, описание, сравн.возврат)
        # NB: исходная сборка EG-RECON — ARM (gcc без -mthumb), оригиналы — Thumb.
        ("imp_tiles_compute", 0x100bc20a, True, gen_tiles,
         "desc{+0 type u8, +4 W u16}, dual, out[5xu16]", False),
        ("stage_dims_prepare", 0x100cb018, True, gen_dims,
         "type, w, h, out[4xu16] — контракты >>3/0x100/cap", False),
        ("sensor_request_type_build", 0x1011e0cc, True, gen_sensor_req,
         "6 аргументов (msg[0],[1],[5],—,[2],p6) -> тип запроса 0..11", True),
        ("resizer_stage_t1_select", 0x10100efa, True, gen_t1_select,
         "(area, mode) -> запись T1 или 0 (таблицы 0x1136e4dc)", True),
        ("resizer_stage_t2_select", 0x10100f24, True, gen_t2_select,
         "(area, mode) -> запись T2 или 0 (таблицы 0x1136e564)", True),
    ]

    for name, orig, orig_thumb, gen, note, cmp_ret in REGISTRY:
        mine = int(manifest["symbols"][name], 16)
        rows = []
        for label, args, pre_in, outlen in gen():
            if pre_in:
                if isinstance(pre_in, tuple):
                    # (addr, bytes): запись таблицы по АБСОЛЮТНОМУ адресу
                    # в оба образа (например, дескрипторы площадей ресайзера).
                    # Образ мапнут READ|EXEC: при отказе открываем страницу.
                    from unicorn import UcError
                    u_orig.mem_write(pre_in[0], pre_in[1])
                    try:
                        u_mine.mem_write(pre_in[0], pre_in[1])
                    except UcError:
                        page = pre_in[0] & ~0xFFF
                        u_mine.mem_protect(page, 0x1000, UC_PROT_ALL)
                        u_mine.mem_write(pre_in[0], pre_in[1])
                else:
                    u_orig.mem_write(scratch, pre_in)
                    u_mine.mem_write(scratch, pre_in)
            results = []
            for u, f, th in ((u_orig, orig, orig_thumb), (u_mine, mine, False)):
                u.mem_write(out_addr, b"\xEE" * max(outlen, 8))
                rv = call(u, f, args, thumb=th)
                results.append((bytes(u.mem_read(out_addr, outlen)), rv & 0xFFFFFFFF))
            eq = (results[0][0] == results[1][0]) and \
                 (not cmp_ret or results[0][1] == results[1][1])
            rows.append(dict(case=label, equal=eq,
                             orig=results[0][0].hex(), mine=results[1][0].hex()))
        bad = [r for r in rows if not r["equal"]]
        funcs_rep[name] = dict(orig=f"0x{orig:08x} (Thumb [S])", note=note,
                               cases=len(rows), mismatched=len(bad),
                               first_bad=bad[0] if bad else None,
                               equivalent=(len(bad) == 0))
        rows_all[name] = rows

    total_bad = sum(f["mismatched"] for f in funcs_rep.values())
    rep = dict(mode="diff-funcs", funcs=funcs_rep,
               cases=sum(f["cases"] for f in funcs_rep.values()),
               mismatched=total_bad,
               verdict="PASS" if total_bad == 0 else "FAIL")
    return rep


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if mode == "selftest":
        rep = run_selftest()
    elif mode == "diff-funcs":
        rep = run_diff_funcs()
    else:
        rep = run_diff()
    print(json.dumps(rep, indent=2, ensure_ascii=False))
    out = ROOT / "build" / f"recon-verify-{mode}.json"
    out.write_text(json.dumps(rep, indent=2, ensure_ascii=False), encoding="utf-8")
    return 0 if rep["verdict"] == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
