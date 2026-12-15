# Open-source sources found in the ARM926 firmware

[Русская версия](third-party-sources.ru.md)

> Archival document. Original: Z:\proshivka\firewere\third_party\README-ARM926-SOURCES.md, 2026-11-09.


Downloaded 2026-11-09 for cross-checking the tree `firmware/auto-arm926`
(docs/ARM926-RU.md §6), like `tkernel_2` earlier for the main CPU. It contains
no Nikon code; it is used only as a reference and for function names
(`tools/arm926/name_from_sources.py`).

| Folder | From where | Verification | License | What is in the ARM926 |
|---|---|---|---|---|
| `iperf-2.0.2/` | a Debian snapshot, `iperf_2.0.2.orig.tar.gz` (https://snapshot.debian.org/file/5cbda4199c2c6c9417d0d0d0cd840de3009fa36a) | SHA1 `5cbda4199c2c6c9417d0d0d0cd840de3009fa36a` = the Debian record of `iperf 2.0.2-1` | University of Illinois / NCSA (`doc/ui_license.html`) | the string `iperf version 2.0.2 (03 May 2005) single threaded` 0xc12277c6; the modules `test/iperf*`, `lib/getopt` (Nikon translated `src/*.cpp` to C: `src\Client.c`) |
| `wifi-test-suite-linux-dut/` | https://github.com/Wi-FiTestSuite/Wi-FiTestSuite-Linux-DUT, the master branch (zip) | SHA256 of the zip `1f710930311bb6094a1c189c1eaef4103c436be74379dd19566ba10857bbde24` | ISC (`LICENSE.txt`, © Wi-Fi Alliance) | `wts\11ac\dut\wfa_dut.c`, `lib\wfa_tg.c`, `wfa_sock.c`, `wfa_thr.c`, `wfa_tlv.c`, `wfa_wmmps.c`, `wfa_cs.c`, `wfa_dut_init.c`; the modules `test/wfa_*` |

The Wi-Fi Test Suite version in the camera is a build of "WTS 11ac" (older
than master); not all the strings match, so names are assigned only when the
strings match (see the report `build/arm926-source-match.json`).
