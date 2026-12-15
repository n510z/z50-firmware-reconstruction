# evidence/ — отчёты верификации

[English version](README.md)

Замороженные отчёты прогонов серии 2026-11: манифесты образов EG-RECON, верификация в Unicorn
и QEMU, компиляционные проверки дерева декомпилата, карты ARM926 и сырые трассы. Ничто здесь
не исполнялось на физической камере; отчёты кладутся в репозиторий как есть — вместе с
неудачными прогонами (это тоже часть доказательства). Итоговые числа продублированы в
корневом README; карта кода — [../docs/code-map.ru.md](../docs/code-map.ru.md).

## Манифесты образов

| Файл | Что доказывает | Ключевые числа | Метка |
|---|---|---|---|
| [`EG-RECON-manifest.json`](EG-RECON-manifest.json) | состав и происхождение `EG-RECON.BIN` — собран только из исходников, байты стока не использованы | код 3 440 Б; размер 31 404 090 Б (заполнение `0xFF` до раздела EG — контракт загрузчика); SHA-256 `14c370c6…`; вход `0x10020000`; таблица символов; GCC 15.2.1 | [STATIC] |
| [`EG-RECON-V2-manifest.json`](EG-RECON-V2-manifest.json) | состав и происхождение `EG-RECON-V2.BIN` — ядро T-Kernel 2.0 из исходников + наш main | код 85 104 Б; тот же дополненный размер 31 404 090 Б; SHA-256 `33d9905f…`; символы `t_kernel_main`, `kernel_results`, `recon_checkpoint` и др. | [STATIC] |

## Верификация в Unicorn

| Файл | Что доказывает | Ключевые числа | Метка |
|---|---|---|---|
| [`recon-verify-selftest.json`](recon-verify-selftest.json) | код, собранный из восстановленных исходников, исполняется и проходит самотесты контрактов | 19/19 тестов; чекпоинт `0x1002084c` достигнут; вердикт PASS | [UNI] |
| [`recon-verify-diff.json`](recon-verify-diff.json) | `memcpy`/`memset` реконструкции байт-в-байт эквивалентны функциям оригинального EG | 62/62 fuzz-случаев (31+31); 0 расхождений; PASS | [UNI] |
| [`recon-verify-diff-funcs.json`](recon-verify-diff-funcs.json) | 5 чистых функций эквивалентны оригиналам EG | 2692/2692 случая: `imp_tiles_compute` 64, `stage_dims_prepare` 288, `sensor_request_type_build` 2160, `resizer_stage_t1_select` 90, `resizer_stage_t2_select` 90; PASS | [UNI] |

## Прогоны QEMU

