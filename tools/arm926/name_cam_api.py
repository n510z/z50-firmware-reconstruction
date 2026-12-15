#!/usr/bin/env python3
"""name_cam_api.py — имена 115 команд CAM_* сервиса 2 IPCU (docs/ARM926-RU.md §8.2).

Таблица CAM ниже — вывод; скрипт перепроверяет каждое имя четырьмя признаками из
arm926.bin и деревьев и печатает расхождения:
  E  таблица имён событий: FUN_c1091508(код) -> "CAM_*_ACCEPT"/события, прогоняется
     в Unicorn по всем кодам (0x1000.. BT, 0x1100 SPP, 0x1200 FTP, 0x2000 LE,
     0x2100 GATTC, 0x2200 GATTS, 0x7000 Wi-Fi, 0x8000 WPS, 0x4000+ уведомления);
  L  строка лога тестов Nikon (модуль bt/aic_cam_api): `bl <реализация>` и сразу
     следующий `bl printf("CAM_Xxx(...) return=%d")`; берётся только
     непосредственно предыдущий BL, кроме 0xc1025ca8 (код -> строка ошибки);
     окно из нескольких BL ошибалось на 0x20;
  T  ожидание теста: `strh <код события>, [rX,#8]` перед `bl <реализация>`;
  C  ядро (app/cam_api_core): сообщение стеку {класс +0xc, подкод +0xd};
     подкод = номер события подтверждения + 1 (у класса 1: +2, после 0x16: +3).
Пишет: symbols/symbols-arm926.json (origin cam-api: реализации CAM_*, ядра CamCore_*),
symbols/symbols.json (origin cam-api: обёртки главного CPU Arm926Cam_*, вызывающие
Arm926CamApi_Call(cmd,...)), build/cam-api.json/.md. После — tools/arm926/ipcu_map.py
(обёртки Ipcu2_CmdXX_<имя>) и import_ghidra для обоих деревьев.

Запуск: python tools/arm926/name_cam_api.py <arm926.bin>   (нужны capstone, unicorn)
"""
import bisect
import collections
import csv
import json
import re
import struct
import sys
from pathlib import Path

from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB
from capstone.arm import ARM_OP_IMM, ARM_OP_MEM

ROOT = Path(__file__).resolve().parents[2]
LINK = 0xc1000000
CODE_END = 0xc110c000
EVNAME_FN = 0xc1091508          # app/cam_status: код события -> строка
ERRSTR_FN = 0xc1025ca8          # тесты: код возврата -> строка для "%d(%s)", между вызовом и логом
DEFAULT_IMPL = {0x5d: 0xc109421c,  # обёртка сначала зовёт net/TcpSocket
                0x61: 0xc10942fc}  # отложенный вызов через IpcuQueue_Put (заглушка 0xc101938c)

