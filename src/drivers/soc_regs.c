/*
 * Reconstruction project — Nikon Z50 C2.60.
 * drivers/soc_regs.c — каноническая карта MMIO-блоков EG SoC.
 *
 * Источник: диспетчер z50_unknown_read/write эмулятора
 * (emulator/qemu/nikon-z50-display.c, ~4.3k строк — каждое окно там
 * смоделировано или затрассировано) + TASK-ATLAS/PIPELINE-TRACES.
 * Таблица = контракт «какой блок чем является и кто пишет» [S/Q/К].
 * Служит спецификацией: драйверы v2, патчи, фильтры диагностических сборок.
 */
#include <stdint.h>

typedef enum {
    SOC_ROM = 'R', SOC_RAM = 'M', SOC_CTRL = 'C', SOC_SENSOR = 'S',
    SOC_CODEC = 'V', SOC_SER = 'L', SOC_SYS = 'X',
} soc_kind_t;

typedef struct {
    uint32_t base, end;      /* инклюзивный диапазон [base..end) */
    const char *name;        /* каноническое имя блока */
    soc_kind_t kind;
    const char *note;        /* класс доказательности и семантика */
} soc_reg_block_t;

/* Порядок = порядок диспетчера эмулятора (первый матч побеждает). */
const soc_reg_block_t soc_reg_map[] = {
    /* ---- ROM / NOR ---- */
    { 0x10000000u, 0x10020000u, "NOR-1",            SOC_ROM,
      "NOR протокол (эмулятор: Z50_NOR_FLASH)" },
    { 0x10020000u, 0x12220000u, "EG-ROM",           SOC_ROM,
      "образ EG, base [К]" },
    { 0x12020000u, 0x14000000u, "NOR-2",            SOC_ROM,
      "NOR-окно 2; erased-эмуляция [S]" },
    /* ---- тактовый/ранний блок ---- */
    { 0x04264000u, 0x04264040u, "EARLY-CLOCKS",     SOC_SYS,
      "whitelist бута [S]" },
    { 0x04266000u, 0x04266020u, "CNT48MHZ",         SOC_SYS,
      "48 МГц счётчик — CNTP-аналог [S]" },
    /* ---- EXMCU (внешний MCU) ---- */
    { 0x04282014u, 0x0428201cu, "EXMCU-GPIO",       SOC_SER,
      "GPIO-окна EXMCU; bit6 serial-idle, bit7 CAPCOM; bus-wait S116 [Q]" },
    /* ---- capture/ISP ядра ---- */
    { 0x20000000u, 0x20080000u, "CAPTURE/ISP-REGS", SOC_SENSOR,
      "observer-окно; resizer 0x20069xxx [К: П1/П4]" },
    { 0x20069000u, 0x20069f00u, "RESIZER",          SOC_SENSOR,
      "T1/T2 регистры; заглушка 0x0E900000 при playback [К]" },
    { 0x20069f00u, 0x20069f10u, "RESIZER-ENABLE",   SOC_SENSOR,
      "enable биты 0/4 [S: resizer_stage.c]" },
    { 0x20380000u, 0x203d0000u, "IMP0/1",           SOC_SENSOR,
      "IMP-процессинг; done-биты 0xc1d8811c/288 [К: imp_job.c]" },
    { 0x20020000u, 0x20060000u, "DDR-CTL",          SOC_SYS,
      "DDR контроллер [S]" },
    /* ---- display / graphics ---- */
    { 0x20100000u, 0x20110000u, "GRAPHICS/FILL",    SOC_CTRL,
      "fill-каналы 0x20100800.., таблицы 0x201810e0 [S]" },
    { 0x24040000u, 0x24060000u, "DISPLAY-LUT",      SOC_CTRL,
      "LUT банки (модель: display) [S]" },
    { 0x24070000u, 0x24080000u, "H264-CODEC",       SOC_CODEC,
      "кодек; IRQ 106; drain 0x014a0000 [К: T8]" },
    { 0x24074000u, 0x24074800u, "PLATFORM-SAVE",    SOC_CTRL,
      "save-окно платформы [S]" },
    /* ---- сенсорные/тг ---- */
    { 0x2016c000u, 0x2016c100u, "INPUT2016",        SOC_SENSOR,
      "Z50_2016_* регистры; IRQ 132 [S]" },
    { 0x2017f800u, 0x2017f830u, "2017-REGS",        SOC_SENSOR,
      "не трогать при патчах [К-правило]" },
    /* ---- SD / носители ---- */
    { 0x2a100000u, 0x2a200000u, "SDHCI-0",          SOC_CTRL,
      "IRQ 230 [S]" },
    { 0x2a200000u, 0x2a300000u, "SDHCI-1",          SOC_CTRL,
      "IRQ 233 [S]" },
    /* ---- serial / DMA ---- */
    { 0x2c020000u, 0x2c030000u, "SER-DMA-0",        SOC_SER,
      "serial DMA (SPI0-класс трафика к EXMCU — A2) [S]" },
    { 0x2c030000u, 0x2c040000u, "SER-DMA-1",        SOC_SER, "serial DMA [S]" },
    { 0x2c080000u, 0x2c081000u, "SER-DMA-2",        SOC_SER, "serial DMA [S]" },
    { 0x2c090000u, 0x2c090020u, "UART",             SOC_SER,
      "консоль [Q: v2 ядро]" },
    { 0x2c0a0000u, 0x2c0a0b00u, "SERIAL-FIFO",      SOC_SER,
      "драйверные FIFO; сенсор-serial 0x2c0a0600 [S]" },
    /* ---- прерывания ---- */
    { 0x2c000000u, 0x2c001000u, "GIC-CPU",          SOC_SYS,
      "GIC-400 CPU iface [Q]" },
    { 0x2c001000u, 0x2c002000u, "GIC-DIST",         SOC_SYS,
      "GIC-400 distributor; SGIR 0x2c001f00 [Q: K13]" },
    { 0x2c010000u, 0x2c010010u, "CHANNEL",          SOC_SYS, "[S]" },
};

const unsigned soc_reg_map_count =
    sizeof(soc_reg_map) / sizeof(soc_reg_map[0]);

/* Канонический запрос: блок по адресу (для диагностических фильтров
 * и финального диспетчера v2). Вне карты → 0. */
const soc_reg_block_t *soc_reg_find(uint32_t addr)
{
    for (unsigned i = 0; i < soc_reg_map_count; i++) {
        if (addr >= soc_reg_map[i].base && addr < soc_reg_map[i].end)
            return &soc_reg_map[i];
    }
    return (const soc_reg_block_t *)0;
}
