#ifndef TFE_SYS_H
#define TFE_SYS_H

/*
 * Clean shared engine system / video / surface / path-table structs (TU 27 g03: 0x45b400..0x45e8a0).
 * Verified against game/PC.EXE disassembly and exact src/g27 units.
 * Unifies Screen, Surface, Drawable_t, Obj45d840 -> GfxSurface;
 *         VideoObj, Obj45c800, Obj45c880, Obj45c900 -> VideoObj (0x5ac B, g_00a86160).
 */

typedef struct PathEntry {
    char name[256];
    int id1;
    int id2;
    int used;
    int reserved;
} PathEntry;                    /* sizeof == 0x110 (40 entries = 0x2a80 B @ g_00a86858) */

typedef struct Block0x300 {
    unsigned int d[0xC0];
} Block0x300;                    /* sizeof == 0x300 */

typedef struct ClipInfo {
    char pad[0x594];
    int active;
} ClipInfo;

typedef struct GfxSurface {
    int pitch;                  /* +0x00 (stride) */
    int width;                  /* +0x04 (field_04 / w) */
    int height;                 /* +0x08 (field_08 / h) */
    unsigned char *bits;        /* +0x0c (field_0c / pixels) */
    unsigned int flags;         /* +0x10 (field_10 / format / depth) */
    int field_14;               /* +0x14 */
    int field_18;               /* +0x18 */
    int bpp;                    /* +0x1c (field_1c) */
    int pad20[3];               /* +0x20..+0x2b */
    int id;                     /* +0x2c (field_2c) */
    int pad30;                  /* +0x30 */
    ClipInfo *clip;             /* +0x34 */
} GfxSurface;

typedef struct VideoObj {
    GfxSurface *primary;        /* +0x000 (field_000 / field0) */
    GfxSurface *back;           /* +0x004 (field_004 / field4) */
    int mode_key;               /* +0x008 (field_008 / field8) */
    Block0x300 data;            /* +0x00c..+0x30b */
    void *field_30c;            /* +0x30c */
    char field_310[0x0c];       /* +0x310..+0x31b */
    void *field_31c;            /* +0x31c */
    unsigned int field_320;     /* +0x320 */
    unsigned char pad324[0x240];/* +0x324..+0x563 */
    int field_564;              /* +0x564 */
    void *field_568;            /* +0x568 */
    unsigned char pad56c[0x0c]; /* +0x56c..+0x577 */
    void *field_578;            /* +0x578 */
    int field_57c;              /* +0x57c */
    unsigned char pad580[0x2c]; /* +0x580..+0x5ab */
} VideoObj;                     /* sizeof == 0x5ac (0x16b dwords) */

#endif /* TFE_SYS_H */