# cmd: (имя, основание). Регистр в именах без строки лога восстановлен из *_ACCEPT [H-регистр].
CAM = [
    "CAM_Init", "CAM_Deinit", "CAM_GetLocalAddr", "CAM_SetLocalCOD", "CAM_SetLocalName",
    "CAM_GetLocalName", "CAM_SetAccessMode", "CAM_SetConnMasterRole", "CAM_SetSecurity",
    "CAM_SetDebugMode", "CAM_SetPin", "CAM_SspConfirm", "CAM_SspPassKey", "CAM_ExtractAddr",
    "CAM_Inquiry", "CAM_CancelInquiry", "CAM_GetRemoteName", "CAM_CancelGetRemoteName",
    "CAM_GetRSSI", "CAM_QuerySDP", "CAM_CancelQuery", "CAM_SaveDDB", "CAM_GetDDBPtr",
    "CAM_SetDDB", "CAM_QueryDDB", "CAM_EnumDDB", "CAM_DeleteDDB", "CAM_ReqSniff",
    "CAM_ReqUnsniff", "CAM_EnterSleepMode", "CAM_LeaveSleepMode",
    "BtGattDb_SetDatabase",      # 0x1f: *(0xc104024c) = arg; строки нет [H]
    "CAM_GetBtLibVersion",       # 0x20: возвращает "1.9", тест печатает BTLIB_VER:%s [H-имя]
    "CAM_SppOpen", "CAM_SppRespond", "CAM_SppClose", "CAM_SppRead", "CAM_SppWrite", "CAM_SppModem",
    "CAM_FtpServerOpen", "CAM_FtpServerClose", "CAM_FtpServerRespond", "CAM_FtpServerAbort",
    "CAM_FtpConnect", "CAM_FtpDisconnect", "CAM_FtpSetFolder", "CAM_FtpGetFolderListing",
    "CAM_FtpWrite", "CAM_FtpRead", "CAM_FtpPullObject", "CAM_FtpPushObject",
    "CAM_LeInit", "CAM_LeDeinit", "CAM_LeSetRandomAddress", "CAM_LeGetAdvertTxPower",
    "CAM_LeStartScanning", "CAM_LeStopScanning", "CAM_LeSetVendorAdvertisingData",
    "CAM_LeSetAdvertData", "CAM_LeSetScanRspData", "CAM_LeSetAdvertParms",
    "CAM_LeStartAdvertising", "CAM_LeStopAdvertising", "CAM_LeExtractUuid",
    "CAM_LeExtractBtDevAddr", "CAM_LeExtractDeviceName",
    "CAM_GattcConnect", "CAM_GattcDisconnect", "CAM_GattcDiscoverService",
    "CAM_GattcDiscoverCharacteristic", "CAM_GattcReadCharacteristicValue",
    "CAM_GattcWriteCharacteristicValue", "CAM_GattcSetNotify",
    "CAM_GattsRegister", "CAM_GattsUnregister", "CAM_GattsInitService",
    "CAM_GattsAddCharacteristic", "CAM_GattsDisconnect", "CAM_GattsReadCharacteristicResponse",
    "CAM_GattsWriteCharacteristicResponse", "CAM_GattsNotifyCharacteristic",
    "CAM_GattsIndicateCharacteristic", "CAM_GattsSetDeviceInfoService",
    "CAM_iAPConfig", "CAM_iAPInfo", "CAM_iAPOpen", "CAM_iAPClose", "CAM_iAPRead",
    "CAM_iAPWrite", "CAM_iAPTest", "CAM_iAPRequestAppLaunch",
    "CAM_WifiInit", "CAM_WifiDeinit", "CAM_WifiSoftApStart", "CAM_WifiSoftApStop",
    "CAM_WifiSoftApDeauth", "CAM_WifiPrintLog", "CAM_WifiGetStatus", "CAM_WifiGetVersion",
    "CAM_WifiGetMac", "CAM_WifiSetCountryCode", "CAM_WifiGetChannelList", "CAM_WifiScan",
    "CAM_WifiConnect", "CAM_WifiDisconnect", "CAM_WifiNetifUp",
    "CAM_WpsRegInit", "CAM_WpsRegDeinit", "CAM_WpsRegStart", "CAM_WpsRegCancel",
    "CAM_WpsEnlInit", "CAM_WpsEnlDeinit", "CAM_WpsEnlStart", "CAM_WpsEnlCancel",
    "CAM_WpsEnlCreatePinCode",
]
# функции без номера IPCU (локальные), подтверждены строкой лога или подкодом
EXTRA = {
    0xc1093ddc: ("CAM_CameraApiInit", "S", "тест: bl + лог CAM_CameraApiInit() return=%d (0xc101b1d0)"),
    0xc1093e3a: ("CAM_CameraApiDeinit", "S", "тест: bl + лог CAM_CameraApiDeinit() (0xc101b2dc)"),
    0xc1095836: ("CamCore_WifiSoftApChannelSwitch", "S",
                 "ядро: класс 0x19 подкод 6 = CAM_WIFISOFTAPCHANNELSWITCH_ACCEPT 0x7005; номера IPCU нет"),
    0xc101938c: ("Ipcu2_Cmd61_Deferred", "S", "отложенный вызов CAM_WifiGetStatus(arg0) из очереди IPCU"),
}
# класс сообщения -> база кодов подтверждения
CLASS_BASE = {0x01: 0x1000, 0x04: 0x1100, 0x07: 0x1200, 0x0a: 0x2000, 0x0d: 0x2100,
              0x0f: 0x2200, 0x19: 0x7000, 0x1c: 0x8000}

blob = b""
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
md.detail = True


def u32(a):
    return struct.unpack_from("<I", blob, a - LINK)[0]


def cstr(a):
    o = a - LINK
    if not 0 <= o < len(blob):
        return None
    e = blob.find(b"\0", o, o + 200)
    s = blob[o:e] if e > o else b""
    if len(s) < 3 or any((c < 0x20 and c not in (9, 10, 13)) or c > 0x7e for c in s):
        return None
    return s.decode()


