#ifndef TFE_SCENE_H
#define TFE_SCENE_H

/*
 * Clean shared scene-graph, matrix, cell, and input-script structs (TU 25 / g02).
 * Verified against game/PC.EXE disassembly and exact src/g25 units.
 */

#include "tfe_game.h"
#include "tfe_render.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short i16;
typedef int i32;

typedef struct Item44ce00 {
    void *obj_00;               /* +0x00 (ObjA * / Sprite *) */
    int field_04;               /* +0x04 */
    unsigned char pad_08[0x04]; /* +0x08 */
    short x_0c;                 /* +0x0c (sx) */
    short y_0e;                 /* +0x0e (sy) */
    short z_10;                 /* +0x10 (sz) */
    unsigned char pad_12[0x0c]; /* +0x12 */
    short id_1e;                /* +0x1e */
    unsigned char pad_20[0x04]; /* +0x20 */
    unsigned int flags_24;      /* +0x24 */
    unsigned char flags_28;     /* +0x28 */
    unsigned char pad_29[3];    /* +0x29 */
    unsigned char flags_2c;     /* +0x2c */
    unsigned char count_2d;     /* +0x2d */
    unsigned char pad_2e[4];    /* +0x2e */
    unsigned short entries[1];  /* +0x32 */
    unsigned char pad_34[0x2be];/* +0x34..+0x2f1 */
    unsigned char field_2f2;    /* +0x2f2 */
} Item44ce00;
typedef Item44ce00 WorldItem;

/* 36-byte world cell / anim record (g_00a2fa00) */
typedef struct WorldCell {
    unsigned int field_00;      /* +0x00 (t_44d580 tests [index*9] & 0x8000; AnimInfo.field0/flags) */
    unsigned int flags;         /* +0x04 */
    unsigned char pad_08;       /* +0x08 */
    unsigned char byte_09;      /* +0x09 (AnimInfo.byte09) */
    short sx;                   /* +0x0a (AnimInfo.fieldA) */
    short sz;                   /* +0x0c (AnimInfo.fieldC) */
    unsigned char pad_0e[0x16]; /* +0x0e..+0x23 */
} WorldCell;                    /* sizeof == 0x24 (36 B) */

/* 4-byte demo/script command stream entry (g_004c652c) */
typedef struct CmdEntry {
    unsigned short w0;
    unsigned char b2;
    unsigned char b3;
} CmdEntry;                     /* sizeof == 4 */

typedef struct Flags16 {
    short flags;
    short pad_02;
} Flags16;

/* 16-byte draw/point-list entry (g_00a36698) */
typedef struct Entry16 {
    int x;
    int y;
    int z;
    short w;
    short pad;
} Entry16;                      /* sizeof == 0x10 */

typedef struct PsxRect {
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
} PsxRect;

typedef struct QuadRect16 {
    short v[8];
} QuadRect16;

/* PSX-heritage fixed-point 3x3 rotation matrix (g_00546bd8) */
typedef struct Mat3x3s {
    short m[3][3];
} Mat3x3s;

/* PSX-heritage GTE MATRIX (0x20 B) */
typedef struct MATRIX {
    short m[3][3];              /* +0x00 */
    short pad;                  /* +0x12 */
    int t[3];                   /* +0x14 */
} MATRIX;                       /* sizeof == 0x20 */

/* GTE projection scratchpad (g_00546b7c) */
typedef struct CameraProj {
    short x, y, z, pad;         /* +0x00 */
    int rx, ry, rz;             /* +0x08 */
} CameraProj;

typedef struct NodeFlags {
    unsigned char pad0[5];
    unsigned char bits;         /* +0x05: bit 0x02 = active/draw */
} NodeFlags;

typedef struct SceneNode {
    int field_00;               /* +0x00 */
    struct SceneNode *next;     /* +0x04 */
    int field_08;               /* +0x08 */
    struct SceneNode *child;    /* +0x0c */
    SVector vec10;              /* +0x10 */
    MATRIX xf;                  /* +0x18 (m[3][3] @ +0x18, t[3] @ +0x2c) */
    NodeFlags *flags;           /* +0x38 */
    void *field_3c;             /* +0x3c */
    unsigned char pad40[4];     /* +0x40 */
    short f44;                  /* +0x44 */
    unsigned char key46;        /* +0x46 */
    unsigned char pad47;        /* +0x47 */
    short f48;                  /* +0x48 */
    short pad4a;                /* +0x4a */
    short f4c;                  /* +0x4c */
} SceneNode;

typedef struct TreeWalkCtx {
    int field_00;               /* +0x00 */
    SceneNode *node;            /* +0x04 */
    short *data;                /* +0x08 */
} TreeWalkCtx;

typedef struct StackEnt {
    MATRIX *mat;                /* +0x00 */
    MATRIX *mat2;               /* +0x04 */
    SceneNode *node;            /* +0x08 */
} StackEnt;

#endif /* TFE_SCENE_H */
