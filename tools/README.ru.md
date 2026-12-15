# tools/ — скрипты конвейера реконструкции EG

[English version](README.md)

Скрипты сборки и проверки образов EG-RECON, QEMU-прогоны, именование функций ARM926 и
вспомогательные генераторы. Ни один скрипт не содержит стоковой прошивки Nikon: всё работает
с исходниками этого репозитория, с экспортом Ghidra из **вашей собственной** прошивки либо с
образами, собранными из этих исходников. Все запускаются как `python tools/<имя>.py` из корня
репозитория (для [`arm926/`](arm926/) — `python tools/arm926/<имя>.py`). Отчёты прогонов серии 2026-11
лежат в [../evidence/README.ru.md](../evidence/README.ru.md); модель QEMU `nikon-z50-display` —
в репозитории z50-qemu-emulator.

## Сборка образов

| Скрипт | Назначение | Зависимости (сверх stdlib) |
|---|---|---|
| [`build_image.py`](build_image.py) | собирает `build/EG-RECON.BIN` **только из исходников** ([`image/start.S`](../image/start.S) + [`image/selftest.c`](../image/selftest.c) + [`src/lib/mem.c`](../src/lib/mem.c)), дополняет `0xFF` до полного размера флеш-раздела EG (контракт загрузчика), пишет манифест | ARM GCC в PATH |
| [`build_kernel_image.py`](build_kernel_image.py) | собирает `EG-RECON-V2.BIN`: официальное ядро T-Kernel 2.0 + порт z50a15 + `image/{start_v2.S,selftest.c,kernel_main.c}`; `third_party/tkernel_2` в репозиторий не входит — источник подключается отдельно | ARM GCC; исходники T-Kernel 2.0 (не входят) |

## Верификация (Unicorn и QEMU)

| Скрипт | Назначение | Зависимости |
|---|---|---|
| [`verify_recon.py`](verify_recon.py) | верификация `EG-RECON.BIN` в Unicorn: `selftest` — самотесты через `recon_results`; `diff` — memcpy/memset против оригинала EG (62 fuzz-случая); `diff-funcs` — байт-точные диффы 5 чистых функций (2692 случая) | pip: `unicorn`; workspace-only: `paths`, `tools`; для `diff`/`diff-funcs` — стоковый образ в рабочей области (не входит) |
| [`qemu_recon_evidence.py`](qemu_recon_evidence.py) | загрузка `EG-RECON.BIN` в QEMU (`nikon-z50-display`, `-smp 2`) по GDB RSP, чтение `recon_results` на чекпоинте `0x1002084c` | workspace-only: `paths`, `rsp`; QEMU z50-qemu-emulator |
| [`qemu_kernel_evidence.py`](qemu_kernel_evidence.py) | то же для `EG-RECON-V2.BIN`: читает `recon_results` (19 самотестов) и `kernel_results` (магия `KRN1`, ОС-тесты ядра) | workspace-only: `paths`, `rsp`; QEMU |
| [`qemu_kernel_diag.py`](qemu_kernel_diag.py) | диагностический прогон v2: ловит точку останова, печатает состояние GIC/CPU/регистров | workspace-only: `paths`, `rsp` |
| [`qemu_kernel_step.py`](qemu_kernel_step.py) | ловит заданную точку и пошагово проходит от неё | workspace-only: `paths`, `rsp` |
| [`qemu_kernel_step2.py`](qemu_kernel_step2.py) | продолжение пошаговой диагностики окна между возвратом из svc и l_retsvc | workspace-only: `paths`, `rsp` |
| [`qemu_kernel_trace.py`](qemu_kernel_trace.py) | трассировка первого svc-окна v2 (точки call_entry / l_retsvc / fault zone) | workspace-only: `paths`, `rsp` |
| [`qemu_svc_journal.py`](qemu_svc_journal.py) | журнал системных вызовов ядра со **стокового** EG в QEMU (этап 5) | workspace-only: `paths`, `rsp`; стоковый образ (не входит) |
| [`qemu_svc_journal_v2.py`](qemu_svc_journal_v2.py) | журнал `svc#6` нашего v2-образа | workspace-only: `paths`, `rsp` |
| [`e04_island_probe.py`](e04_island_probe.py) | опыт E-04 (2026-11-09): только чтение — островки статических данных стока через gdbstub + аппаратные точки останова | workspace-only: `session_z50` |

## Именование ARM926 (`arm926/`)

