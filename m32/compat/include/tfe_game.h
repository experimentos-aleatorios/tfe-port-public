#ifndef TFE_GAME_H
#define TFE_GAME_H

/*
 * Clean shared game-core structs (g00 / TU 00..09 + TU 20).
 * Verified against game/PC.EXE disassembly and exact src/ units:
 *   - POLY_FT4 (0x28 B PlayStation-heritage textured quad; g_00a2d7cc)
 *   - GameState (g_004b5c58: flags @ +0x00, byte6 @ +0x06, byte15 @ +0x15,
 *                words18 @ +0x18, f44/46/48 @ +0x44)
 *   - Player (g_004c6560: f200/204/208 @ +0x200, mode @ +0x2f2)
 */

typedef struct Vec3s {
    short x;
    short y;
    short z;
} Vec3s;

typedef struct POLY_FT4 {
    unsigned int tag;       /* +0x00 */
    unsigned char r0;       /* +0x04 */
    unsigned char g0;       /* +0x05 */
    unsigned char b0;       /* +0x06 */
    unsigned char code;     /* +0x07 */
    short x0;               /* +0x08 */
    short y0;               /* +0x0a */
    unsigned char u0;       /* +0x0c */
    unsigned char v0;       /* +0x0d */
    union {
        unsigned short clut;
        struct { unsigned char clut0; unsigned char pad0f; } cb;
    } u_clut;               /* +0x0e */
    short x1;               /* +0x10 */
    short y1;               /* +0x12 */
    unsigned char u1;       /* +0x14 */
    unsigned char v1;       /* +0x15 */
    union {
        unsigned short tpage;
        struct { unsigned char tpage0; unsigned char pad17; } tb;
    } u_tpage;              /* +0x16 */
    short x2;               /* +0x18 */
    short y2;               /* +0x1a */
    unsigned char u2;       /* +0x1c */
    unsigned char v2;       /* +0x1d */
    union {
        unsigned short pad1e;
        struct { unsigned char pad1e0; unsigned char pad1f; } pb;
    } u_pad1e;              /* +0x1e */
    short x3;               /* +0x20 */
    short y3;               /* +0x22 */
    unsigned char u3;       /* +0x24 */
    unsigned char v3;       /* +0x25 */
    unsigned short pad26;   /* +0x26 */
} POLY_FT4;                 /* sizeof == 0x28 */

/* Global game state struct pointed to by g_004b5c58 */
typedef struct GameState {
    union {
        struct {
            unsigned int flags;         /* +0x00 */
            unsigned char field_04;     /* +0x04 */
            unsigned char field_05;     /* +0x05 */
            unsigned char byte6;        /* +0x06 */
            unsigned char field_07;     /* +0x07 */
            unsigned short field_08;    /* +0x08 */
            unsigned short field_0a;    /* +0x0a */
            unsigned short field_0c;    /* +0x0c */
            unsigned char pad0e[4];     /* +0x0e */
            unsigned short field_12;    /* +0x12 */
            unsigned char flag14;       /* +0x14 (t_44d7b0) */
            unsigned char byte15;       /* +0x15 (t_43af40, t_44d840) */
            unsigned char field_16;     /* +0x16 */
            unsigned char field_17;     /* +0x17 */
            union {
                short inv[36];          /* +0x18..+0x5f (t_4343f0, t_434830) */
                unsigned short words18[36]; /* +0x18..+0x5f (t_412130, t_4124d0, t_434930) */
                struct {
                    unsigned char pad18[0x0c]; /* +0x18 */
                    short f24;          /* +0x24 */
                    unsigned char pad26[0x04]; /* +0x26 */
                    short f2a;          /* +0x2a */
                    unsigned char pad2c[0x0e]; /* +0x2c */
                    unsigned short f3a; /* +0x3a */
                    unsigned short f3c; /* +0x3c */
                    unsigned short f3e; /* +0x3e */
                    unsigned short f40; /* +0x40 */
                    unsigned short pad42; /* +0x42 */
                    short f44;          /* +0x44 (t_411600) */
                    short f46;          /* +0x46 */
                    short f48;          /* +0x48 */
                    unsigned char pad4a[0x0c]; /* +0x4a */
                    short field56;      /* +0x56 (t_44d7b0) */
                    unsigned char pad58[0x08]; /* +0x58..+0x5f */
                };
            };
            unsigned char field_60;     /* +0x60 (t_44d840) */
            unsigned char field_61;     /* +0x61 */
            unsigned char field_62;     /* +0x62 */
            unsigned char field_63;     /* +0x63 */
            unsigned int flags64;       /* +0x64 (t_44d7e0) */
            unsigned short field_68;    /* +0x68 (t_44d840) */
        };
        short words[0x2c];              /* +0x00..+0x57 (t_44d7b0 clears 0x0d..0x29) */
    };
} GameState;

