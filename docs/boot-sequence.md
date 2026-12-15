# BOOT-SEQUENCE — the EG Z50 startup: tasks and interrupts

[Русская версия](boot-sequence.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\BOOT-SEQUENCE.md.

Tags (the tags of the original are given in Latin form): [S] — a fact from the image statics/decompiled code; [Q] — a fact executed or verified in QEMU on the real firmware core; [S/Q v10] — a static fact confirmed in QEMU (model v10); "runtime facts [S]/[Q]" — facts from statics and/or QEMU.
Collected data-driven from the image: the tk_cre_tsk/tk_sta_tsk sites with the nearest
entry literal [STATIC]; the tk_def_int registrations [STATIC]; runtime facts [STATIC]/[QEMU].

## Entry order

0. Hardware entry 0x10020000 (ARM): vector -> T-Kernel core -> start
   of the EG main task. The core is OUTSIDE EG (a separate image) — only its users are here.
1. Service registrar `0x102f8904` (the group selector `0x102f8a18`);
   group 2 = the table of PTP operations `0x11387fe0` [STATIC/QEMU v10].
2. Module inits create tasks/flags/interrupts (the tables below).

## Task creation/start (tk_cre_tsk / tk_sta_tsk)

| who | task entry | site (line) |
|---|---|---|
| FUN_1011005e (`0x1011005e`) | FUN_1011003c (`0x1011003c`) | :18 |
| thunk_1015c736_FUN_10172e32 (`0x1015c736`) | FUN_10172e14 (`0x10172e14`) | :20 |
| FUN_10172e32 (`0x10172e32`) | FUN_10172e14 (`0x10172e14`) | :19 |
| FUN_1018bf1c (`0x1018bf1c`) | FUN_1018befc (`0x1018befc`) | :19 |
| FUN_101ee9a0 (`0x101ee9a0`) | FUN_101ee980 (`0x101ee980`) | :18 |
| FUN_10208cda (`0x10208cda`) | FUN_10208c8a (`0x10208c8a`) | :17 |

## Interrupts (tk_def_int)

| INTID (candidate) | registrar | dispatcher |
|---|---|---|
| 0x31 | FUN_101bc096 (`0x101bc096`) | FUN_101bc090 (`0x101bc090`) |
| 0x32 | FUN_101bc096 (`0x101bc096`) | FUN_101bc08a (`0x101bc08a`) |
| 0x33 | FUN_101bc096 (`0x101bc096`) | FUN_101bc084 (`0x101bc084`) |
| 0x34 | FUN_101bc096 (`0x101bc096`) | FUN_101bc07e (`0x101bc07e`) |
| 0x35 | FUN_101bc096 (`0x101bc096`) | FUN_101bc078 (`0x101bc078`) |
| 0x36 | FUN_101bc096 (`0x101bc096`) | FUN_101bc072 (`0x101bc072`) |
| 0x37 | FUN_101bc096 (`0x101bc096`) | FUN_101bc06c (`0x101bc06c`) |
| 0x38 | FUN_101bc096 (`0x101bc096`) | FUN_101bc066 (`0x101bc066`) |
| 0x39 | FUN_101bc096 (`0x101bc096`) | FUN_101bc060 (`0x101bc060`) |
| 0x3a | FUN_101bc096 (`0x101bc096`) | FUN_101bc05a (`0x101bc05a`) |
| 0x3b | FUN_101bc096 (`0x101bc096`) | FUN_101bc054 (`0x101bc054`) |
| 0x3c | FUN_101bc096 (`0x101bc096`) | FUN_101bc04e (`0x101bc04e`) |
| 0x3d | FUN_101bc096 (`0x101bc096`) | FUN_101bc048 (`0x101bc048`) |
| 0x3e | FUN_101bc096 (`0x101bc096`) | FUN_101bc042 (`0x101bc042`) |
| 0x3f | FUN_101bc096 (`0x101bc096`) | FUN_101bc03c (`0x101bc03c`) |
| 0x40 | FUN_101bc096 (`0x101bc096`) | FUN_101bc036 (`0x101bc036`) |
| 0x56 | FUN_10117444 (`0x10117444`) | FUN_1011740a (`0x1011740a`) |
| 0x57 | FUN_10117444 (`0x10117444`) | FUN_101173e0 (`0x101173e0`) |
| 0x58 | FUN_10117444 (`0x10117444`) | FUN_101173cc (`0x101173cc`) |
| 0x59 | FUN_100d9314 (`0x100d9314`) | FUN_100d92fe (`0x100d92fe`) |
| 0x5a | FUN_100d9314 (`0x100d9314`) | FUN_100d92e4 (`0x100d92e4`) |
| 0x5b | FUN_100d9314 (`0x100d9314`) | FUN_100d92a2 (`0x100d92a2`) |
| 0x5c | FUN_100d9314 (`0x100d9314`) | FUN_100d928a (`0x100d928a`) |
| 0x5d | FUN_100d9314 (`0x100d9314`) | FUN_100d924c (`0x100d924c`) |
| 0x5e | FUN_10116ba4 (`0x10116ba4`) | FUN_10116b3e (`0x10116b3e`) |
| 0x5f | FUN_10116ba4 (`0x10116ba4`) | FUN_10116aec (`0x10116aec`) |
| 0x60 | FUN_10116ba4 (`0x10116ba4`) | FUN_10116a86 (`0x10116a86`) |
| 0x61 | FUN_10116ba4 (`0x10116ba4`) | FUN_10116a22 (`0x10116a22`) |
| 0x62 | FUN_10116ba4 (`0x10116ba4`) | FUN_101169c2 (`0x101169c2`) |
| 0x65 | FUN_1018c220 (`0x1018c220`) | FUN_1018c1c0 (`0x1018c1c0`) |
| 0x66 | FUN_1018c68e (`0x1018c68e`) | FUN_1018c5f8 (`0x1018c5f8`) |
| 0x67 | FUN_1008f3ba (`0x1008f3ba`) | FUN_1008f372 (`0x1008f372`) |
| 0x68 | FUN_1008f3ba (`0x1008f3ba`) | FUN_1008f330 (`0x1008f330`) |
| 0x69 | FUN_1018dfa8 (`0x1018dfa8`) | FUN_1018dd9e (`0x1018dd9e`) |
| 0x6a | FUN_1018d8f6 (`0x1018d8f6`) | FUN_1018d6f2 (`0x1018d6f2`) |
| 0x6e | FUN_102bed3c (`0x102bed3c`) | FUN_102bed12 (`0x102bed12`) |
| 0x6e | thunk_FUN_102bed3c (`0x102918f6`) | FUN_102bed12 (`0x102bed12`) |
| 0x72 | FUN_105285e6 (`0x105285e6`) | FUN_105285d4 (`0x105285d4`) |
| 0x73 | FUN_101149ba (`0x101149ba`) | FUN_10114978 (`0x10114978`) |
| 0x74 | FUN_101138ec (`0x101138ec`) | FUN_10113898 (`0x10113898`) |
| 0x76 | FUN_10055c56 (`0x10055c56`) | FUN_10055be8 (`0x10055be8`) |
| 0x78 | FUN_1021a288 (`0x1021a288`) | FUN_1021a25c (`0x1021a25c`) |
| 0x79 | FUN_10113cea (`0x10113cea`) | FUN_10113c80 (`0x10113c80`) |
| 0x7a | FUN_1008f726 (`0x1008f726`) | FUN_1008f6b8 (`0x1008f6b8`) |
| 0x7b | FUN_10110226 (`0x10110226`) | FUN_101101d8 (`0x101101d8`) |
| 0x7c | FUN_101141d0 (`0x101141d0`) | FUN_10114168 (`0x10114168`) |
| 0x7d | FUN_10057962 (`0x10057962`) | FUN_10057912 (`0x10057912`) |
| 0x7d | FUN_10057966 (`0x10057966`) | FUN_10057912 (`0x10057912`) |
| 0x7e | FUN_10057962 (`0x10057962`) | FUN_100578c0 (`0x100578c0`) |
| 0x7e | FUN_10057966 (`0x10057966`) | FUN_100578c0 (`0x100578c0`) |
| 0x7f | FUN_10056124 (`0x10056124`) | FUN_100560b4 (`0x100560b4`) |
| 0x80 | FUN_101bc5a2 (`0x101bc5a2`) | FUN_101bc468 (`0x101bc468`) |
| 0x84 | mod_init_def_int_0x2016 (`0x102690b8`) | int132_dispatcher_0x2016 (`0x10268fd2`) |
| 0x85 | mod_init_def_int_0x2016 (`0x102690b8`) | int133_dispatcher_0x2016 (`0x10268e78`) |
| 0x9e | FUN_1018e6f6 (`0x1018e6f6`) | FUN_1018e69c (`0x1018e69c`) |
| 0xa7 | FUN_100d7a3a (`0x100d7a3a`) | FUN_100d7a16 (`0x100d7a16`) |
| 0xa8 | FUN_100d7a3a (`0x100d7a3a`) | FUN_100d79f6 (`0x100d79f6`) |
| 0xa9 | FUN_1005bc20 (`0x1005bc20`) | FUN_1005bc1a (`0x1005bc1a`) |
| 0xaa | FUN_1005bc20 (`0x1005bc20`) | FUN_1005bc14 (`0x1005bc14`) |
| 0xab | FUN_1005bc20 (`0x1005bc20`) | FUN_1005bc0e (`0x1005bc0e`) |
| 0xba | FUN_10055594 (`0x10055594`) | FUN_1005558c (`0x1005558c`) |
| 0xbb | FUN_10055594 (`0x10055594`) | FUN_10055584 (`0x10055584`) |
| 0xbc | FUN_10055594 (`0x10055594`) | FUN_1005557c (`0x1005557c`) |
| 0xbd | FUN_10055594 (`0x10055594`) | FUN_10055574 (`0x10055574`) |
| 0xbe | FUN_10055594 (`0x10055594`) | FUN_1005556e (`0x1005556e`) |
| 0xbf | FUN_10055594 (`0x10055594`) | FUN_10055508 (`0x10055508`) |
| 0xda | FUN_1005b516 (`0x1005b516`) | FUN_1005b494 (`0x1005b494`) |
| 0xe3 | FUN_101bc096 (`0x101bc096`) | FUN_101bc030 (`0x101bc030`) |
| 0xe4 | FUN_101bc096 (`0x101bc096`) | FUN_101bc02a (`0x101bc02a`) |
| 0xe5 | FUN_100da1fc (`0x100da1fc`) | FUN_100da1ec (`0x100da1ec`) |
| 0xe6 | FUN_1026adfe (`0x1026adfe`) | FUN_1026acca (`0x1026acca`) |
| 0xe9 | FUN_1026adfe (`0x1026adfe`) | FUN_1026ab82 (`0x1026ab82`) |
| 0xec | FUN_10368f98 (`0x10368f98`) | FUN_10368e8a (`0x10368e8a`) |
| 0xf7 | FUN_101bc096 (`0x101bc096`) | FUN_101bc024 (`0x101bc024`) |
| 0xf8 | FUN_101bc096 (`0x101bc096`) | FUN_101bc01e (`0x101bc01e`) |
| 0xfa | FUN_10117ab6 (`0x10117ab6`) | FUN_10117aa8 (`0x10117aa8`) |

### Known INTIDs from the blueprint [QEMU]
87 (SDES mode-ack), 92 (SDES seq), 99 (RAW batches), 106 (encoder
completion), 132/133 (the 0x2016 block: dispatcher 0x10268fd2/0x10268e78,
ISR 0x10268efc -> nk_evf_set(0xc1d36c40) -> tk_set_flg).

## Service groups (registrar 0x102f8904)
The full group table requires tracing the selector 0x102f8a18;
group 2 = PTP operations `0x11387fe0` [STATIC/QEMU v10].
