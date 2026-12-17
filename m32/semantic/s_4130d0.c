/* Imported semantic C from tfe-decomp-work/probes/screen_4130d0/BEST_DRAFT.c */
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/* PORT NOTES:
 * Target: PC.EXE VA 0x004130d0 (2416 B span, TU 10, GAME).
 * HUD gauge renderer: __fastcall(a = ecx, b = edx) + 2 stack args, ret 8.
 * FPO frame sub esp,8 == short vec[4] sprite entry for fn_424b60.
 * Dispatches on game state g_004c6558 (9 / 5 / 13 / 8) then draws
 * POLY_FT4 quads through fn_4111d0 while advancing the packet cursor
 * g_00a2d7cc and packet count g_00a2d7e4.
 */
typedef struct POLY_FT4 {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1e;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad26;
} POLY_FT4;

typedef struct ObjA {
    char pad00[0x16];
    unsigned char field16;
    char pad17;
    unsigned char field18;
} ObjA;

typedef struct Inner64B8 {
    char pad00[0x24];
    short field24;
} Inner64B8;

typedef struct Sub64B8 {
    unsigned int flags;    /* +0x00 */
    char pad04[0x40 - 0x04];
    unsigned short field40; /* +0x40 */
    char pad42[0x56 - 0x42];
    unsigned short field56; /* +0x56 */
} Sub64B8;

typedef struct SpriteRef {
    Inner64B8 *inner;      /* +0x00 */
    char pad04[0x0c - 0x04];
    short field0c;         /* +0x0c */
    short field0e;
    short field10;         /* +0x10 */
} SpriteRef;

typedef struct Actor {
    char pad00[0x200];
    int field200;          /* +0x200 */
    int field204;          /* +0x204 */
    int field208;          /* +0x208 */
    char pad20c[0x254 - 0x20c];
    int field254;          /* +0x254 */
    char pad258[0x2f2 - 0x258];
    unsigned char type_2f2; /* +0x2f2 */
} Actor;

typedef struct StatEntry {
    short max_hp;          /* +0x00 */
    char pad02[0x0e];
} StatEntry;

typedef union HudFlags {
    unsigned int flags;    /* 32-bit flag word */
    unsigned char b[4];    /* individual bytes */
} HudFlags;

extern void __fastcall fn_4111d0(void *obj, unsigned char flag,
    unsigned char a04, unsigned char a08, unsigned char a0c,
    short a10, short a14, short a18, short a1c,
    unsigned char a20, unsigned char a24, unsigned char a28, unsigned char a2c,
    unsigned char a30, unsigned char a34, unsigned char a38, unsigned char a3c,
    short a40, short a44, void *a48);
extern void __fastcall fn_411290(void);
extern void __fastcall fn_411600(void);
extern void __fastcall fn_4126d0(int val, int a2, int a3, int a4, short a5);
extern unsigned char __fastcall fn_412e00(int a, int b);
extern void __fastcall fn_412f30(int angle);
extern short __fastcall fn_41ad00(Actor *owner);
extern int __fastcall fn_41ae90(int dx, int dy);
extern void *__fastcall fn_424b60(void *obj, int type, int a, int b);
extern void __fastcall fn_42e740(int slot, int a, int b, int c);
extern void __fastcall fn_42f560(Actor *self, int v, unsigned int mask);

extern Sub64B8 *g_004b5c58;
extern SpriteRef *g_004c64b8;
extern int tfe_hal_aspect_width(int height);
extern int g_004c6538;
extern unsigned short g_004c6558;
extern Actor *g_004c6560;
extern POLY_FT4 *g_00a2d7cc;
extern void *g_00a2d7d4;
extern int g_00a2d7e4;
extern ObjA **g_00a312e4[];
extern StatEntry g_00a362d4[];
extern unsigned int g_00a365dc;
extern unsigned short g_00a365de;
extern unsigned short g_00a365ec;
extern unsigned short g_00a365ee;
extern unsigned short g_00a365f0;
extern unsigned short g_00a36606;
extern short g_00a37c40;
extern HudFlags g_00a68fc4;
extern short g_00a68fe4;
extern short g_00a68fe6;
extern int g_00a6900c;