def event_names():
    """E: прогон FUN_c1091508 по кодам событий в Unicorn."""
    from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UcError
    from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_LR, UC_ARM_REG_SP
    mu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    mu.mem_map(LINK, ((len(blob) + 0xfff) & ~0xfff) + 0x100000)
    mu.mem_write(LINK, blob)
    mu.mem_map(0x20000000, 0x10000)
    mu.mem_map(0x30000000, 0x1000)
    mu.mem_write(0x30000000, b"\xfe\xe7")
    out = {}
    for hi in range(0, 0x10):
        for lo in range(0, 0x300):
            code = hi << 12 | lo
            mu.reg_write(UC_ARM_REG_SP, 0x20008000)
            mu.reg_write(UC_ARM_REG_R0, code)
            mu.reg_write(UC_ARM_REG_LR, 0x30000001)
            try:
                mu.emu_start(EVNAME_FN | 1, 0x30000000, count=2000)
            except UcError:
                continue
            s = cstr(mu.reg_read(UC_ARM_REG_R0))
            if s and s.startswith("CAM_") and s != "CAM_UNKNOWN":
                out[code] = s
    return out


def walk(starts, visit):
    """Линейный проход каждой функции до начала следующей (Гидра обрывает тесты
    после ложно-noreturn 0xc1025ca8)."""
    for k, fa in enumerate(starts):
        if fa >= CODE_END:
            continue
        end = min(starts[k + 1] if k + 1 < len(starts) else fa + 0x100, fa + 0x2000)
        regs = {}
        state = {"bls": [], "expect": None}
        for ins in md.disasm(blob[fa - LINK:end - LINK], fa):
            ops, mn = ins.operands, ins.mnemonic
            if mn == "push":
                state = {"bls": [], "expect": None}
            if mn == "bl" and ops and ops[0].type == ARM_OP_IMM:
                visit(ins, ops[0].imm & 0xffffffff, regs, state)
                for r in ("r0", "r1", "r2", "r3", "r12"):
                    regs.pop(r, None)
                continue
            try:
                if mn.startswith("ldr") and len(ops) == 2 and ops[1].type == ARM_OP_MEM \
                        and ins.reg_name(ops[1].mem.base) == "pc":
                    regs[ins.reg_name(ops[0].reg)] = u32(((ins.address + 4) & ~3) + ops[1].mem.disp)
                elif mn == "adr":
                    regs[ins.reg_name(ops[0].reg)] = ((ins.address + 4) & ~3) + ops[1].imm
                elif mn.startswith("mov") and len(ops) == 2 and ops[1].type == ARM_OP_IMM:
                    regs[ins.reg_name(ops[0].reg)] = ops[1].imm
                elif mn.startswith("mov") and len(ops) == 2:
                    regs[ins.reg_name(ops[0].reg)] = regs.get(ins.reg_name(ops[1].reg))
                elif mn.startswith("lsl") and len(ops) == 3 and ops[2].type == ARM_OP_IMM:
                    v = regs.get(ins.reg_name(ops[1].reg))
                    regs[ins.reg_name(ops[0].reg)] = (v << ops[2].imm) & 0xffffffff if v is not None else None
                elif mn.startswith("add") and ops[-1].type == ARM_OP_IMM and len(ops) in (2, 3):
                    v = regs.get(ins.reg_name(ops[-2].reg))
                    regs[ins.reg_name(ops[0].reg)] = v + ops[-1].imm if v is not None else None
                elif mn == "strh" and ops[1].type == ARM_OP_MEM and ops[1].mem.disp == 8:
                    state["expect"] = regs.get(ins.reg_name(ops[0].reg))
                elif ops and ops[0].type != ARM_OP_MEM and not mn.startswith(("str", "cmp", "tst", "b", "pop")):
                    regs[ins.reg_name(ops[0].reg)] = None
            except Exception:  # noqa: BLE001 — операнды без reg
                pass


