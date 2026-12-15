# Карта кода: src/, include/, image/, platform/

[English version](code-map.md)

Пофайловая карта курированной реконструкции модуля EG прошивки Nikon Z50 C2.60: что каждый
файл реконструирует, какие верифицированные контракты (адреса оригиналов) заявлены в его
шапке и каков статус. Статусы взяты из шапок файлов; шапки сохраняют свои локальные слова
статуса ([S], [К], [ГИПОТЕЗА]…), в таблицах они переведены на общие метки коллекции —
легенда в корневом [README](../README.ru.md). Адреса — адреса оригиналов в стоковом образе
(EG грузится на `0x10020000`). Числа самотестов — из отчётов
[../evidence/README.ru.md](../evidence/README.ru.md).

## src/ — курированный C (19 файлов)

| Файл | Что реконструирует | Контрактные адреса (из шапки) | Статус / самотест |
|---|---|---|---|
| [`apps/snake/snake_app.c`](../src/apps/snake/snake_app.c) | вход приложения SNAKE.NKA для SD-загрузчика ([`fw/app_api.h`](../include/fw/app_api.h)): опрос снимка кнопок MCU, перевод в `KEY_*`, рисование в GUI-оверлей | — | [HYP] — не запускалось ни в QEMU, ни на камере; план камеры [PLANNED] |
| [`apps/snake/snake_core.c`](../src/apps/snake/snake_core.c) | переносимое ядро «Змейки» + отрисовка в оверлей 0x107 (YUV422 + альфа) | — | хост-gcc ([`tools/test_snake_host.py`](../tools/test_snake_host.py)); входит в NKA1 и EG-RECON-V2 |
| [`boot/boot.c`](../src/boot/boot.c) | регистрация сервисов при буте и карта модулей прошивки | boot-регистратор `0x102f8904`, селектор групп `0x102f8a18`, таблица PTP-операций `0x11387fe0` | [STATIC]/[QEMU] |
| [`drivers/imp_tiles.c`](../src/drivers/imp_tiles.c) | расчёт тайлов IMP: `desc{+0 type, +4 W}`, dual, 5 выходных u16 | `imp_tiles_compute 0x100bc20a` | [STATIC]; Unicorn-дифф 64/64 |
| [`drivers/resizer.c`](../src/drivers/resizer.c) | применение таблиц полифазного ресайзера T1/T2 (горизонталь/вертикаль) | `0x100c9254`, `0x10100efa`, `0x10100f24`, `resizer_t1_write 0x10115578`, `resizer_t2_write 0x10115704` | законы [CAM]; модель [QEMU] |
| [`drivers/resizer_stage.c`](../src/drivers/resizer_stage.c) | диспетчер ступени ресайзера: выбор записи, масштабные параметры, программирование регистров через runtime-стабы | `0x100c9254`, `0x10100efa`, `0x10100f24`, `0x100e3f36`, `0x100e3f44`, `stage_dims_prepare 0x100cb018`, `0x100e3f50`, `0x100e3f5a` | [STATIC]; t1/t2-диффы 90+90 |
| [`drivers/sensor_mode.c`](../src/drivers/sensor_mode.c) | выбор режима сенсора (0..23) и serial-канал ch8 (порт `0x2c0a0800`) | `0x1010d050`, `0x1011e0cc`, `0x1011b8e6`, `0x1011b74c`, `0x100e4866`, `tg_config_write 0x100d97bc` | цепочка [CAM] (S22) |
| [`drivers/sensor_request.c`](../src/drivers/sensor_request.c) | построитель типа запроса к сенсору (классы 0..11), чистая функция | `sensor_request_type_build 0x1011e0cc` | [STATIC]; Unicorn-дифф 2160/2160 |
| [`drivers/soc_regs.c`](../src/drivers/soc_regs.c) | каноническая карта MMIO-блоков EG SoC (таблица «блок → назначение → кто пишет») | таблица дескрипторов внутри файла | [STATIC]/[QEMU]/[CAM]; спецификация для драйверов v2 |
| [`kernel/tk_syscalls.c`](../src/kernel/tk_syscalls.c) | читаемая таблица обёрток системных вызовов T-Kernel (загрузка r0..r3 + `svc #6`; правило −6); тела вызовов вне EG и не восстанавливаются | `tk_chg_slt 0x10035e70` (урок S26) и вся таблица обёрток `0x10035xxx…0x10036xxx` | [STATIC]; сгенерировано из карты svc |
| [`lib/fileapi.c`](../src/lib/fileapi.c) | файловый API FAT/SD (open/write/close) | `file_path_open 0x102e3642`, `file_open 0x102e3646`, `file_write 0x102924fa`, `file_close 0x102e36d2` | [STATIC]; урок S26 об аллокаторе |
| [`lib/mem.c`](../src/lib/mem.c) | libc: memcpy/memset/heap (портируемая реконструкция семантики) | `memcpy 0x10172fb4`, `memset 0x10173018`, `malloc 0x10172348`, `free 0x1017235a` | [UNI] дифф 62/62 |
| [`lib/stage_dims.c`](../src/lib/stage_dims.c) | масштабные слова ступени ресайзера (>>3, min 0x100, cap) | `stage_dims_prepare 0x100cb018` | [STATIC]; Unicorn-дифф 288/288 |
| [`lib/stage_select.c`](../src/lib/stage_select.c) | выбор записей ступеней: TBB-фильтр режима + select для T1/T2 | `0x10100ecc`, `0x10100efa`, `0x10100f24`; таблицы `0x1136e4dc`, `0x1136e564` | [STATIC]; диффы 90+90 |
| [`services/capture_fsm.c`](../src/services/capture_fsm.c) | capture-конечный автомат, завершение кадра, отложенный стоп (модуль 101f — блокер live view в эмуляции) | `0x100c7568`, диспетчеры `0x101165e0`, `0x100793a1`, маски юнитов `0x11368a68`, FSM FE `0xc18db25c` | [STATIC]/[QEMU] |
| [`services/imp_job.c`](../src/services/imp_job.c) | сервис IMP-задач: acquire/run/wait, протокол сообщений `0x4218xxxx`, флаги IMP0/IMP1 | `imp_acquire 0x100e211a`, `imp_run 0x100e1718`, `imp_wait 0x100e1512`, `0x101165e0` | [STATIC] |
| [`services/movie_rec.c`](../src/services/movie_rec.c) | movie-сервис (старт/стоп записи) и MOV-муксер (ftyp/moov/mdat, colr/gama) | `0x10297662`, `0x1014cdb6`, `0x100ac084`, avc1-писатели `0x102c23c4`, `0x102c2506`, `0x102c2700`, `0x102c2708` | [STATIC]; pasp-хак [QEMU] байт-в-байт |
| [`services/playback.c`](../src/services/playback.c) | контракт playback→preview-путь ресайзера (механика П4, null-заглушка) | мастер-конфигуратор `FUN_100c95f4`, `0x100c9254`; заглушка `0x0E900000` | [CAM]/[STATIC]; кандидат патча B — [PLANNED] |
| [`services/ptp_debug.c`](../src/services/ptp_debug.c) | сервис-канал отладки через PTP (94FD/FE/FF), whitelist адресов | таблица `0x11387fe0`, суб-команды `0x1138a154`, lookup `0x10347d70`, `settings_get_u32 0x10172412` | правила [CAM] |

