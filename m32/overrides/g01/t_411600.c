/* m32/overrides/g01/t_411600.c -- Anchor right-side sliding weapon card, wireframe icon, gauge, and ammo digits to the right edge in --aspect 16:9. */
extern int tfe_hal_aspect_width(int height);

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
    unsigned char clut0;    /* +0x0e */
    unsigned char pad0f;    /* +0x0f */
    short x1;               /* +0x10 */
    short y1;               /* +0x12 */
    unsigned char u1;       /* +0x14 */
    unsigned char v1;       /* +0x15 */
    unsigned char tpage0;   /* +0x16 */
    unsigned char pad17;    /* +0x17 */
    short x2;               /* +0x18 */
    short y2;               /* +0x1a */
    unsigned char u2;       /* +0x1c */
    unsigned char v2;       /* +0x1d */
    unsigned char pad1e0;   /* +0x1e */
    unsigned char pad1f;    /* +0x1f */
    short x3;               /* +0x20 */
    short y3;               /* +0x22 */
    unsigned char u3;       /* +0x24 */
    unsigned char v3;       /* +0x25 */
    unsigned short pad26;   /* +0x26 */
} POLY_FT4;                 /* 0x28 */

typedef struct DrawPacket {
    unsigned int tag;       /* +0x00 */
    unsigned int param04;   /* +0x04 */
    short x0, y0;           /* +0x08 */
    short x1, y1;           /* +0x0c */
    short x2, y2;           /* +0x10 */
    short x3, y3;           /* +0x14 */
} DrawPacket;               /* 0x18 */

typedef struct PanelA {
    unsigned char pad0[0x16];
    unsigned char f16;
    unsigned char f17;
    unsigned char f18;
    unsigned char pad19[0x43];
} PanelA;

typedef struct ModeObj {
    unsigned char pad[0x2f2];
    unsigned char mode;     /* +0x2f2 */
} ModeObj;

typedef struct GameState {
    unsigned int flags;     /* +0x00 */
    unsigned char pad04[0x40];
    short f44;              /* +0x44 */
    short f46;              /* +0x46 */
    short f48;              /* +0x48 */
} GameState;

typedef struct RenderCtx {
    unsigned char pad[0x218c];
    POLY_FT4 poly;          /* +0x218c */
} RenderCtx;

typedef union { int i; short s; } Reg16;
typedef union { int i; short s; } CtrlReg;
typedef union { int i; unsigned char b; } ByteReg;

extern Reg16 g_004b29c0;
extern Reg16 g_004b29c4;
extern ByteReg g_004b29c8;
extern unsigned char g_004b29cc;

extern int g_004c63cc;
extern int g_004c6538;
extern ModeObj *g_004c6560;

extern GameState *g_004b5c58;

extern POLY_FT4 *g_00a2d7cc;
extern void *g_00a2d7d4;
extern int g_00a2d7e4;
extern int g_00a2d7f8;
extern DrawPacket *g_00a2d808;
extern void *g_00a2d814;

extern int g_00a365dc;
extern unsigned short g_00a365ee;
extern ByteReg g_00a366d8;
extern unsigned char g_00a366db;
extern RenderCtx *g_00a3719c;
extern PanelA g_00a380c0;
extern unsigned short g_00a68fc0;
extern short g_00a68fc2;
extern CtrlReg g_00a68fc4;
extern int g_00a69008;
extern unsigned char g_00a6900a;
extern unsigned char g_00a6900b;

extern int __fastcall fn_448d60(int a, int b);
extern void __fastcall fn_4111d0(void *obj, unsigned char flag,
    unsigned char a04, unsigned char a08, unsigned char a0c,
    short a10, short a14, short a18, short a1c,
    unsigned char a20, unsigned char a24, unsigned char a28, unsigned char a2c,
    unsigned char a30, unsigned char a34, unsigned char a38, unsigned char a3c,
    short a40, short a44, void *a48);
extern void __fastcall fn_454d20(void *ot, void *p);
extern void __fastcall fn_4125f0(int count, int unused_edx, int y, int x, void *panel);

