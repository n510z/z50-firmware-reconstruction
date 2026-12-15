/*
 * tk_defs.h — автогенерация tools/gen_type_seed.py: типы T-Kernel,
 * встречающиеся в сигнатурах tk_* (typized re-export). Форвард-декларации
 * для указательного использования. НЕ редактировать.
 */
#ifndef RECON_TK_DEFS_H
#define RECON_TK_DEFS_H

typedef struct T_CFLG T_CFLG;
typedef struct T_CMBF T_CMBF;
typedef struct T_CMBX T_CMBX;
typedef struct T_CMPF T_CMPF;
typedef struct T_CMPL T_CMPL;
typedef struct T_CMTX T_CMTX;
typedef struct T_CSEM T_CSEM;
typedef struct T_CTSK T_CTSK;
#ifdef RECON_CC_CHECK
typedef unsigned char SYSTIM;
typedef unsigned char TD_HDSP;
typedef unsigned char TD_HINT;
typedef unsigned char TD_HSVC;
typedef unsigned char TD_ITSK;
typedef unsigned char TD_RALM;
typedef unsigned char TD_RCYC;
typedef unsigned char TD_RFLG;
typedef unsigned char TD_RMBF;
typedef unsigned char TD_RMBX;
typedef unsigned char TD_RMPF;
typedef unsigned char TD_RMPL;
typedef unsigned char TD_RMTX;
typedef unsigned char TD_RSEM;
typedef unsigned char TD_RSYS;
typedef unsigned char TD_RTSK;
typedef unsigned char T_CALM;
typedef unsigned char T_CCYC;
typedef unsigned char T_CREGS;
typedef unsigned char T_DINT;
typedef unsigned char T_EIT;
typedef unsigned char T_MSG;
typedef unsigned char T_REGS;
typedef unsigned char T_RMBF;
typedef unsigned char T_RMBX;
typedef unsigned char T_RMPF;
typedef unsigned char T_RMPL;
typedef unsigned char T_RSYS;
typedef unsigned char T_RTSK;
#else
typedef struct SYSTIM SYSTIM;
typedef struct TD_HDSP TD_HDSP;
typedef struct TD_HINT TD_HINT;
typedef struct TD_HSVC TD_HSVC;
typedef struct TD_ITSK TD_ITSK;
typedef struct TD_RALM TD_RALM;
typedef struct TD_RCYC TD_RCYC;
typedef struct TD_RFLG TD_RFLG;
typedef struct TD_RMBF TD_RMBF;
typedef struct TD_RMBX TD_RMBX;
typedef struct TD_RMPF TD_RMPF;
typedef struct TD_RMPL TD_RMPL;
typedef struct TD_RMTX TD_RMTX;
typedef struct TD_RSEM TD_RSEM;
typedef struct TD_RSYS TD_RSYS;
typedef struct TD_RTSK TD_RTSK;
typedef struct T_CALM T_CALM;
typedef struct T_CCYC T_CCYC;
typedef struct T_CREGS T_CREGS;
typedef struct T_DINT T_DINT;
typedef struct T_EIT T_EIT;
typedef struct T_MSG T_MSG;
typedef struct T_REGS T_REGS;
typedef struct T_RMBF T_RMBF;
typedef struct T_RMBX T_RMBX;
typedef struct T_RMPF T_RMPF;
typedef struct T_RMPL T_RMPL;
typedef struct T_RSYS T_RSYS;
typedef struct T_RTSK T_RTSK;
#endif