| Файл | Что доказывает | Ключевые числа | Метка |
|---|---|---|---|
| [`qemu-evidence/qemu-recon.json`](qemu-evidence/qemu-recon.json) | `EG-RECON.BIN` загружается и исполняется моделью `nikon-z50-display` | чекпоинт `0x1002084c`; 19/19; 0,875 с; команда: `-M nikon-z50-display -smp 2` | [QEMU] |
| [`qemu-evidence/qemu-kernel.json`](qemu-evidence/qemu-kernel.json) | `EG-RECON-V2.BIN`: самотесты + штатное ядро T-Kernel 2.0 создаёт и диспетчеризует задачи | самотесты 19/19 (magic `RECO`, `0x5245434f`) + ОС-тесты 13/13 (magic `KRN1`); чекпоинт `0x10033c74`; 1,391 с | [QEMU] |
| [`qemu-evidence/diag.json`](qemu-evidence/diag.json) | ранний диагностический прогон v2 (до доводки): останов вне чекпоинта | `OTHER_STOP 0x100321d0` | [QEMU] |
| [`svc-journal-v2.json`](svc-journal-v2.json) | журнал `svc#6` v2-образа: штатные вызовы ядра из нашего кода | 12 обёрток / 12 попаданий: `tk_get_tid`×2, `tk_cre_flg`, `tk_cre_tsk`, `tk_sta_tsk`, `tk_wai_flg`, `tk_set_flg`, `tk_get_tim`×2, `tk_dly_tsk`, `tk_ext_tsk`, `tk_ref_tsk` | [QEMU] |
| `qemu-evidence/*.log` (`devices`, `kernel-boot`, `diag-boot`, `w2`, `w3`, `svc-journal-*`, `dbg`, `exec-trace`) | сырые журналы прогонов: каждый печатает SHA-256 загруженного образа; [`dbg.log`](qemu-evidence/dbg.log) — состояние GIC/CPU на немоделированной записи, [`exec-trace.log`](qemu-evidence/exec-trace.log) — трасса блоков инструкции | образы с SHA-256 `14c370c6…` (v1), `33d9905f…` (v2) и ранних сборок | [QEMU] |
| [`qemu-trace/trace.json`](qemu-trace/trace.json) | трасса svc-окна ядра v2 по точкам call_entry `0x10031df4` / l_retsvc `0x10031ec8` / fault zone `0x10031ed4` | 12 событий до тайм-аута (вердикт честный: TIMEOUT) | [QEMU] |
| [`qemu-trace/step-trace.txt`](qemu-trace/step-trace.txt), [`step-trace.log`](qemu-trace/step-trace.log), [`step2.txt`](qemu-trace/step2.txt), [`step2.log`](qemu-trace/step2.log), [`trace-boot.log`](qemu-trace/trace-boot.log) | пошаговые трассы (дампы регистров вокруг l_retsvc `0x10031e84` и bp `0x10031e84`) | фикс lr-контракта обёрток от 2026-11-08 | [QEMU] |
| [`e04-report-targets.json`](e04-report-targets.json), [`e04-report-island.json`](e04-report-island.json) | опыт E-04 (2026-11-09): островки статических данных стока — байты времени исполнения совпадают с образом, изменения после прогона — 0 | чекпоинт `0x100531bc` достигнут; 4–6 проб/точек; `diff_bytes: 0` | [QEMU] |

## Компиляционные проверки дерева декомпилата

| Файл | Что доказывает | Ключевые числа | Метка |
|---|---|---|---|
| [`cc-perfile.summary.json`](cc-perfile.summary.json) | всё дерево декомпилата главного CPU компилируется gcc «как есть» | 51 615/51 615 файлов, 100,0 % | [STATIC] |
| [`cc-perfile.json`](cc-perfile.json) | детализация ошибок главного CPU | пусто (ошибок нет — файл 2 Б) | [STATIC] |
| [`cc-perfile-arm926.summary.json`](cc-perfile-arm926.summary.json) | дерево ARM926 компилируется | 6338/6359, 99,67 %; 6 классов остаточных ошибок | [STATIC] |
| [`cc-perfile-arm926.json`](cc-perfile-arm926.json) | перечень файлов ARM926 с ошибками | 21 файл (SdDriver и др.) | [STATIC] |
| [`cc-error-audit.json`](cc-error-audit.json) | аудит остаточных ошибок типизированной выборки главного CPU | ok 474 / bad 26; основные классы: undeclared (9) | [STATIC] |
| [`cc-error-audit.run2.json`](cc-error-audit.run2.json) | повтор аудита после правок | ok 463 / bad 37 | [STATIC] |
| [`cc-error-audit-arm926.json`](cc-error-audit-arm926.json) | аудит ошибок дерева ARM926 | ok 5709 / bad 650; 21 класс; топ: expected expression 219, undeclared 221 | [STATIC] |
| [`cccheck_typed.log`](cccheck_typed.log) | ранняя типизированная выборка (до правки прототипов) | 400 файлов: ok 120 (30,0 %) — точка отсчёта прогресса | [STATIC] |
| [`ccstr-full.log`](ccstr-full.log), [`diff-funcs-run.log`](diff-funcs-run.log), [`verify-stages12.log`](verify-stages12.log) | сырые журналы соответствующих прогонов | — | [STATIC] |
| [`verify.log`](verify.log) | неудачный запуск `make` в MSYS (`make: command not found`) — причина появления [`verify.cmd`](../verify.cmd) | 2 строки | [STATIC] |