void __fastcall t_411600(void)
{
    int hud_pad;

    if (g_00a2d7e4 == 0x310)
        return;

    hud_pad = (tfe_hal_aspect_width(240) - 320) / 2;

    if ((fn_448d60(0, 0) & 1) && !(g_004b5c58->flags & 0x14042610)) {
        g_004b29c4.s -= 8;
        if (g_004b29c0.s > g_004b29c4.s)
            g_004b29c0.s = g_004b29c4.s;
        if (g_004b29c0.s < 0)
            g_004b29c0.s = 0;
        if (g_004b29c4.s < 0)
            g_004b29c4.s = 0;
        g_00a68fc4.s = (g_00a68fc4.i & ~0x10) | 8;
        g_004c63cc = g_004c6538;
    } else {
        g_004b29c4.s += 8;
        if (g_004b29c4.s > 0x50)
            g_004b29c4.s = 0x50;
        g_004b29c0.s += 8;
        if (g_004b29c0.s > 0x28)
            g_004b29c0.s = 0x28;
    }

    fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
        (short)(g_004b29c0.i + 0xF0 + hud_pad), 0xA0, (short)(g_004b29c0.i + 0x140 + hud_pad), 0xF0,
        0x40, 0x89, 0x7F, 0x89,
        0x40, 0xBF, 0x7F, 0xBF,
        g_00a365dc - 1, g_00a365ee, g_00a2d814);

    g_00a2d7cc++;
    g_00a2d7e4++;

    if (g_004c6560->mode >= 2) {
        if ((g_00a68fc0 == 0x15 || g_00a68fc0 == 1) &&
            g_00a366d8.b >= 2 && g_00a366d8.b <= 0xF0) {
            if (g_00a2d7f8 == 4)
                return;

            g_00a2d808->param04 = 0x28000040;
            g_00a2d808->x0 = (short)(0xF9 + hud_pad);
            g_00a2d808->x1 = (short)(0xFA + hud_pad);
            g_00a2d808->x2 = (short)(0xF9 + hud_pad);
            g_00a2d808->x3 = (short)(0xFA + hud_pad);
            g_00a2d808->y0 = 0xC0;
            g_00a2d808->y1 = 0xC0;
            g_00a2d808->y2 = 0xF0;
            g_00a2d808->y3 = 0xF0;
            fn_454d20(g_00a2d7d4, g_00a2d808);
            g_00a2d808++;
            g_00a2d7f8++;
            if (g_00a2d7f8 == 4)
                return;

            g_00a2d808->param04 = 0x28000040;
            g_00a2d808->x0 = (short)(0xFE + hud_pad);
            g_00a2d808->x1 = (short)(0xFF + hud_pad);
            g_00a2d808->x2 = (short)(0xFE + hud_pad);
            g_00a2d808->x3 = (short)(0xFF + hud_pad);
            g_00a2d808->y0 = 0xC0;
            g_00a2d808->y1 = 0xC0;
            g_00a2d808->y2 = 0xF0;
            g_00a2d808->y3 = 0xF0;
            fn_454d20(g_00a2d7d4, g_00a2d808);
            g_00a2d808++;
            g_00a2d7f8++;
            if (g_00a2d7f8 == 4)
                return;

            g_00a2d808->param04 = 0x28000040;
            g_00a2d808->x0 = (short)(0xF9 + hud_pad);
            g_00a2d808->x1 = (short)(0xFF + hud_pad);
            g_00a2d808->x2 = (short)(0xF9 + hud_pad);
            g_00a2d808->x3 = (short)(0xFF + hud_pad);
            g_00a2d808->y0 = 0xC0;
            g_00a2d808->y1 = 0xC0;
            g_00a2d808->y2 = 0xC1;
            g_00a2d808->y3 = 0xC1;
            fn_454d20(g_00a2d7d4, g_00a2d808);
            g_00a2d808++;
            g_00a2d7f8++;
            if (g_00a2d7f8 == 4)
                return;

            g_00a2d808->param04 = 0x28000040;
            g_00a2d808->x0 = (short)(0xF9 + hud_pad);
            g_00a2d808->x1 = (short)(0xFF + hud_pad);
            g_00a2d808->x2 = (short)(0xF9 + hud_pad);
            g_00a2d808->x3 = (short)(0xFF + hud_pad);
            g_00a2d808->y0 = 0xF0;
            g_00a2d808->y1 = 0xF0;
            g_00a2d808->y2 = 0xEF;
            g_00a2d808->y3 = 0xEF;
            fn_454d20(g_00a2d7d4, g_00a2d808);
            g_00a2d808++;
            g_00a2d7f8++;

            g_00a3719c->poly.code = 0x38;
            g_00a3719c->poly.x2 = (short)(0xFA + hud_pad);
            g_00a3719c->poly.x0 = (short)(0xFA + hud_pad);
            g_00a3719c->poly.x3 = (short)(0xFE + hud_pad);
            g_00a3719c->poly.x1 = (short)(0xFE + hud_pad);
            g_00a3719c->poly.y1 = 0xF0 - (g_00a366d8.i & 0xFF) / 5;
            g_00a3719c->poly.y0 = g_00a3719c->poly.y1;
            g_00a3719c->poly.y3 = 0xF0;
            g_00a3719c->poly.y2 = 0xF0;
            g_00a3719c->poly.r0 = g_00a366d8.b;
            g_00a3719c->poly.g0 = 0xF0 - g_00a366d8.b;
            g_00a3719c->poly.u0 = g_00a366d8.b;
            g_00a3719c->poly.v0 = 0xF0 - g_00a366d8.b;
            g_00a3719c->poly.pad1e0 = 0;
            g_00a3719c->poly.tpage0 = 0;
            g_00a3719c->poly.clut0 = 0;
            g_00a3719c->poly.b0 = 0;
            g_00a3719c->poly.v2 = 0x80;
            g_00a3719c->poly.u2 = 0x80;
            g_00a3719c->poly.v1 = 0x80;
            g_00a3719c->poly.u1 = 0x80;
            fn_454d20(g_00a2d7d4, &g_00a3719c->poly);
        }

        if (g_004c6560->mode < 2)
            return;
        if (g_00a366db == 0)
            return;
        if (g_00a2d7e4 == 0x310)
            return;

        fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
            (short)(0x126 + hud_pad), 0xC2, (short)(0x12C + hud_pad), 0xC8,
            0x75, 0x80, 0x7D, 0x80,
            0x75, 0x89, 0x7D, 0x89,
            g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
        if (g_00a2d7e4 == 0x310)
            return;

        if ((g_004b29c8.i & 0xFF) / 100 != 0) {
            fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
                (short)(0x125 + hud_pad), 0xC1, (short)(0x12D + hud_pad), 0xC9,
                0x75, 0x80, 0x7D, 0x80,
                0x75, 0x89, 0x7D, 0x89,
                g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        }
        g_00a2d7cc++;
        g_00a2d7e4++;
        if (g_00a2d7e4 == 0x310)
            return;

        if ((g_004b29c8.i & 0xFF) / 150 != 0) {
            fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
                (short)(0x124 + hud_pad), 0xC0, (short)(0x12E + hud_pad), 0xCA,
                0x75, 0x80, 0x7D, 0x80,
                0x75, 0x89, 0x7D, 0x89,
                g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        }
        g_00a2d7cc++;
        g_00a2d7e4++;
        if (g_00a2d7e4 == 0x310)
            return;

        if ((g_004b29c8.i & 0xFF) / 200 != 0) {
            fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
                (short)(0x123 + hud_pad), 0xBF, (short)(0x12F + hud_pad), 0xCB,
                0x75, 0x80, 0x7D, 0x80,
                0x75, 0x89, 0x7D, 0x89,
                g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        }
        g_00a2d7cc++;
        g_00a2d7e4++;

        if (g_004b29c8.b == 0xC8)
            g_004b29cc = 0xF8;
        if (g_004b29c8.b == 0x40)
            g_004b29cc = 0x08;
        g_004b29c8.b += g_004b29cc;
        return;
    }

    if (g_00a2d7e4 == 0x310)
        return;

    switch (g_00a68fc2) {
    case 0:
        fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
            (short)(g_004b29c4.i + 0xF8 + hud_pad), 0xA3, (short)(g_004b29c4.i + 0x11D + hud_pad), 0xC1,
            0x00, 0xC0, 0x24, 0xC0,
            0x00, 0xDC, 0x24, 0xDC,
            g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
        fn_4125f0(g_00a69008 & 0xFF, 8, 0x12A + hud_pad, 0xCC, &g_00a380c0);
        return;
    case 1:
        fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
            (short)(g_004b29c4.i + 0xF4 + hud_pad), 0xA3, (short)(g_004b29c4.i + 0x120 + hud_pad), 0xBB,
            0x52, 0xC0, 0x7F, 0xC0,
            0x52, 0xD6, 0x7F, 0xD6,
            g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
        fn_4125f0(g_004b5c58->f48, 0, 0x12A + hud_pad, 0xC0, &g_00a380c0);
        fn_4125f0(g_00a6900b, 8, 0x12A + hud_pad, 0xCC, &g_00a380c0);
        return;
    case 2:
        fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
            (short)(g_004b29c4.i + 0xF8 + hud_pad), 0xA3, (short)(g_004b29c4.i + 0x120 + hud_pad), 0xB9,
            0x25, 0xC0, 0x51, 0xC0,
            0x25, 0xD4, 0x51, 0xD4,
            g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
        fn_4125f0(g_004b5c58->f46, 0, 0x12A + hud_pad, 0xC0, &g_00a380c0);
        fn_4125f0(g_00a6900a, 8, 0x12A + hud_pad, 0xCC, &g_00a380c0);
        return;
    case 3:
        fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80,
            (short)(g_004b29c4.i + 0xF8 + hud_pad), 0xA3, (short)(g_004b29c4.i + 0x120 + hud_pad), 0xB7,
            0x00, 0xDD, 0x2E, 0xDD,
            0x00, 0xEF, 0x2E, 0xEF,
            g_00a365dc + 0x1F, g_00a365ee, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
        fn_4125f0(g_004b5c58->f44, 0, 0x12A + hud_pad, 0xC0, &g_00a380c0);
        return;
    }
}
