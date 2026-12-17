#ifndef TFE_ENTITY_H
#define TFE_ENTITY_H

/*
 * Clean shared gameplay / HUD / panel / combo structs (TUs 14..18 / g01: 0x430580..0x438150).
 * Verified against game/PC.EXE disassembly and exact src/g14..g18 units.
 * Reuses GameState, PlayerState, WorldItem, WorldCell, SceneNode from tfe_game.h & tfe_scene.h.
 */

#include "tfe_scene.h"

typedef short s16;
typedef int s32;

typedef struct PanelA {
    unsigned char pad0[0x16];   /* +0x00 */
    unsigned char f16;          /* +0x16 */
    unsigned char f17;          /* +0x17 */
    unsigned char f18;          /* +0x18 */
    unsigned char pad19[0x43];  /* +0x19..+0x5b */
} PanelA;                       /* sizeof == 0x5c */

typedef struct Buf {
    int a;
    int b;
    short w;
    short h;
    int pad;
} Buf;                          /* sizeof == 0x10 */

typedef struct Table16 {
    short val;
    unsigned char pad[14];
} Table16;                      /* sizeof == 0x10 (g_00a362d4[]) */

typedef struct Slot32 {
    unsigned int field_00;
    unsigned char pad04[0x1c];
} Slot32;                       /* sizeof == 0x20 (g_00a30c00[]) */

typedef struct HudFlags {
    short flags;
    short pad_02;
} HudFlags;                     /* g_00a68fc4 */

typedef struct MenuEntry434c90 {
    unsigned char data[0x10];
} MenuEntry434c90;              /* g_004b5728[] */

typedef struct ComboState {
    int buttons;                /* +0x00 (g_00a37220) */
    short bit_count;            /* +0x04 (g_00a37224) */
    short active;               /* +0x06 (g_00a37226) */
    short pending;              /* +0x08 (g_00a37228) */
    short cur_idx;              /* +0x0a (g_00a3722a) */
    short match_idx;            /* +0x0c (g_00a3722c) */
    short prev_move;            /* +0x0e (g_00a3722e) */
    short next_move;            /* +0x10 (g_00a37230) */
    short step;                 /* +0x12 (g_00a37232) */
    short ready;                /* +0x14 (g_00a37234) */
    short state;                /* +0x16 (g_00a37236) */
    short count;                /* +0x18 (g_00a37238) */
} ComboState;

typedef struct Ent409070 {
    unsigned char pad000[0x250];
    unsigned int active;        /* +0x250 */
    unsigned char pad254[0x14];
    int result;                 /* +0x268 */
    unsigned char pad26c[0x28];
    unsigned int flags;         /* +0x294 */
    unsigned int state;         /* +0x298 */
    unsigned char pad29c[0x24];
    short counter;              /* +0x2c0 */
    unsigned char pad2c2[0x30];
    unsigned char mode;         /* +0x2f2 */
    unsigned char pad2f3[0x0f];
    unsigned char prev302;      /* +0x302 */
    unsigned char src303;       /* +0x303 */
    unsigned char pad304;       /* +0x304 */
    unsigned char cur305;       /* +0x305 */
    unsigned char src306;       /* +0x306 */
    unsigned char pad307;       /* +0x307 */
    unsigned char src308;       /* +0x308 */
    unsigned char cur309;       /* +0x309 */
    unsigned char cur30a;       /* +0x30a */
    unsigned char src30b;       /* +0x30b */
} Ent409070;

typedef struct ListNode4 {
    struct ListNode4 *head;
    int reserved;
    struct ListNode4 *alt;
    struct ListNode4 *tail;
} ListNode4;

typedef struct StatusBits {
    unsigned int reserved0 : 6;
    unsigned int pending : 1;
    unsigned int done : 1;
    unsigned int reserved1 : 24;
} StatusBits;

#endif /* TFE_ENTITY_H */