| Скрипт | Назначение | Зависимости |
|---|---|---|
| [`extract_payloads.py`](arm926/extract_payloads.py) | груз, который ARM926 передаёт другим ядрам | stdlib |
| [`name_from_sources.py`](arm926/name_from_sources.py) | имена функций ARM926 по совпадениям строк с открытыми исходниками (`third_party/` — не входит) | stdlib |
| [`name_by_callgraph.py`](arm926/name_by_callgraph.py) | имена функций ARM926 по графу вызовов открытых исходников | stdlib |
| [`name_cam_api.py`](arm926/name_cam_api.py) | имена 115 команд `CAM_*` сервиса 2 IPCU (результат: [`../evidence/cam-api.md`](../evidence/cam-api.md)) | pip: `capstone`, `unicorn` |
| [`name_cam_main.py`](arm926/name_cam_main.py) | имена главного CPU над `Arm926Cam_*` | workspace-only: `paths` |

## Диагностика и патч-каркасы (для камеры — только чтение, кроме оговорённого)

| Скрипт | Назначение | Зависимости |
|---|---|---|
| [`annotate_writers.py`](annotate_writers.py) | «регистр = значение ← кто пишет»: привязка живых значений камеры к коду | workspace-only: `paths`, `tools` |
| [`p4_decode_null_records.py`](p4_decode_null_records.py) | декод null-записей (`0x0E900000`) в таблицах ресайзера П4 | workspace-only: `paths`, `tools` |
| [`p4_value_validator.py`](p4_value_validator.py) | value-уровневый валидатор П4 без камеры | workspace-only: `paths`, `tools` |
| [`patch_p4_playback.py`](patch_p4_playback.py) | патч-каркас П4 (playback-preview) для стоковой EG — инструмент пути «сток + патчи»; применяется только после камерной трассы | workspace-only: `paths`, `z30_extensions` |
| [`resizer_gen.py`](resizer_gen.py) | валидатор законов ресайзера + генератор записей T2 | workspace-only: `paths`, `tools` |
| [`test_snake_host.py`](test_snake_host.py) | проверка ядра «Змейки» хостовым gcc, без камеры (PPM-кадр) | workspace-only: `paths`, `tools` |
| [`msg_autoname.py`](msg_autoname.py) | авто-разметка каталога сообщений (489 сообщений) | stdlib |

## Генераторы порта ядра (для EG-RECON-V2)

| Скрипт | Назначение | Зависимости |
|---|---|---|
| [`gen_kernel_conf.py`](gen_kernel_conf.py) | конвертация SYSCONF/DEVCONF в C (замена perl-генератора T-Kernel) | stdlib |
| [`gen_tk_offsets.py`](gen_tk_offsets.py) | смещения TCB/CTXB для ассемблера ядра (`offset.h`) | stdlib |

## Спецификации TRON Forum

| Скрипт | Назначение | Зависимости |
|---|---|---|
| [`tron_fetch.py`](tron_fetch.py) | загрузка PDF спецификаций с tron.org: сначала живой сайт, затем Wayback Machine | stdlib; сеть |
| [`tron_fetch_retry.py`](tron_fetch_retry.py) | медленные последовательные повторы неудачных загрузок (уважает HTTP 429) | stdlib; сеть |
| [`tron_fetch_wayback.py`](tron_fetch_wayback.py) | доставка ещё отсутствующих спецификаций из Wayback Machine | stdlib; сеть |
| [`tron_pdf2txt.py`](tron_pdf2txt.py) | извлечение текста всех PDF из `<root>/pdf` и `<root>/pdf_extra` в `<root>/txt` + индекс; запуск: `python tools/tron_pdf2txt.py <root>` | pip: `pypdf` |

## Примечания

- **workspace-only (не входят в репозиторий):** модули `paths`, `tools`, `rsp`,
  `session_z50`, `z30_extensions` — вспомогательные модули рабочей области авторов.
  Скрипты, которым они нужны, перечислены в таблицах; в чистом клоне их придётся
  адаптировать или подложить свои аналоги.
- **Стоковый образ** нужен только скриптам диффов и журналов (`verify_recon.py diff`,
  `qemu_svc_journal.py`) — он берётся из вашей собственной копии прошивки и не входит
  в репозиторий.
- Ни один инструмент этого каталога не прошивает ничего на камеру: исполнение — только
  QEMU, Unicorn и хостовой gcc. Патч-каркасы (`patch_p4_playback.py`) — спецификации
  правок пути «сток + патчи», см. репозиторий z50-firmware-re.

## Первоисточники

workspace: [`firewere/tools`](https://github.com/n510z/z50-firmware-re/tree/main/z50-ghidra/scripts) — каталог скриптов исходного проекта, серия 2026-11-06…2026-11-10
workspace: [`emulator`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) — модель QEMU nikon-z50-display, к которой обращаются qemu_*-скрипты