## include/ — заголовки (15 файлов)

| Файл | Что реконструирует | Контрактные адреса (из шапки) | Статус |
|---|---|---|---|
| [`ghidra_types.h`](../include/ghidra_types.h) | типы, которыми Ghidra записывал декомпилат (чтобы auto-код компилировался «как есть») + MMIO-доступ | — | [STATIC] |
| [`tk_defs.h`](../include/tk_defs.h) | автогенерация `tools/gen_type_seed.py`: типы T-Kernel из сигнатур `tk_*` | — | автоген; не редактировать |
| [`apps/snake.h`](../include/apps/snake.h) | интерфейс «Змейки»: ядро без камеры + формат оверлея 0x107 | — | [STATIC]; формат — модель [QEMU]; хост-тест |
| [`fw/app_api.h`](../include/fw/app_api.h) | ABI загрузчика программ с SD (NKA1): таблица `app_api_t`, CRC16, задача NKAAPP | задача NKAAPP (приоритет 0x26, стек 16 КБ) | [CAM] — работает на камере, сборки S138+ |
| [`fw/buffers.h`](../include/fw/buffers.h) | аллокатор буферов, пулы, тайлы IMP, RAM-объекты | — | [STATIC] |
| [`fw/contexts.h`](../include/fw/contexts.h) | RAM-объекты T-Kernel, контексты сервисов, scratch-области | — | [STATIC] |
| [`fw/exmcu.h`](../include/fw/exmcu.h) | внешний MCU: пакеты, семейства, кнопки (кадры MCU по SPI) | — | [CAM] (E-01, 2026-11-09) |
| [`fw/messages.h`](../include/fw/messages.h) | идентификаторы сообщений между сервисами; доставка через runtime-стабы | стабы `0x100e3fbe` и семейство | [STATIC] |
| [`fw/ptp.h`](../include/fw/ptp.h) | USB/PTP стек: таблицы операций, сервис-канал 94FD/FE/FF | — | [STATIC]/[CAM] |
| [`fw/resizer_tables.h`](../include/fw/resizer_tables.h) | структуры таблиц полифазного ресайзера T1/T2/T3 | — | [CAM]/[QEMU] |
| [`fw/sensor_modes.h`](../include/fw/sensor_modes.h) | режимы сенсора и типы запросов; полная цепочка выбора | `0x1010d050` → … → `0x100d97bc` | [CAM] (S22) |
| [`fw/touch.h`](../include/fw/touch.h) | тачскрин: состояние касания в RAM (не через MCU) | `0x101ac1f2`, `0x101ac340`, таблица `0x10646110` | [CAM] (E-02/E-03) |
| [`hw/hw_map.h`](../include/hw/hw_map.h) | карта MMIO-блоков SoC, доказанная сессиями S0–S111 | — | [CAM]/[QEMU]/[UNI]/[STATIC] |
| [`hw/hw_map_ext.h`](../include/hw/hw_map_ext.h) | MMIO-блоки, установленные после S112–S122 (+ USB-дампы, QEMU-модель) | — | [CAM]/[QEMU]/[STATIC] |
| [`tk/tkernel.h`](../include/tk/tkernel.h) | слой T-Kernel: обёртки системных вызовов и структуры; правило −6 | строка `SMP T-Kernel Version 1.00.01` @ `0x10052F49` | [STATIC]/[TRM]/[SPEC] |

