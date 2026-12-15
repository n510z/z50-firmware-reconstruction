#!/usr/bin/env python3
# e04_island_probe.py — опыт E-04 (2026-11-09), только чтение, QEMU + gdbstub.
# Запуск (PATH с MSYS_BIN для DLL QEMU, PYTHONPATH с python-libs для rsp):
#   python tools/e04_island_probe.py <EMU> build/e04-report.json 20 [addr,addr,...]
# Результат и выводы: docs/TYPING-B1-RU.md §4d, docs/EMU-EXPERIMENTS-RU.md §2.5.
# E-04: С‡С‚Рѕ РІРѕ РІСЂРµРјСЏ СЂР°Р±РѕС‚С‹ Р»РµР¶РёС‚ РІ 0x119x-0x11ax (РІС‹Р·РѕРІС‹ РёР· 0x11bx "РІ РґР°РЅРЅС‹Рµ").
# РўРѕР»СЊРєРѕ С‡С‚РµРЅРёРµ: gdbstub (С‚СЂР°РЅСЃР»СЏС†РёСЏ РїРѕ Р¶РёРІС‹Рј С‚Р°Р±Р»РёС†Р°Рј СЃС‚СЂР°РЅРёС†) + Р°РїРїР°СЂР°С‚РЅС‹Рµ С‚РѕС‡РєРё РѕСЃС‚Р°РЅРѕРІР°.
import json
import socket
import sys
import time
from pathlib import Path

EMU = Path(sys.argv[1])
OUT = Path(sys.argv[2])
sys.path.insert(0, str(EMU / 'emulator'))
from session_z50 import Session  # noqa: E402

BASE = 0x10020000
IMG = (EMU / 'firmware/extracted/z50-eg-stock.bin').read_bytes()
REGION = (0x11960000, 0x11c00000)
# С†РµР»Рё В«РІ РґР°РЅРЅС‹РµВ» Рё РЅРµСЃРєРѕР»СЊРєРѕ РјРµСЃС‚ BL РёР· РјРѕРґСѓР»СЏ 0x11bx
TARGETS = ([int(x, 16) for x in sys.argv[4].split(',')] if len(sys.argv) > 4 else
           [0x11974700, 0x119746b4, 0x11975578, 0x119840c4, 0x119f9394])
PROBE_ADDRS = [(0x11974700, 0x80), (0x119746b4, 0x40), (0x119f9380, 0x20), (0x119840c4, 0x10)]


def dump(remote, lo, hi, chunk=0x400):
    out, bad = bytearray(), []
    for a in range(lo, hi, chunk):
        try:
            out += remote.memory(a, chunk)
        except Exception as e:  # unmapped -> РѕС‚РјРµС‚РёС‚СЊ
            bad.append(hex(a))
            out += b'\0' * chunk
    return bytes(out), bad


def diff_runs(mem, lo):
    img = IMG[lo - BASE: lo - BASE + len(mem)]
    runs, i, n = [], 0, len(mem)
    while i < n:
        if mem[i] != img[i]:
            j = i
            while j < n and mem[j] != img[j]:
                j += 1
            runs.append((hex(lo + i), j - i))
            i = j
        else:
            i += 1
    return runs


def main():
    rep = dict(experiment='E-04', method='QEMU gdbstub virtual read + hw breakpoints, stock C2.60')
    s = Session('e04-probe', image='stock', sd_image=EMU / 'emulator/.local/sd-lab.img')
    try:
        s.run_to(0x100531bc)
        rep['checkpoint'] = '0x100531bc reached'
        mem0, bad0 = dump(s.remote, *REGION)
        rep['at_checkpoint'] = dict(unmapped_chunks=bad0, diff_runs=diff_runs(mem0, REGION[0])[:50],
                                    diff_bytes=sum(n for _, n in diff_runs(mem0, REGION[0])))
        rep['probe_bytes'] = {hex(a): dict(runtime=s.remote.memory(a, n).hex(),
                                           image=IMG[a - BASE:a - BASE + n].hex()) for a, n in PROBE_ADDRS}
        # С‚РѕС‡РєРё РѕСЃС‚Р°РЅРѕРІР° РЅР° С†РµР»Рё: РёСЃРїРѕР»РЅСЏСЋС‚СЃСЏ Р»Рё, Рё РѕС‚РєСѓРґР° (lr)
        hits = []
        for t in TARGETS:
            rep.setdefault('bp_set', {})[hex(t)] = s.remote.command(f'Z1,{t:x},2')
        deadline = time.monotonic() + float(sys.argv[3] if len(sys.argv) > 3 else 20)
        while time.monotonic() < deadline and len(hits) < 20:
            s.remote.send('c')
            s.remote.sock.settimeout(max(.05, deadline - time.monotonic()))
            try:
                pkt = s.remote.receive()
            except socket.timeout:
                s.remote.sock.sendall(b'\x03')
                s.remote.sock.settimeout(5)
                s.remote.receive()
                break
            if 'thread:' in pkt:
                s.remote.command('Hg' + pkt.split('thread:')[1].split(';')[0])
            r = s.remote.registers()
            pc = int(r['r15'], 16)
            if pc in TARGETS:
                hits.append(dict(pc=hex(pc), lr=r['r14'], r0=r['r0'], r1=r['r1'], cpsr=r.get('cpsr')))
                s.remote.command(f'z1,{pc:x},2')   # РѕРґРёРЅ СЂР°Р· РЅР° С†РµР»СЊ
            elif not pkt.startswith('T02'):
                hits.append(dict(stop=pkt[:40]))
                break
        rep['target_hits'] = hits
        mem1, bad1 = dump(s.remote, *REGION)
        rep['after_run'] = dict(unmapped_chunks=bad1, diff_bytes=sum(n for _, n in diff_runs(mem1, REGION[0])),
                                changed_vs_checkpoint=sum(1 for x, y in zip(mem0, mem1) if x != y))
        rep['outcome'] = 'completed'
    except Exception as e:
        rep['outcome'] = 'emulation_error'
        rep['error'] = repr(e)[:300]
    finally:
        s.close()
    OUT.write_text(json.dumps(rep, indent=1), encoding='utf-8')
    print(json.dumps(rep, indent=1)[:4000])


if __name__ == '__main__':
    main()

