/*
 * Reconstruction project — Nikon Z50 C2.60.
 * fw/contexts.h — RAM-объекты (T-Kernel объекты, контексты сервисов) и
 * scratch-области. Источник: блюпринт §4, §15 «Настройки/состояние», «Scratch RAM».
 */
#ifndef RECON_CONTEXTS_H
#define RECON_CONTEXTS_H

#include <stdint.h>

/* --- Объекты-события T-Kernel (eventflags) в RAM --- */
#define EVFLAG_0x2016          0xc1d36c40u  /* блок 0x2016 */
#define EVFLAG_DISVD00         0xc1d53788u  /* HDMI hotplug/EDID */
#define EVFLAG_CAPTURE_20      0xc255903cu  /* bit 0x20 <- msg 0x4190006 */
#define IMPMIPU0_HANDLE        0xc1d8811cu
#define IMPMIPU1_HANDLE        0xc1d88288u

/* --- Контексты сервисов --- */
#define IMP_CTX                0xc180afc0u
#define IMP_BUSY_DUAL          0xc180afe0u  /* -> msg 0x42180808 */
#define IMP_DUAL_ACK0          0xc180afd8u
#define IMP_DUAL_ACK1          0xc180afecu
#define SENSOR_CTX             0xc18faf34u  /* [+0x14] драйвер-блоб, [+0x18] blob2 */
#define SENSOR_REQ_CTX         0xc18fae0cu  /* [0] request type */
#define DISP_RING_0x2016       0xc1d36c4cu  /* кольцо 0x80-байт копий */
#define DISP_MANAGER_0x2016    0xc1801500u
#define DISP_POST_TARGET       0xc1801514u  /* 6 байт */
#define FSM_FE                 0xc18db25cu  /* строка 4 ждёт событие 2/6 */
#define CAPTURE_QUEUE3         0xc233f2e0u  /* очередь третьей ступени */
#define CAPTURE_INFLIGHT       0xc261de14u  /* счётчик in-flight */
#define CAPTURE_DELAYED_STOP   0xc261dd58u  /* (0x100c7568) */
#define PTP_RUNTIME_REGISTRY   0xc29250f4u  /* 12-байтовые записи, билдер 0x1032c024 */
#define PTP_SESSION_CTX        0xc18e9750u  /* +0xc буфер приёма */
#define PTP_PRECONDITION_DATA  0xc18eb3d8u
#define KEPT_DATA_CB_SLOT      0xc18fb598u

/* --- Состояние видеотракта (state) ---
 * state[0]==1    = movie
 * state[0x491]==2 = 4K-record
 * state[0x492], state[4] — часть dual-IMP условия (0x100ac084) */

/* --- Scratch RAM (собственные области исследователя; доказаны) ---
 * 0xd0386e00 журнал S48 (64 КиБ, слоты 64 байта)
 * 0xd0395e00 кольца хуков
 * 0xd0396000 OVR + фильтр-патчи (S73+)
 * 0xd0396100 снапшот S76
 * 0xd0396b00 IMP-лог S77
 * Чтение 0x8xxxxxxx на камере БЕЗОПАСНО [К S31].
 * Запись CPU в EG невозможна: guest store -> Data abort DFSR 0x81d [Q]. */

#define SCRATCH_JOURNAL_S48    0xd0386e00u
#define SCRATCH_HOOK_RINGS     0xd0395e00u
#define SCRATCH_OVR            0xd0396000u
#define SCRATCH_SNAPSHOT_S76   0xd0396100u
#define SCRATCH_IMP_LOG_S77    0xd0396b00u

/* --- Память --- */
/* RAM отображается таблицами страниц прошивки: 0x80000000–0xbfffffff [Q],
 * рабочие области до 0xd1000000. EG 0x10020000–0x12000000 READ-ONLY в рантайме;
 * аппенд-зона за концом модуля ГРУЗИТСЯ вместе с EG [К S20] — место кода хуков. */
#define EG_BASE                0x10020000u
#define EG_END                 0x12000000u
#define RAM_MAPPED_LO          0x80000000u
#define RAM_MAPPED_HI          0xc0000000u
#define RAM_WORK_HI            0xd1000000u

/* Кэш: перед чтением DMA-памяти (сенсор/IMP/кодер/SD) обязательны
 * cache clean/invalidate — иначе «пустые» чтения (урок S27/S28). */

#endif /* RECON_CONTEXTS_H */