void __fastcall t_4130d0(int a, int b, int s1, int s2)
{
    short vec[4];
    short q;
    int blink;
    short bx;
    short f;
    int hud_pad = (tfe_hal_aspect_width(240) - 320) / 2;

    fn_411290();
    fn_411600();

    if (g_004c6558 == 9) {
        if (g_004c64b8 != 0) {
            ObjA **slot = g_00a312e4[g_004c64b8->inner->field24];
            int v;
            int ang;
            if (g_004b5c58->flags & 0x2800000)
                v = (*slot)->field16;
            else
                v = (*slot)->field16 + 0x3c;

            v -= (*slot)->field18;
            fn_4126d0(v / 10, 0x10a + hud_pad, 0x10, 0xc, g_00a365ee);
            {
                SpriteRef *s = g_004c64b8;
                Actor *p = g_004c6560;
                ang = fn_41ae90(s->field0c - (p->field200 >> 8),
                                s->field10 - (p->field208 >> 8));
            }
            if (ang > 0x800) {
                ang -= 0x1000;
            }
            ang -= fn_41ad00(g_004c6560) >> 4;
            fn_412f30(ang << 4);
        }
    }

    if (g_004c6558 == 5) {
        unsigned int f = g_004b5c58->flags;
        int cxv;

        if (f & 0x800000) {
            cxv = 0x12c;
        } else {
            cxv = (f & 0x2000000) ? 0x168 : 0x1a4;
        }
        fn_4126d0(cxv - (g_004c6538 - g_00a6900c) / 1000,
                  0x10a + hud_pad, 0x10, 0xc, g_00a365ee);
    }

    if (g_004c6558 == 13) {
        unsigned int f = g_004b5c58->flags;
        int cxv;

        if (f & 0x800000) {
            cxv = 0x168;
        } else {
            cxv = (f & 0x2000000) ? 0x1a4 : 0x1e0;
        }
        fn_4126d0(cxv - (g_004c6538 - g_00a6900c) / 1000,
                  0x10a + hud_pad, 0x10, 0xc, g_00a365ee);
    }

    if (g_004c6558 == 8) {
        if (g_00a6900c != 0) {
            fn_4126d0(0x1e - (g_004c6538 - g_00a6900c) / 1000,
                      0x10a + hud_pad, 0x10, 0xc, g_00a365ee);
            if ((g_004c6538 - g_00a6900c) / 1000 > 0x1e) {
                g_00a6900c = 0;
                if (g_004b5c58->field40 != 0) {
                    vec[0] = (short)(-g_004c6560->field200 >> 8);
                    vec[1] = (short)(-g_004c6560->field204 >> 4);
                    vec[2] = (short)(g_004c6560->field208 >> 8);
                    fn_424b60(vec, 0x25, g_004c6560->field254, 0);
                    fn_424b60(vec, 0x24, 0x808080, 0);
                    fn_42e740(g_00a37c40, 0x2666, 2, 0);
                    g_004b5c58->field40 = 0;
                    fn_42f560(g_004c6560, 0x12, 0x100000);
                } else {
                    if (!fn_412e00(0x13a, 0x85) && !fn_412e00(0x13d, 0x84) &&
                        !fn_412e00(0x13e, 0x83) && !fn_412e00(0x142, 0x87) &&
                        !fn_412e00(0x141, 0x86) && !fn_412e00(0x13f, 0x145) &&
                        !fn_412e00(0x13c, 0x8a) && !fn_412e00(0x140, 0x146)) {
                        fn_412e00(0x160, 0xab);
                    }
                }
            }
        }
    }

    if (g_004b5c58->field56 != 0) {
        q = (b << 7) / g_00a362d4[g_004c6560->type_2f2].max_hp;

        if (q < 0x80) {
            if (g_00a2d7e4 - 0x310 == 0) return;
            fn_4111d0(g_00a2d7cc, 0, 0x80, 0x80, 0x80, (short)(0x10 - hud_pad), q + 0x70, (short)(0x20 - hud_pad), 0xf0,
                      (unsigned char)(0x7f - q), 0, (unsigned char)(0x7f - q),
                      0xf, 0, 0, 0, 0xf,
                      g_00a365dc - 1, g_00a365ec, g_00a2d7d4);
            g_00a2d7cc++;
            g_00a2d7e4++;
        }
        if (g_00a2d7e4 - 0x310 == 0) return;
        fn_4111d0(g_00a2d7cc, 1, 0x40, 0x40, 0x40, (short)(0x10 - hud_pad), 0x70, (short)(0x20 - hud_pad), 0xf0,
                  0x7f, 0, 0x7f, 0xf, 0, 0, 0, 0xf,
                  g_00a365dc - 1, g_00a365ec, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
    }

    {
        bx = (short)((a << 7) / g_00a362d4[g_004c6560->type_2f2].max_hp);
        f = g_00a68fc4.flags;

        if (f & 0x200) {
            if (g_00a2d7e4 == 0x310) return;
            if (!(f & 0x800)) {
                g_00a68fe4 += 8;
                if (g_00a68fe4 > 0x20) {
                    g_00a68fe4 = 0x20;
                    g_00a68fe6 += 0x18;
                    if (g_00a68fe6 > 0xc6) {
                        g_00a68fc4.b[1] |= 8;
                        f = g_00a68fc4.flags;
                        g_00a68fe6 = 0xc6;
                    }
                }
            } else {
                g_00a68fe6 += 8;
                g_00a68fe4 -= 8;
                if (g_00a68fe4 == 0) {
                    g_00a68fc4.b[1] &= 0xf5;
                    f = g_00a68fc4.flags;
                }
            }
            if (!(f & 0x800)) {
                fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80, (short)(0xe - hud_pad), g_00a68fe6,
                          (short)(0x1c - hud_pad), (short)(g_00a68fe6 + g_00a68fe4), 0xe0,
                          (unsigned char)(0xff - g_00a68fe4), 0xff,
                          (unsigned char)(0xff - g_00a68fe4), 0xe0, 0xff,
                          0xff, 0xff,
                          (g_00a365de - 1) | 0x20, g_00a36606, g_00a2d7d4);
            } else {
                fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80, (short)(0xe - hud_pad), g_00a68fe6,
                          (short)(0x1c - hud_pad), (short)(g_00a68fe6 + g_00a68fe4), 0xe0, 0xe0,
                          0xff, 0xe0, 0xe0,
                          (unsigned char)(g_00a68fe4 - 0x21), 0xff,
                          (unsigned char)(g_00a68fe4 - 0x21),
                          (g_00a365de - 1) | 0x20, g_00a36606, g_00a2d7d4);
            }
            g_00a2d7cc++;
            g_00a2d7e4++;
            f = g_00a68fc4.flags;
        }
        if (f & 0x400) {
            if (g_00a2d7e4 == 0x310) return;
            blink = g_00a68fe4;
            if (!(f & 0x800)) {
                g_00a68fe4 = blink + 8;
                if (g_00a68fe4 > 0x20) {
                    g_00a68fe4 = 0x20;
                    g_00a68fe6 -= 0x18;
                    if (g_00a68fe6 < 0x9a) {
                        g_00a68fc4.b[1] |= 8;
                        f = g_00a68fc4.flags;
                        g_00a68fe6 = 0x7a;
                    }
                }
            } else {
                g_00a68fe4 = blink - 8;
                if (g_00a68fe4 == 0) {
                    g_00a68fc4.b[1] &= 0xf3;
                    f = g_00a68fc4.flags;
                }
            }
            if (!(f & 0x800)) {
                fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80, (short)(0xe - hud_pad),
                          g_00a68fe6 - g_00a68fe4, (short)(0x1c - hud_pad), g_00a68fe6, 0xe0,
                          0xff, 0xff, 0xff, 0xe0,
                          (unsigned char)(0xff - g_00a68fe4), 0xff,
                          (unsigned char)(0xff - g_00a68fe4),
                          (g_00a365de - 1) | 0x20, g_00a36606, g_00a2d7d4);
            } else {
                fn_4111d0(g_00a2d7cc, 1, 0x80, 0x80, 0x80, (short)(0xe - hud_pad), g_00a68fe6,
                          (short)(0x1c - hud_pad), (short)(g_00a68fe6 + g_00a68fe4), 0xe0, (unsigned char)(g_00a68fe4 - 0x21), 0xff, (unsigned char)(g_00a68fe4 - 0x21), 0xe0, 0xe0, 0xff, 0xe0,
                          (g_00a365de - 1) | 0x20, g_00a36606, g_00a2d7d4);
            }
            g_00a2d7cc++;
            g_00a2d7e4++;
        }

        blink = 0;
        if (bx > 0x5a && bx < 0x69 && ((g_004c6538 / 512) & 1)) blink = 1;
        if (bx >= 0x69 && ((g_004c6538 / 256) & 1)) blink = 1;
        if (g_00a2d7e4 == 0x310) return;
        if (blink) {
            fn_4111d0(g_00a2d7cc, 0, 0x80, 0x80, 0x80, (short)(0x10 - hud_pad),
                      bx * 106 / 128 + 0x7b, (short)(0x18 - hud_pad), 0xe5,
                      (unsigned char)(0x7f - bx), 0x18,
                      (unsigned char)(0x7f - bx), 0x1f, 0, 0x18, 0, 0x1f,
                      g_00a365dc - 1, g_00a365f0, g_00a2d7d4);
        } else {
            fn_4111d0(g_00a2d7cc, 0, 0x80, 0x80, 0x80, (short)(0x10 - hud_pad),
                      bx * 106 / 128 + 0x7b, (short)(0x18 - hud_pad), 0xe5,
                      (unsigned char)(0x7f - bx), 0x10,
                      (unsigned char)(0x7f - bx), 0x17, 0, 0x10, 0, 0x17,
                      g_00a365dc - 1, g_00a365f0, g_00a2d7d4);
        }
        g_00a2d7cc++;
        g_00a2d7e4++;
        if (g_00a2d7e4 == 0x310) return;
        fn_4111d0(g_00a2d7cc, 1, 0x40, 0x40, 0x40, (short)(0x10 - hud_pad), 0x7b, (short)(0x18 - hud_pad), 0xe5,
                  0x7f, 0x10, 0x7f, 0x17, 0, 0x10, 0, 0x17,
                  g_00a365dc - 1, g_00a365f0, g_00a2d7d4);
        g_00a2d7cc++;
        g_00a2d7e4++;
    }
}