## Экспорт Ghidra (сырьё конвейера)

| Файл | Что доказывает | Ключевые числа | Метка |
|---|---|---|---|
| [`import-typed-final.log`](import-typed-final.log) | итог типизированного импорта: покрытие экспорта | 47 065 функций записано, 125 модулей, missing src: 0 | [STATIC] |
| [`reexport-final.log`](reexport-final.log), [`reexport-resume.log`](reexport-resume.log), [`reexport-resume2.log`](reexport-resume2.log), [`reexport-sigs.log`](reexport-sigs.log) | реэкспорт с сигнатурами; seed типов | type_seed 2772 записи (2692 func, 80 data/reg), 57 сигнатур `tk_*`, 6 структур | [STATIC] |
| [`varargs.tsv`](varargs.tsv) | кандидаты в variadic-функции (spill r1–r3) | 29 записей | [STATIC] |

## Карты ARM926

| Файл | Что доказывает | Ключевые числа | Метка |
|---|---|---|---|
| [`cam-api.json`](cam-api.json), [`cam-api.md`](cam-api.md) | имена 115 команд `CAM_*` сервиса 2 IPCU (Bluetooth-стек ARM926) для стока; автогенерация [`tools/arm926/name_cam_api.py`](../tools/arm926/name_cam_api.py) | 115 команд + 190 событий; признаки L/T/C по строкам логов теста | [STATIC] |
| [`ipcu-map.json`](ipcu-map.json), [`ipcu-map.md`](ipcu-map.md) | карта сервисов IPCU между главным CPU и ARM926 (вызовы, обработчики, обёртки) | 150 командных обёрток ARM926; автогенерация `tools/arm926/ipcu_map.py` | [STATIC] |
| [`arm926-source-match.json`](arm926-source-match.json) | имена функций ARM926 по совпадению строк с открытыми исходниками (iperf 2.0.2, WFA DUT) | 30+ совпадений; каждая запись несёт свой класс доказательности | [STATIC] |
| [`arm926-callgraph-match.json`](arm926-callgraph-match.json) | имена по графу вызовов открытых исходников | 6 функций wfa_dut | [STATIC] |
| [`task-atlas-raw.json`](task-atlas-raw.json) | сырой атлас задач стока: входы, создатели, имена задач | задачи бута: AM926EF, PTPIP, PTPPOS, PTPSIC и др. | [STATIC] |
| [`arm_entries.txt`](arm_entries.txt) | точки входа ARM-режима стока | 196 адресов | [STATIC] |
| [`thumb_svc_entries.txt`](thumb_svc_entries.txt) | точки входа svc в Thumb | 33 адреса | [STATIC] |

## Примечания

- Метки в таблицах — общие метки коллекции (легенда — в корневом
  [README](../README.ru.md)); записи JSON могут нести собственные локальные слова
  (`evidence: "S"`, `"H"` — статика / гипотеза авторов карты).
- Сырые журналы — это логи рабочей области авторов (в том числе с локальными путями
  машины сборки); они сохранены без правок как первичные свидетельства прогонов.
- Отчёты `diag.json`, `trace.json` (TIMEOUT), `verify.log` и ранние журналы —
  намеренно не удалены: отрицательные результаты тоже входят в доказательную базу.

## Первоисточники

workspace: Z:\proshivka\firewere\build (только локально) — JSON-отчёты верификации и манифесты, серия 2026-11-07…2026-11-12
workspace: [`emulator`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) — прогоны QEMU nikon-z50-display (qemu-evidence/, qemu-trace/)
