/*
 * Reconstruction project — Nikon Z50 C2.60.
 * hw/hw_map.h — карта MMIO-блоков SoC, доказанная сессиями S0–S111.
 * Источник: docs/research/Z50-RECONSTRUCTION-BLUEPRINT-RU.md §3.4, §15.
 * Классы доказательности: [К] камера, [Q] QEMU-нативно, [U] Unicorn, [S] статика.
 */
#ifndef RECON_HW_MAP_H
#define RECON_HW_MAP_H

/* ---------- GIC (Cortex-A15 MPCore) ---------- */
#define GIC_BASE            0x2c000000u   /* [Q] num-irq 256 */
#define GICD_BASE           (GIC_BASE + 0x1000u)
#define GICC_BASE           (GIC_BASE + 0x2000u)

/* ---------- Сенсор: serial-канал ch8 ---------- */
#define SENSOR_CH8_DATA     0x2c0a0800u   /* [К] порт данных; кадр: 0x81,addr_hi,addr_lo,data... */

/* ---------- Capture-блок ---------- */
#define CAPTURE_BASE        0x20060000u   /* диапазон 0x20060000–0x2006ffff */

#define SDES_BASE           0x20065000u   /* ..0x2006550c: запрос режима сенсора */
#define SDES_MODE_REQ       0x20065504u   /* прошивка пишет 0x8000 (режим 2) [Q]; ack -> IRQ87 (статус 0x40000/0x400) */
#define SDES_SEQ            0x20065508u   /* seq -> IRQ92 */
#define SDES_50C            0x2006550cu

#define TG_BASE             0x20061230u   /* ..0x2006128c: timing generator */
#define TG_LINES            0x2006123cu   /* писатель 0x100d97be из cfg +0x234/238/23c [S] */

#define RAW_BASE            0x20068500u   /* ..0x2006851c */
#define RAW_SIZE            0x2006850cu   /* размер кадра, напр. 5600x3174 [S] */
#define RAW_STAT2           0x20068814u

#define CAP_STATS_BASE      0x2006a25cu   /* ..0x2006a264 статистика */
#define CAP_STATUS          0x20068210u   /* [S] статус, 0x20068140 второй */
#define CAP_STATUS2         0x20068140u

/* ---------- Ресайзер (полифазный, горизонталь+вертикаль) ---------- */
#define RSZ_BASE            0x20069000u   /* ..0x20069efc */
#define RSZ_IN              0x20069d00u   /* вход, <<16; пара 0x20069d00/04 [К] */
#define RSZ_WIDTHS          0x20069e70u   /* out W | in W [К] */
#define RSZ_IN_H            0x20069e78u   /* вход H [К] */
#define RSZ_OUT_H           0x20069ed4u   /* выход H [К] */
#define RSZ_PHASE_A         0x20069ee8u   /* a<<16 | num [К] */
#define RSZ_PHASE_B         0x20069eecu   /* b<<16 | den<<1 | flag [К] */
#define RSZ_ROW_COUNT       0x20069548u   /* счётчик строк [К] */
#define RSZ_FRAME_SIZE      0x2006953cu   /* = out W * H * 1.5 [К] */
#define RSZ_WIDTH16         0x20069518u   /* W << 16 [К] */
#define RSZ_SIZE1           0x20069208u
#define RSZ_SIZE2           0x2006920cu
#define RSZ_CFG_LO          0x20069514u   /* конфиг-писатель 0x10115254: 0x20069514..28 */

/* ---------- Выходные каналы ---------- */
#define OUT_CHANNEL_BASE    0x20069a00u   /* post-resize Bayer 12-bit out-channel [К] */
#define OUT_CHANNEL_STRIDE  0x20069a08u   /* 4K: 4000px, stride 6000, слоты 0x82800000 шаг 0x11a8000 */
#define CHANNEL2_BASE       0x20069300u   /* ..0x2006937c; слоты 0x87cb1400 шаг 0x353a00 */

/* ---------- ISP / IMP (два процессора изображений) ---------- */
#define IMP0_BASE           0x20380000u   /* [К] dual-IMP в 4K-записи */
#define IMP1_BASE           0x203c0000u   /* шаг +0x40000 */
#define IMP_DONE_BITS       0x14a0000u    /* done-биты [S] */
#define IMP_TILE_MAX_W      0x400u        /* 1 тайл; <=0x7b0 -> 2; иначе (W-0x401)/0x3b0+2 */
#define IMP_TILE_OVERLAP    40u           /* выравнивание 0x20 (type 2) иначе 0x40 */

/* ---------- H.264 кодер (аппаратный IP) ---------- */
#define ENC_BASE            0x24070000u
#define ENC_WIDTH           0x24070e00u   /* = 0x8000 | W [Q/U] */
#define ENC_MB_COUNT        0x24070c80u   /* = (W/16)*(H/16) [Q/U] */

/* ---------- LUT пиксельного движка ---------- */
#define LUT_BASE            0x24040000u   /* тон-таблицы */

/* ---------- Multi-channel input (HDMI/EDID сервис DisSvD00) ---------- */
#define DISP_BASE           0x20160000u   /* НА КАМЕРЕ НЕ ТРОГАТЬ вне whitelist [К S86] */
#define DISP_SUB_STATUS     0x20160414u   /* ISR читает BYTE [Q] */
#define DISP_MASTER_CAUSE   0x201605c0u   /* INT132: WORD, bit 2 -> ISR 0x10268efc [Q] */
#define DISP_CMD1           0x2017f810u
#define DISP_CMD2           0x2017f850u
#define DISP_RESP1          0x2017f8c0u
#define DISP_RESP2          0x2017f8c4u
#define DISP_BANK_A         0x20160420u   /* ..0x2016043f */
#define DISP_BANK_B         0x201605c0u   /* ..0x201605df */

/* ---------- Detection/statistics ---------- */
#define DETECT_RECTS        0x20100220u   /* 4 прямоугольника результатов детекции [S] */

/* ---------- Известные INTID ---------- */
#define IRQ_SDES_MODE_ACK   87u           /* [Q] */
#define IRQ_SDES_SEQ        92u           /* [Q] */
#define IRQ_RAW_PACK        99u           /* [Q] */
#define IRQ_ENCODER_DONE    106u          /* [Q] */
#define IRQ_DISP_A          132u          /* блок 0x2016 [Q] */
#define IRQ_DISP_B          133u          /* блок 0x2016 [Q] */

#endif /* RECON_HW_MAP_H */
