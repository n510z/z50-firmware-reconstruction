/*
 * Reconstruction project — Nikon Z50 C2.60.
 * hw/hw_map_ext.h — MMIO-блоки, установленные ПОСЛЕ hw_map.h (S112–S122,
 * QEMU-модель nikon-z50-display.c / nikon-z50-gpu.h, USB-дампы S70R…S76).
 * Дополняет hw_map.h, ничего в нём не переопределяет.
 * Классы: [К] камера (USB-чтение), [Q] QEMU-модель по нативным писателям,
 * [S] статика, [М] только модель эмулятора (форматы — функциональные допущения).
 */
#ifndef RECON_HW_MAP_EXT_H
#define RECON_HW_MAP_EXT_H

#include "hw/hw_map.h"

/* ---------- Выходной канал ресайзера: DMA-прогресс [К S70R/S71] ---------- */
#define OUTCH_ENABLE        0x20069a40u   /* 1 */
#define OUTCH_SLOTS         0x20069a48u   /* 3 */
#define OUTCH_SLOT0         0x20069a50u   /* ..0x20069a5c слоты, копия a60..a6c */
#define OUTCH_ACTIVE        0x20069a70u   /* в рабочем 4K = 3 */
#define OUTCH_CUR_SLOT      0x20069a74u
#define OUTCH_BASE          0x20069a78u
#define OUTCH_WRITE_PTR     0x20069a7cu   /* прогресс записи: стоп = зависание */
#define CH2_PROGRESS        0x20069370u   /* ..0x2006937c, второй канал (только 4K) */
#define RSZ_STATUS_FRAME    0x2006953cu   /* out W*H*1.5, группа статуса 0x10115332 */
#define RSZ_STALL_SIGNATURE 0x0e900000u   /* весь блок 0x20069d00..efc читает это = движок встал [К S43/S71] */
#define CAP_STATUS_STALL    0x00000100u   /* бит в 0x20068210 при стопоре [К S43/S64] */

/* ---------- IMP0/IMP1 (дополнение) [К S70R/S76] ---------- */
#define IMP_UNIT(n)         (IMP0_BASE + (uint32_t)(n) * 0x40000u)
#define IMP_DUAL_ON         0x0d0u        /* =1 в dual-режиме */
#define IMP_SETUP_WORD      0x020u        /* 0x3fffbfff после dual-setup 0x1011102e */
#define IMP_SIZE            0x048u        /* W<<16 | H */
#define IMP_TILES_N         0x0bcu
#define IMP_TILE_OVERLAP2   0x0c0u        /* overlap/2 */
#define IMP_TILE_FIRST      0x0c4u
#define IMP_TILE_MID        0x0c8u
#define IMP_TILE_LAST       0x0ccu
#define IMP_STRIDE          0x30cu
#define IMP_LINES_TILE      0x360u        /* lines<<16 | ширина тайла (прогресс) */
#define IMP_IN_RECT_H       0x400u        /* вход: h */
#define IMP_IN_RECT_WX      0x40cu        /* вход: w<<16 | x */
#define IMP_DONE_MASK       0x014a0000u   /* done-биты группы 1 [S/К S76] */

/* ---------- Внешний MCU (ExMcuDriver) [Q модель + S] ---------- */
#define EXMCU_GPIO_BASE     0x0426f000u   /* +0 mask, +8 pending(R)/ack(W), +0x10 polarity, +0x18 mode */
#define EXMCU_USART_STATUS  0x04282014u   /* бит 9 tx-ready, 10 rx-есть, 6 serial idle [Q гипотеза] */
#define EXMCU_USART_CTRL    0x04282018u
#define EXMCU_IRQ           65u           /* capture-sync линия в модели [М] */