typedef struct ScaleParam {
    short s0;                           /* +0x00 */
    short pad02;
    short s4;                           /* +0x04 */
    short flag6;                        /* +0x06 */
} ScaleParam;

struct Item44ce00;
struct SceneNode;

/* Player / actor state (g_004c6560, g_00a2d660[], g_00a2fac0[0], g_00a30b5c[], g_00a371f4) */
typedef struct PlayerState {
    unsigned char pad00[0x0c];          /* +0x000 */
    int f0c;                            /* +0x00c */
    int f10;                            /* +0x010 */
    struct Item44ce00 *target_14;       /* +0x014 */
    union {
        int field18;                    /* +0x018 */
        struct PlayerState *target_18;  /* +0x018 */
    };
    unsigned char pad1c[0x04];          /* +0x01c */
    struct SceneNode *root;             /* +0x020 */
    void *field_24;                     /* +0x024 */
    int field_28;                       /* +0x028 */
    void *sub_2c;                       /* +0x02c */
    union {
        struct {
            void *arr_30[48];           /* +0x030..+0x0ef */
            short slot[0x30];           /* +0x0f0..+0x14f */
        };
        struct {
            unsigned char pad30_ee[0xbe]; /* +0x030..+0x0ed */
            short flags_ee[0x31];       /* +0x0ee..+0x14f */
        };
        struct {
            void *field_30;             /* +0x030 */
            unsigned char pad34[0x1c];  /* +0x034 */
            void *field_50;             /* +0x050 */
            void *field_54;             /* +0x054 */
            unsigned char pad58[0x08];  /* +0x058 */
            void *field_60;             /* +0x060 */
            void *field_64;             /* +0x064 */
            unsigned char pad68[0x3c];  /* +0x068 */
            void *field_a4;             /* +0x0a4 */
            void *field_a8;             /* +0x0a8 */
        };
    };
    unsigned char pad150[0x98];         /* +0x150 */
    int d1e8;                           /* +0x1e8 */
    unsigned char pad1ec[0x0c];         /* +0x1ec */
    void *model1f8;                     /* +0x1f8 */
    void *model1fc;                     /* +0x1fc */
    int f200;                           /* +0x200 (x / vel_x) */
    int f204;                           /* +0x204 (y) */
    int f208;                           /* +0x208 (z / vel_z) */
    unsigned char pad20c[0x0c];         /* +0x20c */
    unsigned short w218;                /* +0x218 */
    unsigned short w21a;                /* +0x21a */
    unsigned short w21c;                /* +0x21c */
    unsigned short w21e;                /* +0x21e */
    unsigned short w220;                /* +0x220 */
    unsigned short w222;                /* +0x222 */
    unsigned short w224;                /* +0x224 */
    unsigned char pad226[0x0a];         /* +0x226 */
    ScaleParam sp;                      /* +0x230 */
    unsigned char pad238[0x04];         /* +0x238 */
    unsigned short *f23c;               /* +0x23c */
    unsigned short *f240;               /* +0x240 */
    unsigned char pad244[0x04];         /* +0x244 */
    unsigned int flags248;              /* +0x248 */
    unsigned int flags24c;              /* +0x24c */
    unsigned int flags250;              /* +0x250 */
    int f254;                           /* +0x254 */
    unsigned char pad258[0x10];         /* +0x258 */
    int result_268;                     /* +0x268 */
    unsigned char pad26c[0x04];         /* +0x26c */
    int field_270;                      /* +0x270 */
    unsigned char pad274[0x08];         /* +0x274 */
    int timer_27c;                      /* +0x27c */
    int f280;                           /* +0x280 */
    unsigned char pad284[0x08];         /* +0x284 */
    int f28c;                           /* +0x28c */
    unsigned char pad290[0x04];         /* +0x290 */
    union {
        unsigned int flags294;          /* +0x294 */
        struct {
            unsigned int bf294_lo : 11;
            unsigned int f294_bits : 2;
            unsigned int bf294_hi : 19;
        };
    };
    unsigned int flags298;              /* +0x298 */
    unsigned short w29c;                /* +0x29c */
    unsigned short w29e;                /* +0x29e */
    unsigned char pad2a0[0x16];         /* +0x2a0 */
    short w2b6;                         /* +0x2b6 */
    unsigned short w2b8;                /* +0x2b8 */
    unsigned short pad_2ba;             /* +0x2ba */
    short idx_2bc;                      /* +0x2bc */
    short idx_2be;                      /* +0x2be */
    short pad_2c0;                      /* +0x2c0 */
    short word_2c2;                     /* +0x2c2 */
    short w2c4;                         /* +0x2c4 */
    unsigned char pad2c6[0x0c];         /* +0x2c6 */
    short w2d2;                         /* +0x2d2 */
    short w2d4;                         /* +0x2d4 */
    short f2d6;                         /* +0x2d6 */
    short f2d8;                         /* +0x2d8 */
    unsigned char pad2da[0x06];         /* +0x2da */
    unsigned short word2e0;             /* +0x2e0 */
    unsigned short word2e2;             /* +0x2e2 */
    unsigned short word2e4;             /* +0x2e4 */
    unsigned short word2e6;             /* +0x2e6 */
    unsigned short w2e8;                /* +0x2e8 */
    unsigned char pad2ea[0x03];         /* +0x2ea */
    unsigned char counter2ed;           /* +0x2ed */
    unsigned char pad2ee[0x03];         /* +0x2ee */
    unsigned char b2f1;                 /* +0x2f1 */
    unsigned char mode;                 /* +0x2f2 (id2f2 / byte_2F2) */
    unsigned char b2f3;                 /* +0x2f3 */
    unsigned char b2f4;                 /* +0x2f4 */
    unsigned char b2f5;                 /* +0x2f5 */
    unsigned char pad_2f6;              /* +0x2f6 */
    unsigned char byte_2f7;             /* +0x2f7 */
    unsigned char pad2f8[0x02];         /* +0x2f8 */
    unsigned char f2fa;                 /* +0x2fa */
    unsigned char pad2fb[0x05];         /* +0x2fb */
    unsigned char b300;                 /* +0x300 */
    unsigned char b301;                 /* +0x301 */
    unsigned char byte_302;             /* +0x302 */
    unsigned char b303;                 /* +0x303 */
    unsigned char b304;                 /* +0x304 */
    unsigned char key305;               /* +0x305 */
    unsigned char prev306;              /* +0x306 */
    unsigned char b307;                 /* +0x307 */
    unsigned char prev308;              /* +0x308 */
    unsigned char key309;               /* +0x309 */
    unsigned char byte_30a;             /* +0x30a */
    unsigned char b30b;                 /* +0x30b */
    unsigned char pad30c[0x18];         /* +0x30c */
    unsigned int f324;                  /* +0x324 */
    unsigned int f328;                  /* +0x328 */
    unsigned int f32c;                  /* +0x32c */
    unsigned int f330;                  /* +0x330 */
} PlayerState;

typedef union TfeReg16 {
    int i;
    short s;
    unsigned short u;
} TfeReg16;

typedef union TfeByteReg {
    int i;
    unsigned char b;
} TfeByteReg;

#endif /* TFE_GAME_H */
