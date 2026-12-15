#!/usr/bin/env python3
"""name_cam_main.py — имена главного CPU над Arm926Cam_* (docs/ARM926-RU.md §8.3).

Слои (по текущему дереву firmware/auto, не по устаревшему build/callgraph.json):
  1. Arm926Cam_<X>     0x1030bf..0x1030cc  — Arm926CamApi_Call(cmd) (name_cam_api.py);
  2. Arm926CamReq_<X>  0x102fa344..0x102fb018 (boot) — запрос с ожиданием подтверждения:
     Arm926CamReq_Begin(ctx, <код CAM_*_ACCEPT>) → Arm926Cam_<X> → Arm926CamReq_End(рез.).
     Имя проверяется: код подтверждения обязан совпасть с командой (иначе ошибка).
     Переходники получают имя thunk_<addr>_Arm926Cam_<X> в import_ghidra.py (по имени цели);
  3. Wdc*  (0x102e3…0x102ec, исходники WdcBleCtrl.c / WdcBtcCtrl.c / WdcCtrl.c по строкам
     в коде) — управление BT/BLE/Wi-Fi: подписки на события Arm926Cam_SubscribeEvent(код, fn)
     [S по кодам событий] и вызывающие запросов [H — по набору команд, таблица ROLE].
Пишет symbols/symbols.json (origin cam-main; ручные/rtti не трогает, кроме REPLACE_RTTI).
Запуск: python tools/arm926/name_cam_main.py
"""
import csv
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BEGIN, END, SUBSCRIBE = "102fb05e", "102fb056", "102fa2ca"
HELPERS = {
    BEGIN: ("Arm926CamReq_Begin", "S", "мьютекс 0xc1d89264 + ожидаемое подтверждение (ctx, код CAM_*_ACCEPT)"),
    END: ("Arm926CamReq_End", "S", "результат != 2 (не принято) → сброс ожидания 0xffff и мьютекса"),
    SUBSCRIBE: ("Arm926Cam_SubscribeEvent", "S", "(код события CAM_*, обработчик); коды = таблица событий ARM926"),
}
# второй уровень: адрес -> (имя, доказ., пояснение). Префикс по ближайшей строке-исходнику.
ROLE = {
    "102e3bcc": ("WdcBle_StopAdvertising", "H", "LeStopAdvertising (+ GattsDisconnect через 0x102e4d5a)"),
    "102e3d9e": ("WdcBle_StartAdvertising", "H", "LeSetRandomAddress, LeGetAdvertTxPower, LeSetAdvertData, LeSetScanRspData, LeSetAdvertParms, LeStartAdvertising"),
    "102e4016": ("WdcBle_RegisterGattService", "H", "GattsRegister, GattsInitService, GattsAddCharacteristic, GattsSetDeviceInfoService"),
    "102e4954": ("WdcBle_SubscribeEvents", "S", "подписка на LE_ADVERT_*, GATT_CONNECT/DISCONNECT, GATTS_*; WdcBleCtrl.c"),
    "102e4b24": ("WdcBle_UnregisterGattService", "H", "GattsUnregister"),
    "102e4d5a": ("WdcBle_GattsDisconnect", "H", "GattsDisconnect"),
    "102e4df8": ("WdcBle_IndicateCharacteristic", "H", "GattsIndicateCharacteristic"),
    "102e4e86": ("WdcBle_NotifyCharacteristic", "H", "GattsNotifyCharacteristic"),
    "102e5736": ("WdcBtc_RespondSppRequest", "H", "ExtractAddr + SppRespond"),
    "102e5aa6": ("WdcBtc_SppWrite", "H", "SppWrite"),
    "102e5b34": ("WdcBtc_SppRead", "H", "SppRead"),
    "102e6b5e": ("WdcBtc_SubscribeEvents", "S", "подписка на ACCESS/PAIRING/DDB/SPP_*/IAP_*; WdcBtcCtrl.c"),
    "102e6c26": ("WdcBtc_DeletePairing", "H", "DeleteDDB"),
    "102e6c64": ("WdcBtc_EnumPairings", "H", "EnumDDB"),
    "102e6f5c": ("WdcBtc_SubscribeIapEvents", "S", "подписка на IAP_OPEN/IAP_CLOSE"),
    "102e6fcc": ("WdcBtc_iAPWrite", "H", "Arm926Cam_iAPWrite"),
    "102ea2a0": ("WdcWifi_SubscribeEvents", "S", "подписка на WIFI_*, DHCPC_*, WPS_ENL_*"),
    "102eaa92": ("WdcWifi_SubscribeLinkEvents", "S", "подписка на WIFI_CONNECTED/DISCONNECTED/ASSOC/DISASSOC/AUTHORIZED"),
    "102eab7c": ("WdcWifi_StartLink", "H", "WifiSoftApStart или WifiConnect + подписка на события связи"),
    "102eb27c": ("WdcWifi_WpsEnrolleeStart", "H", "WpsEnlStart + WIFI_CONNECT_FINISHED"),
    "102ec098": ("Wdc_BtPowerOff", "H", "Deinit + LeDeinit"),
    "102ec4ee": ("Wdc_WifiPowerOff", "H", "WifiDeinit"),
    "102ec6a0": ("Wdc_WifiPowerOn", "H", "WifiSetCountryCode + WifiInit, 3 попытки"),
    "102ec786": ("Wdc_BtPowerOn", "H", "Init → SetLocalName → LeInit"),
    "102e6e58": ("WdcBtc_SavePairingDb", "H", "GetDDBPtr → запись 0x2707 (FUN_10172792); WdcBtcCtrl.c"),
    # созданы прогоном Гидры 3c по symbols/main-extra-entries.txt (cam_missing_entries.py)
    "102e5928": ("WdcBtc_SubscribeIapOpenClose", "S", "подписка на IAP_OPEN 0x6110 / IAP_CLOSE 0x6111"),
    "102e5e56": ("WdcBtc_SetAccessMode", "H", "SetAccessMode"),
    "102e5f48": ("WdcBtc_CloseIapSession", "H", "iAPClose + SetAccessMode"),
    "102e708c": ("WdcBtc_SppOpen", "H", "SppOpen"),
    "102eaa00": ("WdcWifi_SubscribeConnected", "S", "подписка на WIFI_CONNECTED 0x9000"),
    "102eaa36": ("WdcWifi_SubscribeDisconnected", "S", "подписка на WIFI_DISCONNECTED 0x9001"),
    "102eb224": ("WdcWifi_SubscribeDisconnected2", "S", "подписка на WIFI_DISCONNECTED 0x9001 (второе место)"),
    "102eadbc": ("WdcWifi_Reconnect", "H", "WifiSoftApStop, WifiDisconnect, WifiConnect"),
    "102eaf3c": ("WdcWifi_Scan", "H", "WifiScan"),
    "102eb15a": ("WdcWifi_NetifUp", "H", "WifiNetifUp"),
    "102eb320": ("WdcWifi_WpsEnrolleeCancel", "H", "WpsEnlCancel"),
    "102eb436": ("WdcWifi_GetStatus", "H", "WifiGetStatus"),
    "102eb48e": ("WdcWifi_GetMac", "H", "WifiGetMac"),
    "102eb53e": ("WdcWifi_WpsEnrolleeInit", "H", "WpsEnlInit"),
    "102eb618": ("WdcWifi_WpsEnrolleeDeinit", "H", "WpsEnlDeinit"),
}
REPLACE_RTTI = {"102e4954", "102e6e58"}   # имена по файлу (origin rtti) → по роли; файл — в note