/* структуры сида типов (STRUCTURES в tools/gen_type_seed.py) */
#ifdef RECON_CC_CHECK
#define RECON_PTR char *
#else
#define RECON_PTR unsigned int /* ptr: 32-битный адрес камеры */
#endif
typedef struct Z50SensorCtx {
    unsigned char field_0x0;
    unsigned char field_0x1;
    unsigned char field_0x2;
    unsigned char field_0x3;
    unsigned char field_0x4;
    unsigned char field_0x5;
    unsigned char field_0x6;
    unsigned char field_0x7;
    unsigned char field_0x8;
    unsigned char field_0x9;
    unsigned char field_0xa;
    unsigned char field_0xb;
    unsigned char field_0xc;
    unsigned char field_0xd;
    unsigned char field_0xe;
    unsigned char field_0xf;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    RECON_PTR driver_blob;
    RECON_PTR blob2;
    unsigned char field_0x1c;
    unsigned char field_0x1d;
    unsigned char field_0x1e;
    unsigned char field_0x1f;
} Z50SensorCtx;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50SensorCtx[(sizeof(Z50SensorCtx) == 0x20) ? 1 : -1];
#endif
typedef struct Z50StageAreaDesc {
    RECON_PTR base;
    unsigned int count;
} Z50StageAreaDesc;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50StageAreaDesc[(sizeof(Z50StageAreaDesc) == 0x8) ? 1 : -1];
#endif
typedef struct Z50StageAreaDescT2 {
    RECON_PTR base;
    unsigned int count;
} Z50StageAreaDescT2;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50StageAreaDescT2[(sizeof(Z50StageAreaDescT2) == 0x8) ? 1 : -1];
#endif
typedef struct Z50StageAreaDescT3 {
    RECON_PTR base;
    unsigned int count;
} Z50StageAreaDescT3;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50StageAreaDescT3[(sizeof(Z50StageAreaDescT3) == 0x8) ? 1 : -1];
#endif
typedef struct Z50ResizerT1Record {
    unsigned int in_h;
    unsigned int in_w;
    unsigned char _pad_8[0x168];
    unsigned short out_w;
    unsigned short tail_in_w;
    unsigned short tail_a;
    unsigned char tail_s8;
    unsigned char tail_s;
} Z50ResizerT1Record;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50ResizerT1Record[(sizeof(Z50ResizerT1Record) == 0x178) ? 1 : -1];
#endif
typedef struct Z50ResizerT2Record {
    unsigned char field_0x0;
    unsigned char field_0x1;
    unsigned char field_0x2;
    unsigned char field_0x3;
    unsigned int phase_tune;
    unsigned char field_0x8;
    unsigned char field_0x9;
    unsigned char field_0xa;
    unsigned char field_0xb;
    unsigned char field_0xc;
    unsigned char field_0xd;
    unsigned char field_0xe;
    unsigned char field_0xf;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
    unsigned char field_0x18;
    unsigned char field_0x19;
    unsigned char field_0x1a;
    unsigned char field_0x1b;
    unsigned char field_0x1c;
    unsigned char field_0x1d;
    unsigned char field_0x1e;
    unsigned char field_0x1f;
    unsigned char field_0x20;
    unsigned char field_0x21;
    unsigned char field_0x22;
    unsigned char field_0x23;
    unsigned char field_0x24;
    unsigned char field_0x25;
    unsigned char field_0x26;
    unsigned char field_0x27;
    unsigned char field_0x28;
    unsigned char field_0x29;
    unsigned char field_0x2a;
    unsigned char field_0x2b;
    unsigned char field_0x2c;
    unsigned char field_0x2d;
    unsigned char field_0x2e;
    unsigned char field_0x2f;
    unsigned char field_0x30;
    unsigned char field_0x31;
    unsigned char field_0x32;
    unsigned char field_0x33;
    unsigned char field_0x34;
    unsigned char field_0x35;
    unsigned char field_0x36;
    unsigned char field_0x37;
    unsigned char field_0x38;
    unsigned char field_0x39;
    unsigned char field_0x3a;
    unsigned char field_0x3b;
    unsigned char field_0x3c;
    unsigned char field_0x3d;
    unsigned char field_0x3e;
    unsigned char field_0x3f;
    unsigned char field_0x40;
    unsigned char field_0x41;
    unsigned char field_0x42;
    unsigned char field_0x43;
    unsigned char field_0x44;
    unsigned char field_0x45;
    unsigned char field_0x46;
    unsigned char field_0x47;
    unsigned char field_0x48;
    unsigned char field_0x49;
    unsigned char field_0x4a;
    unsigned char field_0x4b;
    unsigned char field_0x4c;
    unsigned char field_0x4d;
    unsigned char field_0x4e;
    unsigned char field_0x4f;
    unsigned char field_0x50;
    unsigned char field_0x51;
    unsigned char field_0x52;
    unsigned char field_0x53;
    unsigned char field_0x54;
    unsigned char field_0x55;
    unsigned char field_0x56;
    unsigned char field_0x57;
    unsigned short out_h;
    unsigned char field_0x5a;
    unsigned char field_0x5b;
    unsigned char field_0x5c;
    unsigned char field_0x5d;
    unsigned char field_0x5e;
    unsigned char field_0x5f;
    unsigned char field_0x60;
    unsigned char field_0x61;
    unsigned char field_0x62;
    unsigned char field_0x63;
    unsigned short a;
    unsigned short num;
    unsigned short b;
    unsigned short den;
    unsigned char field_0x6c;
    unsigned char field_0x6d;
    unsigned char field_0x6e;
    unsigned char field_0x6f;
    unsigned char field_0x70;
    unsigned char field_0x71;
    unsigned char field_0x72;
    unsigned char field_0x73;
    unsigned char field_0x74;
    unsigned char field_0x75;
    unsigned char field_0x76;
    unsigned char field_0x77;
    unsigned char field_0x78;
    unsigned char field_0x79;
    unsigned char field_0x7a;
    unsigned char field_0x7b;
    unsigned char field_0x7c;
    unsigned char field_0x7d;
    unsigned char field_0x7e;
    unsigned char field_0x7f;
    unsigned char field_0x80;
    unsigned char field_0x81;
    unsigned char field_0x82;
    unsigned char field_0x83;
    unsigned char field_0x84;
    unsigned char field_0x85;
    unsigned char field_0x86;
    unsigned char field_0x87;
    unsigned char field_0x88;
    unsigned char field_0x89;
    unsigned char field_0x8a;
    unsigned char field_0x8b;
    unsigned char field_0x8c;
    unsigned char field_0x8d;
    unsigned char field_0x8e;
    unsigned char field_0x8f;
    unsigned char field_0x90;
    unsigned char field_0x91;
    unsigned char field_0x92;
    unsigned char field_0x93;
} Z50ResizerT2Record;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50ResizerT2Record[(sizeof(Z50ResizerT2Record) == 0x94) ? 1 : -1];
#endif
typedef struct Z50PtpSubcmdEntry {
    unsigned short code;
    unsigned char field_0x2;
    unsigned char field_0x3;
    unsigned int flags;
    unsigned char field_0x8;
    unsigned char field_0x9;
    unsigned char field_0xa;
    unsigned char field_0xb;
    unsigned int precondition;
    unsigned int begin;
    unsigned int data;
    unsigned int end;
} Z50PtpSubcmdEntry;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50PtpSubcmdEntry[(sizeof(Z50PtpSubcmdEntry) == 0x1c) ? 1 : -1];
#endif
typedef struct Z50BufferPoolEntry {
    unsigned char field_0x0;
    unsigned char field_0x1;
    unsigned char field_0x2;
    unsigned char field_0x3;
    unsigned int w1_base;
    unsigned int w2_pool_bytes;
    unsigned int w3_slot_bytes;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    unsigned int w5_count;
    unsigned char field_0x18;
    unsigned char field_0x19;
    unsigned char field_0x1a;
    unsigned char field_0x1b;
    unsigned int w7_desc_size;
    unsigned char field_0x20;
    unsigned char field_0x21;
    unsigned char field_0x22;
    unsigned char field_0x23;
    unsigned char field_0x24;
    unsigned char field_0x25;
    unsigned char field_0x26;
    unsigned char field_0x27;
    unsigned char field_0x28;
    unsigned char field_0x29;
    unsigned char field_0x2a;
    unsigned char field_0x2b;
    unsigned char field_0x2c;
    unsigned char field_0x2d;
    unsigned char field_0x2e;
    unsigned char field_0x2f;
    unsigned char field_0x30;
    unsigned char field_0x31;
    unsigned char field_0x32;
    unsigned char field_0x33;
    unsigned char field_0x34;
    unsigned char field_0x35;
    unsigned char field_0x36;
    unsigned char field_0x37;
    unsigned char field_0x38;
    unsigned char field_0x39;
    unsigned char field_0x3a;
    unsigned char field_0x3b;
    unsigned char field_0x3c;
    unsigned char field_0x3d;
    unsigned char field_0x3e;
    unsigned char field_0x3f;
    unsigned char field_0x40;
    unsigned char field_0x41;
    unsigned char field_0x42;
    unsigned char field_0x43;
    unsigned char field_0x44;
    unsigned char field_0x45;
    unsigned char field_0x46;
    unsigned char field_0x47;
    unsigned char field_0x48;
    unsigned char field_0x49;
    unsigned char field_0x4a;
    unsigned char field_0x4b;
    unsigned char field_0x4c;
    unsigned char field_0x4d;
    unsigned char field_0x4e;
    unsigned char field_0x4f;
    unsigned char field_0x50;
    unsigned char field_0x51;
    unsigned char field_0x52;
    unsigned char field_0x53;
    unsigned char field_0x54;
    unsigned char field_0x55;
    unsigned char field_0x56;
    unsigned char field_0x57;
    unsigned char field_0x58;
    unsigned char field_0x59;
    unsigned char field_0x5a;
    unsigned char field_0x5b;
    unsigned char field_0x5c;
    unsigned char field_0x5d;
    unsigned char field_0x5e;
    unsigned char field_0x5f;
    unsigned char field_0x60;
    unsigned char field_0x61;
    unsigned char field_0x62;
    unsigned char field_0x63;
    unsigned char field_0x64;
    unsigned char field_0x65;
    unsigned char field_0x66;
    unsigned char field_0x67;
} Z50BufferPoolEntry;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50BufferPoolEntry[(sizeof(Z50BufferPoolEntry) == 0x68) ? 1 : -1];
#endif
typedef struct Z50SensorModeRecord {
    unsigned char field_0x0;
    unsigned char field_0x1;
    unsigned char field_0x2;
    unsigned char field_0x3;
    unsigned char field_0x4;
    unsigned char field_0x5;
    unsigned char field_0x6;
    unsigned char field_0x7;
    unsigned char field_0x8;
    unsigned char field_0x9;
    unsigned char field_0xa;
    unsigned char field_0xb;
    unsigned char field_0xc;
    unsigned char field_0xd;
    unsigned char field_0xe;
    unsigned char field_0xf;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
    unsigned short height;
    unsigned char field_0x1a;
    unsigned char field_0x1b;
    unsigned char field_0x1c;
    unsigned char field_0x1d;
    unsigned char field_0x1e;
    unsigned char field_0x1f;
    unsigned char field_0x20;
    unsigned char field_0x21;
    unsigned char field_0x22;
    unsigned char field_0x23;
    unsigned char field_0x24;
    unsigned char field_0x25;
    unsigned char field_0x26;
    unsigned char field_0x27;
    unsigned char field_0x28;
    unsigned char field_0x29;
    unsigned char field_0x2a;
    unsigned char field_0x2b;
    unsigned char field_0x2c;
    unsigned char field_0x2d;
    unsigned char field_0x2e;
    unsigned char field_0x2f;
    unsigned char field_0x30;
    unsigned char field_0x31;
    unsigned char field_0x32;
    unsigned char field_0x33;
    unsigned char field_0x34;
    unsigned char field_0x35;
    unsigned char field_0x36;
    unsigned char field_0x37;
    unsigned short width;
    unsigned char field_0x3a;
    unsigned char field_0x3b;
    unsigned char field_0x3c;
    unsigned char field_0x3d;
    unsigned char field_0x3e;
    unsigned char field_0x3f;
    unsigned char field_0x40;
    unsigned char field_0x41;
    unsigned char field_0x42;
    unsigned char field_0x43;
    unsigned char field_0x44;
    unsigned char field_0x45;
    unsigned char field_0x46;
    unsigned char field_0x47;
    unsigned char field_0x48;
    unsigned char field_0x49;
    unsigned char field_0x4a;
    unsigned char field_0x4b;
    unsigned char field_0x4c;
    unsigned char field_0x4d;
    unsigned char field_0x4e;
    unsigned char field_0x4f;
} Z50SensorModeRecord;
#ifndef RECON_CC_CHECK
typedef char _chk_Z50SensorModeRecord[(sizeof(Z50SensorModeRecord) == 0x50) ? 1 : -1];
#endif
typedef struct T_CTSK {
    RECON_PTR exinf;
    unsigned int tskatr;
    RECON_PTR task;
    unsigned int itskpri;
    unsigned int stksz;
    unsigned int sstksz;
    RECON_PTR stkptr;
    RECON_PTR uatb;
    unsigned int lsid;
    unsigned int resid;
    unsigned int domid;
    unsigned int assprc;
    unsigned char field_0x30;
    unsigned char field_0x31;
    unsigned char field_0x32;
    unsigned char field_0x33;
    unsigned char field_0x34;
    unsigned char field_0x35;
    unsigned char field_0x36;
    unsigned char field_0x37;
} T_CTSK;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CTSK[(sizeof(T_CTSK) == 0x38) ? 1 : -1];
#endif
typedef struct T_CSEM {
    RECON_PTR exinf;
    unsigned int sematr;
    unsigned int isemcnt;
    unsigned int maxsem;
    unsigned int domid;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
    unsigned char field_0x18;
    unsigned char field_0x19;
    unsigned char field_0x1a;
    unsigned char field_0x1b;
} T_CSEM;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CSEM[(sizeof(T_CSEM) == 0x1c) ? 1 : -1];
#endif
typedef struct T_CFLG {
    RECON_PTR exinf;
    unsigned int flgatr;
    unsigned int iflgptn;
    unsigned int domid;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
} T_CFLG;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CFLG[(sizeof(T_CFLG) == 0x18) ? 1 : -1];
#endif
typedef struct T_CMBX {
    RECON_PTR exinf;
    unsigned int mbxatr;
    unsigned int domid;
    unsigned char field_0xc;
    unsigned char field_0xd;
    unsigned char field_0xe;
    unsigned char field_0xf;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
} T_CMBX;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CMBX[(sizeof(T_CMBX) == 0x14) ? 1 : -1];
#endif
typedef struct T_CMTX {
    RECON_PTR exinf;
    unsigned int mtxatr;
    unsigned int ceilpri;
    unsigned int domid;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
} T_CMTX;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CMTX[(sizeof(T_CMTX) == 0x18) ? 1 : -1];
#endif
typedef struct T_CMBF {
    RECON_PTR exinf;
    unsigned int mbfatr;
    unsigned int bufsz;
    unsigned int maxmsz;
    unsigned int domid;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
    unsigned char field_0x18;
    unsigned char field_0x19;
    unsigned char field_0x1a;
    unsigned char field_0x1b;
} T_CMBF;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CMBF[(sizeof(T_CMBF) == 0x1c) ? 1 : -1];
#endif
typedef struct T_CMPF {
    RECON_PTR exinf;
    unsigned int mpfatr;
    unsigned int mpfcnt;
    unsigned int blfsz;
    unsigned int domid;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
    unsigned char field_0x18;
    unsigned char field_0x19;
    unsigned char field_0x1a;
    unsigned char field_0x1b;
} T_CMPF;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CMPF[(sizeof(T_CMPF) == 0x1c) ? 1 : -1];
#endif
typedef struct T_CMPL {
    RECON_PTR exinf;
    unsigned int mplatr;
    unsigned int mplsz;
    unsigned int domid;
    unsigned char field_0x10;
    unsigned char field_0x11;
    unsigned char field_0x12;
    unsigned char field_0x13;
    unsigned char field_0x14;
    unsigned char field_0x15;
    unsigned char field_0x16;
    unsigned char field_0x17;
} T_CMPL;
#ifndef RECON_CC_CHECK
typedef char _chk_T_CMPL[(sizeof(T_CMPL) == 0x18) ? 1 : -1];
#endif

#endif /* RECON_TK_DEFS_H */
