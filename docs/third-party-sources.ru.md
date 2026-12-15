# Открытые исходники, найденные в прошивке ARM926

[English version](third-party-sources.md)

> Архивный документ. Первоисточник: Z:\proshivka\firewere\third_party\README-ARM926-SOURCES.md, 2026-11-09.


Скачано 2026-11-09 для сверки дерева `firmware/auto-arm926` (docs/ARM926-RU.md §6),
как раньше `tkernel_2` для главного CPU. Код Nikon не содержит; используется только
как справка и для имён функций (`tools/arm926/name_from_sources.py`).

| Папка | Откуда | Проверка | Лицензия | Что в ARM926 |
|---|---|---|---|---|
| `iperf-2.0.2/` | Debian snapshot, `iperf_2.0.2.orig.tar.gz` (https://snapshot.debian.org/file/5cbda4199c2c6c9417d0d0d0cd840de3009fa36a) | SHA1 `5cbda4199c2c6c9417d0d0d0cd840de3009fa36a` = запись Debian `iperf 2.0.2-1` | University of Illinois / NCSA (`doc/ui_license.html`) | строка `iperf version 2.0.2 (03 May 2005) single threaded` 0xc12277c6; модули `test/iperf*`, `lib/getopt` (Nikon перевёл `src/*.cpp` на C: `src\Client.c`) |
| `wifi-test-suite-linux-dut/` | https://github.com/Wi-FiTestSuite/Wi-FiTestSuite-Linux-DUT, ветка master (zip) | SHA256 zip `1f710930311bb6094a1c189c1eaef4103c436be74379dd19566ba10857bbde24` | ISC (`LICENSE.txt`, © Wi-Fi Alliance) | `wts\11ac\dut\wfa_dut.c`, `lib\wfa_tg.c`, `wfa_sock.c`, `wfa_thr.c`, `wfa_tlv.c`, `wfa_wmmps.c`, `wfa_cs.c`, `wfa_dut_init.c`; модули `test/wfa_*` |

Версия Wi-Fi Test Suite в камере — сборка «WTS 11ac» (старее master); строки
совпадают не все, поэтому имена ставятся только при совпадении строк (см. отчёт
`build/arm926-source-match.json`).
