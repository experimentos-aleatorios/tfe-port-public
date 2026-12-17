/* Imported semantic C from tfe-decomp-work/probes/screen_438d60/BEST_DRAFT.c */
/*
 * PORT NOTES:
 * Target: PC.EXE VA 0x00438d60 (TU 19), 1993 bytes of code / 2000 byte span.
 * Tile-visibility pass over the 64x64 window around the camera: it rejects
 * tiles outside the view cone / radius, marks the animation records that were
 * touched and appends the visible object ids to the draw lists.
 * The whole working frame (scalars, scan buffer, flag table, output list) is
 * one struct, so every field keeps the original stack offset.
 * Compiler: MSVC 5.0 SP3 (/nologo /Gr /O2 /c).
 */
#include <windows.h>
#include <stdlib.h>
#include <string.h>

#pragma intrinsic(abs, memset)

typedef struct AnimRec {
    unsigned int flags;          /* +0x00 */
    unsigned int flags2;         /* +0x04 */
    unsigned char pad08[2];
    short w0a;                   /* +0x0a */
    short w0c;                   /* +0x0c */
    unsigned char pad0e[8];
    short w16;                   /* +0x16 */
    unsigned char pad18[8];
    void *ptr20;                 /* +0x20 */
} AnimRec;

typedef struct ScanResult {
    int status;                  /* +0x00 */
    short focus;                 /* +0x04 */
    short reserved[5];
} ScanResult;

typedef struct Frame {
    int s10;                     /* 0x10 take flag / sector id          */
    int s14;                     /* 0x14 visible sector count          */
    unsigned short *s18;         /* 0x18 current tile cursor           */
    int s1c;                     /* 0x1c saved sub-object angle        */
    int s20;                     /* 0x20 sub-object seen flag          */
    int s24;                     /* 0x24 column limit                  */
    int s28;                     /* 0x28 row index                     */
    int s2c;                     /* 0x2c column offset (negated)        */
    int s30;                     /* 0x30 row ray Y                     */
    int s34;                     /* 0x34 camera Y (short)              */
    int s38;                     /* 0x38 row limit                     */
    unsigned short *s3c;         /* 0x3c tile data base                */
    int s40;                     /* 0x40 near clip value               */
    int s44;                     /* 0x44 column ray X                  */
    int s48;                     /* 0x48 camera X (short)              */
    int s4c;                     /* 0x4c columns remaining             */
    unsigned short **s50;        /* 0x50 output list cursor            */
    int s54;                     /* 0x54 column index                  */
    unsigned short *s58;         /* 0x58 sector word cursor            */
    unsigned short *s5c;         /* 0x5c row tile start                */
    int s60;                     /* 0x60 -g_00a5c760                   */
    int s64;                     /* 0x64 -g_00a5c720                   */
    int s68;                     /* 0x68 animation sub-index           */
    int s6c;                     /* 0x6c -g_00a5c738                   */
    unsigned char *s70;          /* 0x70 entity table                  */
    int s74;                     /* 0x74 -g_00a5c728                   */
    int s78;                     /* 0x78 -g_00a5c730                   */
    int s7c;                     /* 0x7c -g_00a5c768                   */
    ScanResult scan;             /* 0x80 */
    short flags90[63];           /* 0x90 */
    short pad10e;                /* 0x10e */
    unsigned short *list[144];   /* 0x110 (full 12x12 tile window) */
} Frame;

extern void __fastcall fn_440950(void);
extern int __fastcall fn_4412f0(void *obj, int x, int y, ScanResult *p);
extern void __fastcall fn_453120(void *p);

extern unsigned int g_004c6498;
extern int g_004c649c;
extern int g_004c64a0;

extern short g_00a2d8c0[];
extern unsigned short g_00a2da60[];
extern short g_00a2dc00[];
extern unsigned int g_00a2dda0[];
extern int g_00a2f0c0;
extern int g_00a2f0c4;
extern int g_00a2f0c8;
extern int g_00a2f0e0[];
extern unsigned short g_00a2f280[];
extern AnimRec *g_00a2fa00;
extern unsigned char *g_00a31f90;
extern unsigned short *g_00a35f98;
extern int g_00a36628;

extern int g_00a5c660;
extern int g_00a5c664;
extern int g_00a5c6f0;
extern int g_00a5c6f8;
extern int g_00a5c700;
extern int g_00a5c708;
extern int g_00a5c720;
extern int g_00a5c728;
extern int g_00a5c730;
extern int g_00a5c738;
extern short g_00a5c750;
extern short g_00a5c754;
extern short g_00a5c758;
extern short g_00a5c75c;
extern int g_00a5c760;
extern int g_00a5c768;

extern int g_00a69360;
extern int g_00a69364;

