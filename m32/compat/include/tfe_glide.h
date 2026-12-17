#ifndef TFE_GLIDE_H
#define TFE_GLIDE_H

/*
 * Clean shared 3dfx Glide / rasterizer structs (g20 / TU 81+82: 0x47e470..0x4817d0).
 * Verified against game/PC.EXE disassembly and exact src/g81 + src/g82 units:
 *   - GlideSlotDesc / GlideBufEntry (0x10 B) / GlideBufArena (0x20 B)
 *   - GrVertex (60 B = 0x3c B 3dfx Glide vertex in g_007bdf00[])
 *   - GlideDrawItem (20 B = 0x14 B batch descriptor in g_008adf00[])
 *   - GlideVert (0x28 B projected vertex: Obj / Slot / VVert)
 */

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct GlideSlotDesc {
    int field0;
    int field4;
    int field8;
    int fieldC;
} GlideSlotDesc;

typedef struct GlideBufEntry {
    union {
        GlideSlotDesc *desc;
        int field_00;
    } u0;                   /* +0x00 */
    int offset;             /* +0x04 (field4) */
    unsigned int size;      /* +0x08 (handle) */
    int active;             /* +0x0c (fieldC) */
} GlideBufEntry;            /* sizeof == 0x10 */

typedef struct GlideBufArena {
    int field_00;           /* +0x00 */
    unsigned int base;      /* +0x04 */
    unsigned int end;       /* +0x08 */
    unsigned int count;     /* +0x0c (capacity) */
    unsigned int active;    /* +0x10 (activeCount / pad_10) */
    unsigned int cursor;    /* +0x14 (field14) */
    GlideBufEntry *entries; /* +0x18 (slots / field_18) */
    int field_1c;           /* +0x1c */
} GlideBufArena;            /* sizeof == 0x20 */

/* 3dfx Glide GrVertex (60 B, g_007bdf00[]) */
typedef struct GrVertex {
    float x;                /* +0x00 */
    float y;                /* +0x04 */
    union {
        float f;
        int i;
    } z;                    /* +0x08 (z / w / z0 / zero) */
    float r;                /* +0x0c */
    float g;                /* +0x10 */
    float b;                /* +0x14 */
    float s0;               /* +0x18 (z1 / scale0 / ooz) */
    float alpha;            /* +0x1c (z2 / a) */
    float s1;               /* +0x20 (z3 / scale1 / oow) */
    float u;                /* +0x24 (t0 / sow) */
    float v;                /* +0x28 (t1 / tow) */
    float z4;               /* +0x2c (t2 / tmu oow) */
    int pad30[3];           /* +0x30..+0x3b */
} GrVertex;                 /* sizeof == 0x3c (60 B) */

typedef struct GlideDrawItem {
    int field_0;            /* +0x00 */
    int flags;              /* +0x04 */
    int field_8;            /* +0x08 */
    int count;              /* +0x0c */
    int base_idx;           /* +0x10 */
} GlideDrawItem;            /* sizeof == 0x14 (20 B) */

typedef struct GlideVert {
    float x;                /* +0x00 */
    float y;                /* +0x04 */
    float z;                /* +0x08 */
    float f0c;              /* +0x0c */
    float f10;              /* +0x10 */
    float alpha;            /* +0x14 (f14) */
    float u;                /* +0x18 (f18) */
    float v;                /* +0x1c (f1c) */
    unsigned int mask20;    /* +0x20 (clip / f20) */
    union {
        int f24;
        struct { unsigned char r, g, b, pad27; } rgb;
    } tail;                 /* +0x24 */
} GlideVert;                /* sizeof == 0x28 */

typedef struct QuadPrim {
    u32 tag;
    u8 r0, g0, b0, code;
    u32 v0;
    u8 u0, uv0;
    u16 clut;
    u32 v1;
    u8 u1, uv1;
    u16 tpage;
    u32 v2;
    u8 u2, uv2;
    u16 pad1;
    u32 v3;
    u8 u3, uv3;
    u16 pad2;
} QuadPrim;

#endif /* TFE_GLIDE_H */
