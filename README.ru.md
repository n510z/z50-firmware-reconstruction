# z50-firmware-reconstruction — читаемая реконструкция модуля EG прошивки Nikon Z50

<!-- quick-start -->
## Проверка EG-RECON · Test EG-RECON

| Русский | English |
|---|---|
| Установите Python 3.12 и Arm GNU Toolchain. Добавьте `arm-none-eabi-gcc`, `objcopy` и `nm` с тем же префиксом в PATH. Проверено с GCC 15.2.1. | Install Python 3.12 and Arm GNU Toolchain. Put `arm-none-eabi-gcc`, `arm-none-eabi-objcopy` and `arm-none-eabi-nm` on PATH. Tested with GCC 15.2.1. |
| `build/EG-RECON.BIN` — тестовый образ для эмуляции. **Не устанавливайте на камеру.** Самотест в Unicorn должен вывести `PASS`. Для сравнения со штатным EG понадобится собственный оригинал. | `build/EG-RECON.BIN` is a test image for emulation. **Do not install it on a camera.** The Unicorn self-test should report `PASS`. Comparing against stock EG requires your own original image. |

**PowerShell · из корня проекта / from the repository root**

```powershell
py -3.12 -m pip install unicorn==2.1.4
py -3.12 tools/build_image.py
py -3.12 tools/verify_recon.py selftest
```

**RU** · [Что восстановлено](docs/reconstruction-status.ru.md) · [Проверка](docs/proof-of-working.ru.md) · [Карта исходников](docs/code-map.ru.md)

**EN** · [Reconstruction status](docs/reconstruction-status.md) · [Verification](docs/proof-of-working.md) · [Source map](docs/code-map.md)

