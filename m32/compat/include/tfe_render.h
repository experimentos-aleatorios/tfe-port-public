#ifndef TFE_RENDER_H
#define TFE_RENDER_H

/*
 * Clean shared 3D / rendering geometry & vertex structs (TU 27 / TU 02..08).
 * Verified against game/PC.EXE disassembly and exact src/ units.
 */

typedef struct SVector {
    short vx;
    short vy;
    short vz;
    short pad;
} SVector;

typedef struct Vec3 {
    float x;
    float y;
    float z;
} Vec3;

/* Shared 0x28-byte projected vertex in g_005d9410 pool (TU 27 g07: t_45ef80/t_45f2c0) */
typedef struct VVert {
    float x;        /* +0x00 screen x */
    float y;        /* +0x04 screen y */
    float z;        /* +0x08 screen z / scale */
    Vec3 pos;       /* +0x0c..+0x14 camera-space (x, y, z) */
    int f18;        /* +0x18 */
    int f1c;        /* +0x1c */
    int clip;       /* +0x20 viewport clip flags */
    int f24;        /* +0x24 */
} VVert;            /* sizeof == 0x28 */

typedef struct ProjIn {
    int x;
    int y;
    int z;
} ProjIn;

/* 2D integer rectangle (TU 27 g09 RenderPage) */
typedef struct Rect2D {
    int x0;
    int y0;
    int x1;
    int y1;
} Rect2D;

#endif /* TFE_RENDER_H */