short __fastcall t_438d60(void)
{
    Frame f;
    int bx, by;
    short sx, sy;
    int k, colC, rowC, rowStart;
    unsigned char *si;
    unsigned int i;
    unsigned short *tb;
    void **slot;

    bx = g_00a5c660;
    by = g_00a5c664;
    si = g_00a31f90;
    f.s70 = si;
    f.s1c = 0;
    g_00a2f0c8 = 0;
    fn_440950();
    memset(f.flags90, 0, sizeof(f.flags90));

    sx = (short)bx;
    sy = (short)by;
    f.s34 = sy;
    f.s48 = sx;
    if (fn_4412f0(0, sx, -sy, &f.scan) != 0) {
        unsigned char *p;

        k = (g_00a2fa00[f.scan.focus].flags2 >> 4) & 0x3f;
        if (k != 0) {
            k--;
            f.flags90[si[(k + 2) * 0x1c]] = 1;
            p = si + k * 0x1c;
            f.flags90[p[0x39]] = 1;
            f.flags90[p[0x3a]] = 1;
            f.flags90[p[0x3b]] = 1;
            f.flags90[p[0x3c]] = 1;
            f.flags90[p[0x3d]] = 1;
            f.flags90[p[0x3e]] = 1;
            f.flags90[p[0x3f]] = 1;
            f.flags90[0] = 0;
        }
    }

    for (i = 0; i < g_004c6498; i++) {
        g_00a2f280[i] = g_00a2da60[i];
        g_00a2fa00[g_00a2da60[i]].flags2 &= 0xdfffffff;
        g_00a2fa00[g_00a2da60[i]].flags2 |= 0x40000000;
    }
    g_004c64a0 = 0;
    g_004c649c = g_004c6498;
    g_004c6498 = 0;
    f.s14 = 0;
    tb = g_00a35f98 + 2;
    f.s3c = tb;

    colC = g_00a2f0c0 = sx / 512;
    rowC = g_00a2f0c4 = -(sy / 512);
    fn_453120(&g_00a5c660);

    f.s64 = -g_00a5c720;
    f.s74 = -g_00a5c728;
    f.s78 = -g_00a5c730;
    f.s6c = -g_00a5c738;
    f.s60 = -g_00a5c760;
    f.s7c = -g_00a5c768;

    rowStart = rowC - 6 < 0 ? 0 : rowC - 6;
    f.s38 = rowC + 6;
    if (f.s38 > 64) f.s38 = 64;
    f.s54 = colC - 6 < 0 ? 0 : colC - 6;
    f.s24 = colC + 6;
    if (f.s24 > 64) f.s24 = 64;
    f.s28 = rowStart;

    /* Allow a full 512-unit tile behind the camera plane so close tiles
     * whose front geometry still extends onto screen are never dropped. */
    f.s40 = (int)0xfffc0000;

    if (rowStart < f.s38) {
        int base = rowStart << 9;
        f.s5c = tb + f.s54 + base / 8;
        f.s30 = base + f.s34 + 0x100;
        do {
            if (f.s54 < f.s24) {
                f.s2c = (-f.s54) << 9;
                f.s44 = f.s54 << 9;
                f.s50 = &f.list[f.s14];
                f.s18 = f.s5c;
                f.s4c = f.s24 - f.s54;
                do {
                    int cy, cx, d0, d1, d2, d3, lim;
                    f.s10 = 0;
                    cx = f.s44 - f.s48 + 0x100;
                    cy = f.s30;
                    d0 = f.s7c * cy + f.s60 * cx;
                    if (d0 > f.s40) {
                        d1 = cx * cx + cy * cy;
                        if (d1 <= 0x790000) {
                            lim = (int)(short)g_00a5c758;
                            cx += f.s48 - lim;
                            cy = cy - f.s34 + (int)(short)g_00a5c75c;
                            d2 = f.s6c * cx - f.s78 * cy;
                            f.s10 = 1;
                            /* Fix original 1998 operator-precedence bug (!abs(d) <= 0x18000
                             * was always true) and keep full tile half-diagonal margin
                             * (384 world units * 512 scale = 0x30000) outside each plane. */
                            cx = cx - (int)(short)g_00a5c750 + lim;
                            cy = cy + (int)(short)g_00a5c754 - (int)(short)g_00a5c75c;
                            d3 = f.s74 * cx - f.s64 * cy;
                            if (d2 < -0x30000 || d3 > 0x30000)
                                f.s10 = 0;
                            else
                                f.s10 = 1;
                        }
                    }
                    if ((short)f.s10 != 0 && f.s14 != 144) {
                        AnimRec *a;
                        int fl, tx, ty;
                        short oy, ox;
                        unsigned short *q;

                        f.s20 = 0;
                        q = (unsigned short *)((unsigned char *)f.s3c + *f.s18);
                        *f.s50++ = q;
                        f.s14++;
                        f.s10 = *q++;
                        f.s58 = q;
                        while (f.s10 != 0xffff) {
                            a = &g_00a2fa00[f.s10];
                            fl = a->flags;
                            if ((fl & 0xc0000000) == 0xc0000000) {
                                f.s20 = 1;
                                f.s1c = -*(short *)((char *)a->ptr20 + 4);
                            } else if ((fl & 0x18000000) == 0x18000000) {
                                short *sub = (short *)a->ptr20;
                                f.s20 = 1;
                                f.s1c = -sub[sub[1]];
                            }
                            if ((fl & 0x8020) == 0) {
                                a->flags = fl | 0x20;
                                f.s68 = (a->flags2 >> 4) & 0x3f;
                                if (f.s68 == 0 || f.flags90[f.s68] == 0) {
                                    oy = a->w0c;
                                    ox = a->w0a;
                                    ty = oy + f.s34;
                                    tx = ox + f.s48;
                                    if (ty * ty + tx * tx <= 0x790000) {
                                        lim = a->w16;
                                        if (abs(tx) > lim || abs(ty) > lim) {
                                            /* out1/out2 have magnitude 512 (2^9); shift by 9
                                             * to compare true perpendicular distance against lim. */
                                            d0 = -(((int)(short)g_00a5c750 + ox) * g_00a5c6f8 +
                                                   ((int)(short)g_00a5c754 + oy) * g_00a5c6f0);
                                            if (d0 < 0) {
                                                d0 = -(d0 >> 9);
                                                if (lim < d0)
                                                    goto nextObject;
                                            }
                                            d0 = -(((int)(short)g_00a5c758 + ox) * g_00a5c708 +
                                                   ((int)(short)g_00a5c75c + oy) * g_00a5c700);
                                            if (d0 > 0) {
                                                d0 >>= 9;
                                                if (lim < d0)
                                                    goto nextObject;
                                            }
                                        }
                                        if (f.s68 != 0) {
                                            slot = (void **)((unsigned char *)f.s70 + f.s68 * 0x1c + 0x24);
                                            if (*slot != 0) {
                                                g_00a2dc00[g_004c6498] = *(short *)*slot;
                                                g_00a2dda0[g_004c6498] = *(int *)((char *)*slot + 4);
                                            } else {
                                                g_00a2dc00[g_004c6498] = 0;
                                                g_00a2dda0[g_004c6498] = 0xffffff;
                                            }
                                        } else {
                                            g_00a2dc00[g_004c6498] = 0;
                                            g_00a2dda0[g_004c6498] = 0xffffff;
                                        }
                                        if (g_004c6498 != 200) {
                                            g_00a2da60[g_004c6498] = (short)f.s10;
                                            g_004c6498++;
                                        }
                                        a->flags2 |= 0x20000000;
                                        if ((a->flags2 & 0x40000000) == 0) {
                                            if (g_004c64a0 != 200) {
                                                g_00a2d8c0[g_004c64a0] = (short)f.s10;
                                                g_004c64a0++;
                                            }
                                        }
                                    }
                                }
                            }
nextObject:
                            f.s10 = *f.s58++;
                        }
                        if ((short)f.s20 != 0 && g_00a2f0c8 < 50) {
                            AnimRec *a;
                            unsigned short *q = (unsigned short *)((unsigned char *)f.s3c + *f.s18);
                            while ((k = *q++) != 0xffff) {
                                a = &g_00a2fa00[k];
                                a->flags2 |= 0x80000000;
                            }
                            g_00a2f0e0[g_00a2f0c8 * 2] = f.s2c;
                            g_00a2f0e0[g_00a2f0c8 * 2 + 1] = f.s28 << 9;
                            g_00a2f0c8++;
                            g_00a36628 = f.s1c;
                        }
                    }
                    f.s18++;
                    f.s44 += 0x200;
                    f.s2c -= 0x200;
                } while (--f.s4c != 0);
            }
            f.s28++;
            f.s30 += 0x200;
            f.s5c += 0x40;
        } while (f.s28 < f.s38);
    }

    g_00a36628 = f.s1c;
    if (f.s14 > 0) {
        unsigned short **pp = f.list;
        k = f.s14;
        do {
            unsigned short *q = *pp;
            while ((i = *q++) != 0xffff)
                g_00a2fa00[i].flags &= 0xffffffdf;
            pp++;
        } while (--k != 0);
    }
    for (i = 0; i < (unsigned int)g_004c649c; i++) {
        g_00a2fa00[g_00a2f280[i]].flags2 &= 0xbfffffff;
    }
    return 1;
}