[Опыты по теме / Related tests (reports in Russian)](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/isledovania/2026-12-04-emu-sources/README.ru.md) · [Все 12 серий / All 12 series](https://github.com/n510z/z50-open-gate/blob/main/collection/workspace-archive/isledovania/README.ru.md)
<!-- /quick-start -->

[English version](README.md)

> **[Поддержать проект](https://donatr.ee/zondst/)** · Разработка заняла почти два месяца. Ваша поддержка поможет продолжить исследования Nikon Z50, тестировать новые функции на камере и выпускать обновления.

Читаемая реконструкция модуля EG прошивки Nikon Z50 (декодированный образ C2.60; EG грузится
на `0x10020000`, SHA-256 стокового образа `57e834fa…`). Исходная точка серии исследований
2026-11 — полный декомпилированный экспорт Ghidra (≈47 000 функций), снятый с собственной
прошивки авторов. Репозиторий содержит три слоя: (1) **курированный чистый C** по
верифицированным контрактам ([`src/`](src/), [`image/`](image/)), (2) **карту контрактов** с классами
доказательности в шапках файлов и в [docs/code-map.ru.md](docs/code-map.ru.md), (3) **образы
EG-RECON и EG-RECON-V2**, собираемые только из исходников и исполненные в QEMU и Unicorn —
отчёты с числами в [evidence/README.ru.md](evidence/README.ru.md).

> Исходный код Nikon не восстанавливался. Побайтовое совпадение EG с результатом сборки из C не показано.
> Ничто из этого репозитория **никогда не прошивалось на камеру**: образы EG-RECON исполнялись
> только в QEMU (самотесты) и Unicorn (дифференциальные проверки). Образы дополнены заполнением
> `0xFF` до полного размера флеш-раздела EG — это контракт загрузчика (стершийся флеш сток
> читает как `0xFF`), поэтому файлы такие большие: 31 404 090 Б при коде 3 440 Б (v1) и
> 85 104 Б (v2). **Прошивать эти образы на камеру нельзя ни в коем случае.**

> ⚠️ **Безопасность.** Этот репозиторий — не прошивка и не обновление. Стоковая прошивка Nikon
> не входит в репозиторий ни в каком виде и не распространяется. Для аппаратной работы с
> камерой в серии используется другой путь — «сток + патч-слой» (см. z50-firmware-re);
> «мёртвый» код в декомпилате может выглядеть живым, любые правки сверяются с дизассемблером
> и трассами; блок `0x2016` не затрагивается, свипы битрейта 180+ Мбит/с не проводятся.

## Статус

Исполнением подтверждено (QEMU-модель `nikon-z50-display` из z50-qemu-emulator; на физической
камере **не проверялось ничего**):

- EG-RECON.BIN, собранный **только из исходников** (3440 Б кода), в QEMU: чекпоинт
  `0x1002084c` достигнут, **19/19 самотестов** [QEMU];
- EG-RECON-V2.BIN (официальное ядро T-Kernel 2.0 из исходников + наш main): самотесты **19/19**
  и ОС-тесты ядра **13/13** (задачи/флаги/задержки через штатные `svc #6`) [QEMU];
- Unicorn: `memcpy`/`memset` байт-в-байт эквивалентны оригиналу EG на **62/62** fuzz-случаях;
  5 чистых функций (`imp_tiles_compute`, `stage_dims_prepare`, `sensor_request_type_build`,
  `resizer_stage_t1_select`, `resizer_stage_t2_select`) — **2692/2692** случаев [UNI];
- [пофайловая проверка](evidence/cc-perfile.summary.json) без компоновки дерева: **51 615/51 615** файлов (100,0 %), [ARM926](evidence/cc-perfile-arm926.summary.json) —
  **6338/6359** (99,67 %) [STATIC].

Никогда не выполнялось на камере: сами образы EG-RECON*, любой код из [`image/`](image/) как замена
прошивки, приложение [`src/apps/snake/snake_app.c`](src/apps/snake/snake_app.c) ([HYP] — не запускалось ни в QEMU, ни на
камере; ядро игры проверено хостовым gcc), патч-кандидат П4 ([PLANNED]). Камерные факты
(метка [CAM]) приходят из сессий S0–S111 и более поздних (E-01…E-04) и зафиксированы в шапках
файлов и в [`docs/`](docs/); сами файлы исходников сохраняют свои локальные слова статуса.

Расхождение, о котором стоит знать: в шапках ряда исходников и в имени порта ядра (`z50a15`)
проект реконструкции исходил из «Cortex-A15». Более поздние аппаратные пробы (репозиторий
[z50-cpu-perf](https://github.com/n510z/z50-cpu-perf/blob/main/README.ru.md), метка [CAM]) показали для основной пары ядер
**2 × Cortex-A7 r0p5** (`MIDR=410FC075`, 400 МГц). Исходники оставлены как написано (историческая
часть проекта): читайте «Cortex-A15» в них как предположение того времени.

### Легенда статусов

| Метка | Значение |
|---|---|
| `[CAM]` | подтверждено на физической камере (журналы, файлы, снимки) |
| `[QEMU]` | исполнено кодом (стоковым или из исходников) в QEMU |
| `[UNI]` | исполнено в Unicorn / хостовом стенде со стабами |
| `[STATIC]` | выведено из байтов образа / дизассемблирования / декомпилированного C — не исполнялось |
| `[HYP]` | гипотеза, не проверено |
| `[PLANNED]` | запланировано, не сделано |
| `[TRM]` | документальное доказательство (ARM TRM) |
| `[SDK]` | доказательство из официальных SDK-исходников (T-Kernel 2.0) |
| `[SPEC]` | локальная метка документов этого репозитория: по официальной спецификации |
| `[UNKNOWN]` | не известно |
| `[EMU]` | только модель: Unicorn / QEMU / стенд |
| `[SYNTH]` | синтетические данные, не с камеры |
| `[SEND]` | маркер «отправитель» в таблице сообщений ([`docs/messages`](docs/messages.ru.md)) — не класс доказательности |

## Карта репозитория

| Путь | Содержимое |
|---|---|
| [`src/`](src/) · [описание](docs/code-map.ru.md) | курированный C: обёртки T-Kernel, драйверы (сенсор, ресайзер, IMP), сервисы (capture, movie, playback, PTP), lib, приложения |
| [`include/`](include/) · [описание](docs/code-map.ru.md) | заголовки: карта MMIO ([`hw/`](include/hw/)), контракты прошивки ([`fw/`](include/fw/)), T-Kernel ([`tk/`](include/tk/)), автогенерация ([`tk_defs.h`](include/tk_defs.h)) |
| [`image/`](image/) · [описание](docs/code-map.ru.md) | собираемый образ: вход ([`start.S`](image/start.S), [`start_v2.S`](image/start_v2.S)), самотесты, main v2, линкеры |
| [`platform/linker.ld`](platform/linker.ld) · [описание](docs/code-map.ru.md) | карта памяти EG для от-источника сборки |
| [`docs/code-map.ru.md`](docs/code-map.ru.md) | карта кода: файл → что реконструирует → контракты → статус |
| [`docs/`](docs/) · [описание](docs/code-map.ru.md) | 26 документов серии исследований (двуязычный индекс [`docs/`](docs/) готовится отдельно) |
| [`evidence/`](evidence/README.ru.md) | отчёты верификации: манифесты образов, прогоны QEMU/Unicorn, cc-check, карты ARM926 |
| [`tools/`](tools/README.ru.md) | скрипты: сборка образов, верификация, QEMU-прогоны, именование ARM926, загрузка спецификаций TRON |
| [`release/`](release/README.ru.md) | описания GitHub Release: образы EG-RECON*.BIN и `.elf` (сами файлы — в Release, не в дереве) |
| [`Makefile`](Makefile) | цели: image, verify, symbols, import, check, cccheck, srccheck, elf, stats, clean |
| [`verify.cmd`](verify.cmd) | доказательство одной командой: сборка → Unicorn → QEMU |

## Как собрать и чем питается конвейер

Сборка и доказательство (проверено с GNU Arm Embedded 15.2.1, Python 3, Unicorn):

```bash
make image     # build/EG-RECON.BIN из image/ + src/lib/mem.c (tools/build_image.py)
make verify    # Unicorn: selftest → дифф memcpy/memset → дифф функций → QEMU-прогон
```

или одной командой в Windows: [`verify.cmd`](verify.cmd). Для QEMU-прогона нужна модель
`nikon-z50-display` из репозитория z50-qemu-emulator (см. «Связанные репозитории»).
Часть скриптов импортирует вспомогательные модули `paths`/`tools`/`rsp` из рабочей области
авторов — они в репозиторий не входят (подробности по каждому скрипту:
[tools/README.ru.md](tools/README.ru.md)).

Декомпилированное дерево (`firmware/auto` — экспорт Ghidra) в репозиторий **не входит** и не
распространяется: конвейер питается экспортом Ghidra из **вашей собственной** прошивки:

```bash
make symbols        # карта символов
make import         # разбор экспорта Ghidra по модулям
make check          # структурная проверка дерева
make cccheck N=500  # компиляционная выборка дерева
```

Эти цели вызывают скрипты из каталога `GHIDRA_TOOLS` (по умолчанию `../z50-ghidra/scripts`,
репозиторий z50-ghidra; путь переопределяется). Официальные исходники T-Kernel 2.0
(`third_party/tkernel_2`) тоже не входят — они нужны только для сборки EG-RECON-V2
([`tools/build_kernel_image.py`](tools/build_kernel_image.py); ссылки — в разделе «Лицензия и права»).

## Связанные репозитории

- [z50-open-gate](https://github.com/n510z/z50-open-gate/blob/main/README.ru.md) — Open Gate 3840×2560 и видео-LUT; для реконструкции: контракты movie-муксера и `pasp`-тега.
- [z50-linux](https://github.com/n510z/z50-linux/blob/main/README.ru.md) — порт Linux на Z50: независимая проверка платформы теми же средствами.
- [z50-qemu-emulator](https://github.com/n510z/z50-qemu-emulator/blob/main/README.ru.md) — модель QEMU `nikon-z50-display`: на ней исполняются образы EG-RECON.
- [z50-sapp](https://github.com/n510z/z50-sapp/blob/main/README.ru.md) — спасение «окирпиченной» камеры через служебное меню; страховка экспериментов серии.
- [z50-firmware-re](https://github.com/n510z/z50-firmware-re/blob/main/README.ru.md) — справочник по устройству прошивки (контейнер, XOR-ключи, конвейер модулей, USB-отладка): базис аппаратно-безопасного пути «сток + патчи».
- [z50-ghidra](https://github.com/n510z/z50-firmware-re/blob/main/z50-ghidra/README.ru.md) — скрипты, индексы и карты символов Ghidra: общий конвейер (`GHIDRA_TOOLS`).
- [z50-apps-menu](https://github.com/n510z/z50-apps-menu/blob/main/README.ru.md) — движок меню и запуск приложений с SD-карты (NKA): ABI описан в [`include/fw/app_api.h`](include/fw/app_api.h).
- [z50-h264-codec](https://github.com/n510z/z50-h264-codec/blob/main/README.ru.md) — протокол аппаратного H.264-кодека (блок `0x24070000`).
- [z50-cpu-perf](https://github.com/n510z/z50-cpu-perf/blob/main/README.ru.md) — CPU и производительность: тактовое дерево, пределы SD, кандидаты ускорения.
- [nikon-research-landscape](https://github.com/n510z/z50-open-gate/blob/main/collection/nikon-research-landscape/README.ru.md) — зеркало и указатель внешних исследований Nikon/Sony.

## Благодарности

- TRON Forum — спецификации и исходники T-Kernel 2.0 / SMP T-Kernel (T-License 2.0); по ним
  идентифицировано ядро в стоке (строка `SMP T-Kernel Version 1.00.01` @ `0x10052F49`).
- Проекты Ghidra и QEMU — декомпиляция и платформенная модель.
- Авторы открытых исходников, опознанных в ARM926 по строкам (iperf 2.0.2, WFA DUT) —
  см. [`docs/third-party-sources.ru.md`](docs/third-party-sources.ru.md).
- Участники камерных сессий серии S0–S111 и опытов E-01…E-04.

## Лицензия и права

Репозиторий публикуется под свободной лицензией **GNU GPL v3.0 или новее**
(`GPL-3.0-or-later`); текст лицензии — файл [LICENSE](LICENSE) в корне репозитория.
Лицензия покрывает собственные материалы: курированные исходники [`src/`](src/), заголовки
[`include/`](include/), документацию, инструменты конвейера и собственные сборки образов
EG-RECON. Файлы репозитория носят шапку «Reconstruction project — Nikon Z50 C2.60»
и сохраняют её; SPDX-идентификаторы в файлах не проставлены — файлы без
собственного SPDX-заголовка покрыты лицензией репозитория.

Файлы, несущие другую лицензию, сохраняют её и не переквалифицируются:

| Файлы | Лицензия | Происхождение |
| --- | --- | --- |
| [`image/kernel_libc.c`](image/kernel_libc.c), [`image/tk_syslib.S`](image/tk_syslib.S) (порт `z50a15`) | T-License 2.0 | производные работы от исходников T-Kernel 2.0 (TRON Forum) |

Собранный образ, содержащий эти файлы, сохраняет за этими частями
**T-License 2.0**; они не переквалифицируются. T-Kernel и T-Engine — обозначения
TRON Forum. Сами сторонние спецификации и исходники (T-Kernel, T-Monitor, T2EX;
TRON Forum, T-License) в репозиторий **не входят** — только ссылки:
[docs/tkernel2-manual.ru.md](docs/tkernel2-manual.ru.md) (наш справочник,
каталогизирующий эти документы) и [`tools/tron_fetch.py`](tools/tron_fetch.py) (загрузка PDF с tron.org).

- Стоковая прошивка Nikon не входит в репозиторий ни в каком виде; имена функций —
  исследовательские аннотации, не оригинальные имена Nikon.

При повторном использовании материалов необходимо указывать этот репозиторий,
а также оригинальные репозитории и проекты, перечисленные в разделе «Благодарности».

## Первоисточники

workspace: Z:\proshivka\firewere — исходный проект реконструкции (README, src, image, tools; серия 2026-11)
workspace: [`emulator`](https://github.com/n510z/z50-qemu-emulator/tree/main/workspace-2026-12-16) — модель QEMU nikon-z50-display и прогоны-доказательства
workspace: Z:\proshivka\github\z50-ghidra (только локально) — общий конвейер Ghidra (scripts/, цели GHIDRA_TOOLS)