def main() -> int:
    global blob
    blob = Path(sys.argv[1]).read_bytes()
    assert len(CAM) == 0x73, len(CAM)
    im = json.loads((ROOT / "build" / "ipcu-map.json").read_text(encoding="utf-8"))
    rows = [r for r in im["arm926_commands"] if r["service"] == 2]
    impl = {}
    for r in rows:
        a = DEFAULT_IMPL.get(r["cmd"]) or (int(r["targets"][0], 16) if r["targets"] else int(r["wrapper"], 16))
        impl[r["cmd"]] = (a, int(r["wrapper"], 16))
    by_impl = {a: c for c, (a, _) in impl.items()}
    idx = list(csv.DictReader(open(ROOT / "firmware" / "INDEX-arm926.csv", encoding="utf-8")))
    starts = sorted(int(r["addr"], 16) for r in idx)

    ev = event_names()
    print(f"E: {len(ev)} кодов событий")

    log = collections.defaultdict(collections.Counter)
    exp = collections.defaultdict(collections.Counter)

    def visit(ins, tgt, regs, st):
        for r in ("r0", "r1", "r2", "r3"):
            s = cstr(regs[r]) if regs.get(r) else None
            m = re.match(r"\s*(CAM_\w+)\s*\(", s) if s else None
            prev = [x for x in st["bls"] if x != ERRSTR_FN]
            if m and prev and prev[-1] in by_impl:
                log[by_impl[prev[-1]]][m.group(1)] += 1
        if tgt in by_impl and st["expect"] in ev:
            exp[by_impl[tgt]][ev[st["expect"]]] += 1
            st["expect"] = None
        st["bls"].append(tgt)
    walk(starts, visit)

    # C: класс/подкод из декомпиляции ядра (обёртка -> реализация -> ядро, глубина 3)
    tree = ROOT / "firmware" / "auto-arm926" / "arm926"
    files = {p.name[:8]: p for p in tree.rglob("*.c")}
    call_re = re.compile(r"\b(?:FUN_|[A-Za-z0-9_]*_)?(c1[0-9a-f]{6})\(")
    cls_re, sub_re = re.compile(r"\+ 3\) = (0x[0-9a-f]+|\d+);"), re.compile(r"\+ 0xd\) = (0x[0-9a-f]+|\d+);")

    def core(a, d=0, seen=None):
        seen = seen if seen is not None else set()
        if a in seen or d > 3 or a not in files:
            return None
        seen.add(a)
        t = files[a].read_text(encoding="utf-8", errors="replace")
        t = t[t.find("{"):]
        c, s = cls_re.search(t), sub_re.search(t)
        if c and s:
            return int(c.group(1), 0), int(s.group(1), 0), int(a, 16)
        for m in call_re.finditer(t):
            r = core(m.group(1), d + 1, seen)
            if r:
                return r
        return None

    def norm(s):
        return re.sub(r"_ACCEPT$", "", s).replace("_", "").upper()

    out, bad = [], 0
    for cmd in range(0x73):
        name = CAM[cmd]
        a, w = impl[cmd]
        k = core(f"{a:08x}")
        sig = {}
        if log[cmd]:
            sig["L"] = log[cmd].most_common(1)[0][0]
        if exp[cmd]:
            sig["T"] = exp[cmd].most_common(1)[0][0]
        if k:
            base = CLASS_BASE.get(k[0])
            if base is not None:
                off = (k[1] - 2 if k[1] <= 0x16 else k[1] - 3) if k[0] == 1 else k[1] - 1
                sig["C"] = ev.get(base + off, f"cls{k[0]:#x}/sub{k[1]:#x}")
        want = norm(name)
        conflicts = [f"{s}={v}" for s, v in sig.items()
                     if (norm(v) if s != "L" else v.upper().replace("_", "")) != want]
        bad += bool(conflicts)
        ev_s = "S" if sig else "H"
        out.append({"cmd": cmd, "name": name, "impl": f"0x{a:08x}", "wrapper": f"0x{w:08x}",
                    "core": f"0x{k[2]:08x}" if k else None, "msg": f"{k[0]:#04x}/{k[1]:#04x}" if k else None,
                    "signals": sig, "conflicts": conflicts, "evidence": ev_s})
        print(f"{cmd:02x} {name:38s} {' '.join(f'{s}' for s in sig):6s} {'КОНФЛИКТ ' + str(conflicts) if conflicts else ''}")
    print(f"конфликтов: {bad}; без признаков: {sum(1 for o in out if not o['signals'])}")

    # symbols-arm926.json
    sp = ROOT / "symbols" / "symbols-arm926.json"
    j = json.loads(sp.read_text(encoding="utf-8"))
    j["symbols"] = {k: v for k, v in j["symbols"].items() if v.get("origin") != "cam-api"}
    add = {}
    for o in out:
        basis = "+".join(o["signals"]) or "порядок таблицы"
        add[int(o["impl"], 16)] = (o["name"], o["evidence"],
                                   f"IPCU сервис 2 cmd 0x{o['cmd']:02x}; признаки {basis} (build/cam-api.md)")
        if o["core"] and o["core"] != o["impl"]:
            add[int(o["core"], 16)] = (o["name"].replace("CAM_", "CamCore_", 1), o["evidence"],
                                       f"ядро cmd 0x{o['cmd']:02x}: сообщение стеку класс/подкод {o['msg']}")
    add.update(EXTRA)
    n = skipped = 0
    for a, (nm, e, note) in sorted(add.items()):
        k = f"0x{a:08x}"
        if k in j["symbols"]:
            skipped += 1
            continue
        j["symbols"][k] = {"name": nm, "kind": "func", "evidence": e, "origin": "cam-api", "note": note}
        n += 1
    sp.write_text(json.dumps(j, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"symbols-arm926.json: +{n} (cam-api), занято другими: {skipped}")

    # главный CPU: обёртки Arm926CamApi_Call(cmd,...) / Arm926Ipcu_Call(2,cmd,...)
    main_tree = ROOT / "firmware" / "auto"
    mcall = re.compile(r"\b(?:Arm926CamApi_Call\(|Arm926Ipcu_Call\(2,)\s*(0x[0-9a-f]+|\d+)\s*,")
    mod = {r["addr"]: r["module"] for r in csv.DictReader(open(ROOT / "firmware" / "INDEX.csv", encoding="utf-8"))}
    mp = ROOT / "symbols" / "symbols.json"
    mj = json.loads(mp.read_text(encoding="utf-8"))
    mj["symbols"] = {k: v for k, v in mj["symbols"].items() if v.get("origin") != "cam-api"}
    mn = 0
    callers = {}
    for p in main_tree.rglob("*.c"):
        if p.name.split("_", 1)[1].startswith("thunk_"):
            continue
        t = p.read_text(encoding="utf-8", errors="replace")
        cmds = {int(m.group(1), 0) for m in mcall.finditer(t[t.find("{"):])}
        if len(cmds) == 1 and "Arm926CamApi_Call(" not in t[:t.find("{")]:
            callers[p.name[:8]] = cmds.pop()
    for a, cmd in sorted(callers.items()):
        k = f"0x{a}"
        cur = mj["symbols"].get(k)
        if cur and not (cur.get("origin") == "manual" and cur["name"] == "Arm926CamApi_Cmd61Async"):
            continue
        if cmd >= 0x73:
            continue
        mj["symbols"][k] = {"name": "Arm926Cam_" + CAM[cmd].replace("CAM_", ""), "kind": "func",
                            "module": mod.get(a, "services/storage").replace("main/", ""),
                            "evidence": out[cmd]["evidence"], "origin": "cam-api",
                            "note": f"вызов ARM926 по IPCU: сервис 2 cmd 0x{cmd:02x} = {CAM[cmd]} (build/cam-api.md)"}
        mn += 1
    mj["count"] = len(mj["symbols"])
    mp.write_text(json.dumps(mj, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"symbols.json: +{mn} обёрток главного CPU (из {len(callers)} найденных)")

    (ROOT / "build" / "cam-api.json").write_text(
        json.dumps({"events": {f"0x{c:04x}": s for c, s in sorted(ev.items())}, "commands": out,
                    "main_wrappers": {f"0x{a}": c for a, c in sorted(callers.items())}},
                   ensure_ascii=False, indent=1), encoding="utf-8")
    inv = {c: a for a, c in callers.items()}
    md_ = ["# CAM_* — команды сервиса 2 IPCU (автогенерация tools/arm926/name_cam_api.py)", "",
           "Признаки: L — строка лога теста сразу после вызова; T — тест ждёт это событие;",
           "C — класс/подкод сообщения ядра совпадает с событием подтверждения. Без признаков — по",
           "порядку таблицы и смыслу кода (см. docs/ARM926-RU.md §8.2).", "",
           "| cmd | имя | реализация ARM926 | ядро (класс/подкод) | главный CPU | признаки |",
           "|---|---|---|---|---|---|"]
    for o in out:
        md_.append(f"| 0x{o['cmd']:02x} | `{o['name']}` | {o['impl']} | {o['core'] or '—'} {o['msg'] or ''} | "
                   f"{'0x' + inv[o['cmd']] if o['cmd'] in inv else '—'} | {' '.join(o['signals']) or '—'} |")
    md_ += ["", "## Коды событий (FUN_c1091508)", "", "| код | имя |", "|---|---|"]
    md_ += [f"| 0x{c:04x} | {s} |" for c, s in sorted(ev.items())]
    (ROOT / "build" / "cam-api.md").write_text("\n".join(md_) + "\n", encoding="utf-8")
    print("-> build/cam-api.md, build/cam-api.json")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