_EG = None


def movw_r1_before(addr: int):
    """imm16 из `movw r1, #imm` в 4–6 байтах перед addr (Thumb-2 T3), иначе None."""
    global _EG
    if _EG is None:
        sys.path.insert(0, str(ROOT / "tools"))
        from paths import STOCK_BIN
        _EG = Path(STOCK_BIN).read_bytes()
    for back in (4, 6):
        o = addr - back - 0x10020000
        h1, h2 = struct.unpack_from("<HH", _EG, o)
        if (h1 & 0xfbf0) == 0xf240 and (h2 & 0x8f00) == 0x0100:
            return ((h1 & 0xf) << 12) | (((h1 >> 10) & 1) << 11) | (((h2 >> 12) & 7) << 8) | (h2 & 0xff)
    return None


def main() -> int:
    rows = list(csv.DictReader(open(ROOT / "firmware" / "INDEX.csv", encoding="utf-8")))
    by = {r["addr"]: r for r in rows}
    cam = json.loads((ROOT / "build" / "cam-api.json").read_text(encoding="utf-8"))
    ev = cam["events"]
    wrappers = {r["addr"]: r["name"] for r in rows if r["name"].startswith("Arm926Cam_")}
    want = {}   # addr -> (name, ev, note)
    bad = 0
    call_re = re.compile(r"\b(Arm926Cam_\w+)\(")
    # повторный запуск: дерево уже с именами (Arm926CamReq_*, Arm926CamReq_Begin)
    begin_re = re.compile(rf"\b(?:FUN_{BEGIN}|Arm926CamReq_Begin)\([^,]+,\s*(0x[0-9a-f]+)\)")
    for r in rows:
        # cam_missing_* — функции, созданные по symbols/main-extra-entries.txt (прогон 3c)
        if r["module"] != "boot" or not r["name"].startswith(("FUN_102f", "Arm926CamReq_", "cam_missing_")):
            continue
        t = (ROOT / r["file"]).read_text(encoding="utf-8", errors="replace")
        b = t[t.find("{"):]
        calls = set(call_re.findall(b))
        m = begin_re.search(b)
        code = int(m.group(1), 16) if m else None
        if code is None and re.search(rf"\b(?:FUN_{BEGIN}|Arm926CamReq_Begin)\(", b):
            # вход Гидры смещён на push (прогон 3c): код — в `movw r1, #код` перед входом
            code = movw_r1_before(int(r["addr"], 16))
        if len(calls) != 1 or code is None:
            continue
        w = calls.pop()
        x = w[len("Arm926Cam_"):]
        acc = ev.get("0x%04x" % code, "?")
        ok = acc.replace("_ACCEPT", "").replace("_", "").upper() == ("CAM" + x).upper()
        if not ok:
            print(f"КОНФЛИКТ {r['addr']}: {w} ждёт {acc}")
            bad += 1
            continue
        want[r["addr"]] = (f"Arm926CamReq_{x}", "S", f"запрос с ожиданием {acc} (0x{code:04x}) → {w}"
                           + ("" if m else "; вход Гидры смещён на push, код — movw перед ним"))
    # переходники к обёрткам: имя thunk_<адрес>_Arm926Cam_<X> даёт import_ghidra.py по
    # имени цели (8 шт.: iAP, GetDDBPtr) — здесь только отчёт
    thunks = [r["name"] for r in rows if re.match(r"thunk_[0-9a-f]{8}_(?:FUN_1030c|Arm926Cam_)", r["name"])]
    want.update(HELPERS)
    want.update(ROLE)
    mp = ROOT / "symbols" / "symbols.json"
    j = json.loads(mp.read_text(encoding="utf-8"))
    j["symbols"] = {k: v for k, v in j["symbols"].items() if v.get("origin") != "cam-main"}
    n = skip = 0
    for a, (nm, e, note) in sorted(want.items()):
        k = f"0x{a}"
        cur = j["symbols"].get(k)
        if cur and not (cur.get("origin") == "rtti" and a in REPLACE_RTTI):
            skip += 1
            continue
        if cur:
            note += f"; было {cur['name']} (rtti)"
        j["symbols"][k] = {"name": nm, "kind": "func", "module": by.get(a, {}).get("module", "boot"),
                           "evidence": e, "origin": "cam-main", "note": note + " (docs/ARM926-RU.md §8.3)"}
        n += 1
    j["count"] = len(j["symbols"])
    mp.write_text(json.dumps(j, ensure_ascii=False, indent=1), encoding="utf-8")
    req = sum(1 for v in want.values() if v[0].startswith("Arm926CamReq_") and v[0] not in ("Arm926CamReq_Begin", "Arm926CamReq_End"))
    print(f"запросов {req}, Wdc {len(ROLE)}; записано {n}, занято {skip}, конфликтов {bad}; "
          f"symbols.json {j['count']}; переходники к обёрткам: {', '.join(thunks)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