/* ---------- SD-контроллер [Q] ---------- */
#define SD_BASE             0x2a100000u   /* sysbus 0x2a100000 + i*0x100000, i=0,1 */
#define SD_PRESENT          0x2a100024u   /* 0x01ff0000 при вставленной карте [Q] */
#define SD_DRV_REG          0x2b000010u   /* рабочий драйвер attach 0x10252a78 / опрос 0x1026b150 [Q] */

/* ---------- Контроллер дисплея (LCD/EVF/HDMI) [Q по нативным писателям; М форматы] ----------
 * 3 экземпляра по 0x4000 начиная с 0x20140000; LCD-презентация в модели читает
 * экземпляр 1 (0x20144000). Писатели: 0x10241706 (выбор формата LV),
 * 0x102427ce/0x10242924 (10 регионов на оверлей, 2 компоненты). */
#define DISP_CTRL_BASE      0x20140000u
#define DISP_CTRL(n)        (DISP_CTRL_BASE + (uint32_t)(n) * 0x4000u)
#define DISP_LCD            DISP_CTRL(1)
/* смещения внутри экземпляра */
#define DISP_SRC_ENABLE     0x0110u       /* бит 0 */
#define DISP_SRC_FORMAT     0x0200u       /* 0x300000 NV16 / 0x300004 NV12 (LV) / 0x300100 превью 720x480 */
#define DISP_SRC_SIZE       0x0204u       /* h<<16 | w (1024x682 или 720x480) */
#define DISP_SRC_Y(bank)    (0x0210u + 4u * (bank))
#define DISP_SRC_UV(bank)   (0x0220u + 4u * (bank))
#define DISP_SRC_Y_STRIDE   0x0240u
#define DISP_SRC_UV_STRIDE  0x0250u
#define DISP_SRC_BANK       0x0260u       /* (>>8)&3 активный банк */
#define DISP_OUT_ENABLE     0x1200u       /* бит 0 */
#define DISP_IRQ_STATUS     0x1210u
#define DISP_IRQ_ACK        0x1214u       /* W1C */
#define DISP_OSD_ENABLE     0x2110u       /* бит 0: GUI-оверлей включён */
#define DISP_OSD_FORMAT     0x2200u       /* 0x30006 (или 0x30016 в превью) */
#define DISP_OSD_SIZE       0x2204u       /* = DISP_SRC_SIZE */
#define DISP_OSD_SIZE2      0x2400u
#define DISP_OSD_COLOR      0x2440u       /* адрес цветовой плоскости, W*H*2 байт */
#define DISP_OSD_ALPHA      0x24c0u       /* адрес альфа-плоскости, W*H байт */
#define DISP_OSD_COLOR_STR  0x2500u       /* = W*2 */
#define DISP_OSD_ALPHA_STR  0x2540u       /* = W */
#define DISP_OSD_2580       0x2580u       /* 0 */
#define DISP_OSD_25C0       0x25c0u       /* бит 0 */
#define DISP_LUT            0x6000u       /* кривые 33 точки, 0x6000..0x6200 */

/* Формат GUI-оверлея 0x107 (по программному геттеру пикселя 0x104e7ef8) [М]:
 * цвет — YUV422 упакованный, 4 байта на пару пикселей [Y0, Y1, U, V];
 * альфа — отдельная плоскость, 1 байт на пиксель (или 4 бита при alpha4).
 * Итог: пиксель = (OSD*A + LV*(255-A)) / 255. */
#define OSD_FMT_YUV422_A8   0x107u

/* Векторный GPU (GpuDriver, команды каналов: op 2 сегменты, 4/6 запись регистров;
 * регистр 6 = начать путь, 0x85 = закрыть путь, канал1 0x1a6 = рисовать) [М] */
#define GPU_REG_TARGET      0x1a4u        /* адрес целевой поверхности */
#define GPU_REG_TARGET_FMT  0x1a2u
#define GPU_REG_TARGET_SIZE 0x1a3u
#define GPU_REG_COLOR       0x185u

#endif /* RECON_HW_MAP_EXT_H */