## image/ — собираемый образ (10 файлов)

| Файл | Что реконструирует | Контрактные адреса (из шапки) | Статус / самотест |
|---|---|---|---|
| [`kernel_libc.c`](../image/kernel_libc.c) | замена слоя sysmgr для bare-metal порта z50a15: парсер SYSCONF/DEVCONF (порт getcfn), внутренний аллокатор, минимум T-Monitor | — | [SDK] — производное T-Kernel 2.0 (T-License 2.0); исполняется в v2 [QEMU] |
| [`kernel_main.c`](../image/kernel_main.c) | main-задача EG-RECON-V2: 19 самотестов + ОС-тесты штатных `tk_*` (svc `0x80NNAA00`) + паркинг в чекпоинт | `recon_results` @ `0xc1800000`/`0xc1801c80`, `kernel_results` (адрес даёт линкер) | [QEMU] 19/19 + 13/13 |
| [`recon.ld`](../image/recon.ld) | линковка v1: EG ROM `0x10020000..0x12200000`, RAM `0xc1800000..0xc7a00000` | вход ARM на `0x10020000` | [STATIC]; факт стока `0xEA002F20` |
| [`recon_v2.ld`](../image/recon_v2.ld) | линковка v2 (+ SCArea `0xc3700000`) | вход `0x10020000`, VBAR → таблица ядра | [STATIC] |
| [`selftest.c`](../image/selftest.c) | 19 самотестов контрактов сессий S0–S111; результат в `recon_results` (RAM) | чекпоинт v1 `0x1002084c` | [UNI]/[QEMU] 19/19 |
| [`start.S`](../image/start.S) | вход v1: ARM-вектор, переключение в Thumb, парковка CPU1 (урок S19) | первые байты стока `20 2f 00 ea` @ `0x10020000` | [STATIC] |
| [`start_v2.S`](../image/start_v2.S) | вход v2: режимы/стеки, VBAR на таблицу ядра, уход в `t_kernel_main()` | `0x10020000`; MPIDR бит 0 = CPU1 | [QEMU] |
| [`stubs.c`](../image/stubs.c) | тестовые двойники для функций вне EG (НЕ код прошивки) | `settings_get_u32 = 0x10172412` в прошивке | [STATIC] |
| [`tk_syslib.S`](../image/tk_syslib.S) | syslib порта z50a15 (disint/enaint) | — | [SDK] — производное T-License 2.0 |
| [`tk_wrappers.S`](../image/tk_wrappers.S) | обёртки системных вызовов (svc 6): каркас обёртки стока + фикс lr-контракта | `tk_get_tid 0x1003619c` и др. | [STATIC]; трасса [QEMU] 2026-11-08 |

## platform/ (1 файл)

| Файл | Что реконструирует | Контрактные адреса (из шапки) | Статус |
|---|---|---|---|
| [`linker.ld`](../platform/linker.ld) | карта памяти EG: код `0x10020000–0x10560000` и `0x119e0000–0x11c00000`, данные до `0x119e0000`, RAM `0x80000000–0xbfffffff`, GIC `0x2c000000` (256 линий), 2 ядра, Thumb-2; аппенд-зона за концом модуля [CAM] | EG грузится на `0x10020000`, размер ~`0x1E00000`; запись CPU в регион EG невозможна (Data abort) | [CAM]/[QEMU]/[STATIC]; побайтовая пересборка невозможна |

## Примечания

- Статусы в шапках файлов оставлены в исходном виде; перевод в метки коллекции:
  [S]→[STATIC], [К]→[CAM], [Q]→[QEMU], [U]→[UNI], [ГИПОТЕЗА]→[HYP].
- «Контрактные адреса» — адреса оригиналов в стоковом образе, против которых ставились
  Unicorn-диффы или камерные наблюдения; адреса символов наших сборок — в манифестах
  [../evidence/README.ru.md](../evidence/README.ru.md).
- Самотесты (`image/selftest.c`) проверяют часть этих контрактов исполнением: 19 тестов
  против ожиданий, записанных в сессиях S0–S111.

## Первоисточники

workspace: [Реконструкция EG](../README.ru.md) — дерево firmware/src, firmware/include, firmware/image, firmware/platform, серия 2026-11-06…2026-11-13
