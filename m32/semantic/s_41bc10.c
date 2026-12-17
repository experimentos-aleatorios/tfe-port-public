/* Imported semantic C from /home/thiago/Downloads/tfe-rea/tfe-decomp-work/probes/screen_41bc10/BEST_DRAFT.c */
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/*
 * PORT NOTES:
 * - Target: PC.EXE VA 0x0041bc10..0x0041cb5f (3920 B, TU 11, GAME).
 * - __fastcall: ecx = animation index, edx = p2; stack args:
 *   mask, x, y, obj, other (ret 0x14).
 * - Walks the animation segment table of `obj`, clips the point (x,y)
 *   against every segment box and appends hit records to g_00a5c000[].
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c).
 */
#include <string.h>

typedef struct AnimInfo {
    int f0;                     /* 0x00 */
    int f4;                     /* 0x04 */
    char pad8[6];               /* 0x08 */
    short f0e;                  /* 0x0e */
    short f10;                  /* 0x10 */
    short f12;                  /* 0x12 */
    short f14;                  /* 0x14 */
    char pad16[2];              /* 0x16 */
    int f18;                    /* 0x18 */
    short *f1c;                 /* 0x1c */
    char pad20[4];              /* 0x20 */
} AnimInfo;                     /* 0x24 */

typedef struct Sub {
    char pad00[0x60];           /* 0x000 */
    void *f60;                  /* 0x060 */
    char pad64[0x21a - 0x64];
    short f21a;                 /* 0x21a */
    char pad21c[0x248 - 0x21c];
    int f248;                   /* 0x248 */
    int f24c;                   /* 0x24c */
    int f250;                   /* 0x250 */
    char pad254[0x25c - 0x254];
    int f25c;                   /* 0x25c */
    int f260;                   /* 0x260 */
    char pad264[0x294 - 0x264];
    int f294;                   /* 0x294 */
    char pad298[0x2a8 - 0x298];
    short f2a8;                 /* 0x2a8 */
    char pad2aa[0x2b6 - 0x2aa];
    short f2b6;                 /* 0x2b6 */
    short f2b8;                 /* 0x2b8 */
    short f2ba;                 /* 0x2ba */
    short f2bc;                 /* 0x2bc */
    short f2be;                 /* 0x2be */
    short f2c0;                 /* 0x2c0 */
    char pad2c2[4];             /* 0x2c2 */
    short f2c6;                 /* 0x2c6 */
    char pad2c8[0x2ec - 0x2c8];
    unsigned char f2ec;         /* 0x2ec */
    char pad2ed[4];             /* 0x2ed */
    unsigned char f2f1;         /* 0x2f1 */
    char pad2f2[0x304 - 0x2f2];
    unsigned char f304;         /* 0x304 */
    char pad305[4];             /* 0x305 */
    unsigned char f309;         /* 0x309 */
} Sub;

typedef struct S2 {
    int p0;                     /* 0x00 */
    int a3[3];                  /* 0x04 */
    int a1[3];                  /* 0x10 */
} S2;

typedef struct AnimOut {
    int f0;                     /* 0x00 */
    short f4;                   /* 0x04 */
    short f6;                   /* 0x06 */
    short f8;                   /* 0x08 */
    short fA;                   /* 0x0a */
    int fC;                     /* 0x0c */
} AnimOut;

typedef struct OutEnt { int f0; int f4; int f8; int fc; } OutEnt;

typedef struct Proj { short v0; short p2; short v4; short p6; } Proj;

extern AnimInfo *g_00a2fa00;
extern short g_00a5c66a;
extern OutEnt g_00a5c000[];
extern Proj *g_00a5c200;
extern int g_00a5c204;
extern int g_00a5c210;
extern int g_00a5c218;
extern int g_00a5c220;

void __fastcall fn_40c380(void *ecx, void *edx, int *out);
short __fastcall fn_40cff0(int x);
short __fastcall fn_40d010(int x);
short __fastcall fn_41ad00(void *owner);
int __fastcall fn_41ba80(void *p, S2 *b, int a2, int a3, int a4, int a5,
                         int a6, int a7, int a8);
int __fastcall fn_41bba0(void *a, S2 *b, void *c, int d, int e);
void __fastcall fn_43b0f0(short id, AnimOut *out);
void *__fastcall fn_445950(unsigned short key);

/* Advance the segment cursor and rotate the packed per-segment flags. */
#define ADV()                                                          \
    do {                                                               \
        if ((segFlags & 0xf) != 0)                                      \
            seg += seg[5] + 5;                                             \
        else                                                           \
            seg += 5;                                                  \
        segFlags >>= 4;                                                \
        axv = nx;                                                      \
        cxv = cy;                                                      \
    } while (0)

short __fastcall t_41bc10(int idx, int p2, int mask, int x, int y,
                          Sub *obj, Sub *other)
{
    int segFlags;
    int cxv;
    int axv;
    int code = 0;
    int idxSave;
    AnimInfo *anim;
    int segDx;
    int radius;
    int dot;
    int boundX;
    int i;
    int curX;
    int baseX;
    int maxX;
    int curY;
    int maxY;
    int flag800;
    int result;
    int hasBit0;
    int r64;
    int boundY;
    int boundY2;
    int r70;
    int minY;
    int keyValue;
    int minX;
    int cross;
    int absDot;
    int keyObj;
    unsigned int hitFlag;
    S2 s2;
    int depth;
    int segCount;
    int segW8;
    int savedCount;
    int rB8;
    int rBC;
    int dist2;
    int dist2b;
    AnimOut aout;
    int outBuf[4];
    short *seg;
    int nx;
    int cy;
    int d;
    int e;
    int r;
    int bi;
    int bi2;
    int c;
    int segDy;

    do { idxSave = idx; } while (0);
    anim = &g_00a2fa00[idx];
    result = 0;
    keyValue = 0;
    radius = 0x30;
    if (x < anim->f0e - obj->f2c6 || x > anim->f10 + obj->f2c6 ||
        y < anim->f12 - obj->f2c6 || y > anim->f14 + obj->f2c6)
        goto L_cac4;

    if (obj->f2f1 != 0 && idxSave == obj->f2be &&
        fn_445950((unsigned short)idxSave) != 0)
        goto L_cac4;

    keyObj = idxSave == obj->f2bc && fn_445950((unsigned short)idxSave) != 0;

    if (p2 != -1 && obj->f2f1 == 0)
        keyValue = g_00a5c000[p2].fc;

    if ((obj->f248 & 1) != 0) {

    s2.p0 = anim->f0;
    baseX = obj->f2b8 + obj->f2b6;
    if (obj->f304 == 0x22 || obj->f304 == 0x23)
        boundX = baseX + 0xc8;
    else
        boundX = baseX + obj->f2c0;
    boundY = baseX + (obj->f21a >> 4);
    boundY2 = boundX + (obj->f21a >> 4);
    if ((obj->f294 & 0x1000) != 0 && obj->f304 != 0x38 && obj->f304 != 0x39) {
        int *out = outBuf;
        fn_40c380(obj, obj->f60, out);
        curX = obj->f2a8 - (outBuf[1] >> 4);
        curY = curX + (obj->f21a >> 4);
    } else {
        curX = boundX;
        curY = boundY2;
    }

L_bdc4:
    flag800 = anim->f0 & 0x800;

L_bdcf:
    if ((anim->f4 & 0xc00000) == 0xc00000 || keyObj != 0)
        radius = 0;

    {
        unsigned short k = (unsigned short)fn_41ad00(obj);
        int k2 = (int)g_00a5c66a << 4;
        rBC = fn_40cff0(k);
        rB8 = fn_40d010(k);
        r70 = fn_40cff0(k2);
        r64 = fn_40d010(k2);
    }

    segFlags = anim->f18;
    seg = anim->f1c;
    hitFlag = 0;
    savedCount = g_00a5c220;
    segCount = g_00a2fa00[idx].f4 & 0xf;
    i = 0;
    axv = -seg[0];
    cxv = seg[1];
    seg += 2;
    if (segCount <= 0)
        goto L_ca70;

    if (segCount <= 0)
        goto L_ca70;

    for (i = 0; i < segCount; i++) {
        cy = seg[1];
        nx = -seg[0];
        d = obj->f2c6;
        if (axv > nx) {
            maxX = axv + d;
            minX = nx - d;
        } else {
            maxX = nx + d;
            minX = axv - d;
        }
        if (cxv > cy) {
            minY = cy - d;
            maxY = cxv + d;
        } else {
            maxY = cy + d;
            minY = cxv - d;
        }
        if (x < minX || x > maxX || y < minY || y > maxY) {
            ADV();
            continue;
        }

        segDx = seg[2];
        segDy = seg[3];
        {
            int ddx = x - axv;
            int ddy = y - cxv;
            dot = ddx * segDx + ddy * segDy;
            cross = segDx * g_00a5c200->v0 - g_00a5c200->v4 * segDy;
            depth = (ddx * segDy - ddy * segDx) / 4096;
            absDot = abs(dot);
            if (absDot >= obj->f260) {
                ADV();
                continue;
            }
            if (depth < 0) {
                dist2 = ddx * ddx + ddy * ddy;
                if (dist2 >= obj->f25c) {
                    ADV();
                    continue;
                }
            } else {
                segW8 = seg[4];
                if (depth > segW8) {
                    int u = x - nx;
                    int v = y - cy;
                    dist2b = u * u + v * v;
                    if (dist2b >= obj->f25c) {
                        ADV();
                        continue;
                    }
                }
            }
        }

        if (flag800 != 0) {
            if ((anim->f4 & 0x8000000) == 0) goto L_c74e;
            if (dot < 0) goto L_c864;
            code = 0x1a;
            goto L_c5af;
        }

        if ((obj->f248 & 1) == 0) {
            if ((anim->f0 & 0x90000000) != 0 &&
                (anim->f0 & 0x48000000) != 0)
                obj->f250 |= 0x400000;
        }

        if ((mask & 0x48000000) != 0) {
            fn_43b0f0((short)idxSave, &aout);
            if ((aout.f0 & 0x4000) != 0 &&
                keyObj - aout.f8 + obj->f2b6 > radius) {
                if ((aout.f0 & 0x1000) == 0 || obj->f2b6 < aout.fA) {
                    if ((aout.f0 & 0x2000) == 0) goto L_c1b7;
                    if (obj->f2b6 < aout.f6) goto L_c1b7;
                }
            }
            if ((aout.f0 & 0x1000) != 0 &&
                keyObj - aout.fA + obj->f2b6 > radius)
                goto L_c1b7;
        }

        if ((anim->f0 & (mask | ((mask & 0x48000000) ? 0x48000000 : 0))) != 0 ||
            (segFlags & 7) != 0)
            goto L_c20c;

        ADV();
        continue;

    L_c1b7:
        code = 0xd;
        goto L_c5ab;

    L_c20c:
        hasBit0 = segFlags & 1;
        bi = 6;
        if (hasBit0) {
            e = seg[11] * 2 + 12;
            c = seg[e];
            bi = c + e;
            e = bi + c * 2;
            c = seg[e + 1];
            e += c;
            c = seg[e + 2];
            if (c != 0) {
                if ((c & 0xff) != 0) {
                    e += c & 0xff;
                    e = e + (c & 0xff) * 2 + 2;
                }
                if ((c & 0xff00) != 0) {
                    c >>= 8;
                    bi = c + e;
                    e = bi + c * 2 + 2;
                }
            }
            c = seg[e + 3];
            if (c != 0) {
                if ((c & 0xff) != 0)
                    e = e + (c & 0xff) * 4 + 1;
                if ((c & 0xff00) != 0) {
                    c >>= 8;
                    e = e + c * 4 + 1;
                }
            }
            c = seg[e + 4];
            e += c * 8 - c;
            c = seg[e + 5];
            bi = e + c * 6 + 6;
        }
        e = bi;
        if ((segFlags & 0xa) != 0) {
            e = seg[bi + 5] * 2 + bi + 6;
            c = seg[e];
            bi2 = c + e;
            e = bi2 + c * 2;
            c = seg[e + 1];
            e += c;
            c = seg[e + 2];
            if (c != 0) {
                if ((c & 0xff) != 0) {
                    e += c & 0xff;
                    e = e + (c & 0xff) * 2 + 2;
                }
                if ((c & 0xff00) != 0) {
                    c >>= 8;
                    bi2 = c + e;
                    e = bi2 + c * 2 + 2;
                }
            }
            c = seg[e + 3];
            if (c != 0) {
                if ((c & 0xff) != 0)
                    e = e + (c & 0xff) * 4 + 1;
                if ((c & 0xff00) != 0) {
                    c >>= 8;
                    e = e + c * 4 + 1;
                }
            }
            c = seg[e + 4];
            e += c * 8 - c;
            c = seg[e + 5];
            e += c * 6;
            e += 6;
        }

        if ((segFlags & 4) != 0) {
            s2.a3[0] = -seg[e + 3];
            s2.a1[0] = -seg[e + 1];
        } else {
            s2.a1[0] = 100000;
            s2.a3[0] = 100000;
        }
        if ((segFlags & 2) != 0) {
            s2.a3[1] = -seg[bi + 3];
            s2.a1[1] = -seg[bi + 1];
        } else {
            s2.a1[1] = 100000;
            s2.a3[1] = 100000;
        }
        if (hasBit0) {
            s2.a3[2] = -seg[9];
            s2.a1[2] = -seg[7];
        } else {
            s2.a1[2] = 100000;
            s2.a3[2] = 100000;
        }
        if (obj->f2f1 != 0) {
            if ((segFlags & 4) != 0) s2.a3[0] -= 16;
            if ((segFlags & 2) != 0) s2.a3[1] -= 16;
            if (hasBit0) s2.a3[2] -= 16;
        }

        if (other != 0) {
            if (fn_41bba0(obj, &s2, other, baseX, boundX) != 0)
                goto L_c74e;
        }
        code = fn_41ba80(obj, &s2, radius, boundY, baseX, boundY2, boundX,
                         curY, curX);
        if (radius != 0) {
            if ((obj->f248 & 0x10000) == 0) {
                if ((anim->f4 & 0xc00000) == 0x400000) goto L_c4d4;
            } else if ((anim->f4 & 0xc00000) == 0x800000) goto L_c4d4;
            goto L_c4fe;
        L_c4d4:
            if (r64 * segDx + r70 * segDy >= 0)
                obj->f24c |= 1;
        }

    L_c4fe:
        if ((anim->f0 & 8) != 0 && (anim->f0 & 2) != 0) {
            if (anim->f14 - anim->f12 > anim->f10 - anim->f0e) {
                if (x < anim->f0e || x > anim->f10) {
                    ADV();
                    continue;
                }
            } else if (y < anim->f12 || y > anim->f14) {
                ADV();
                continue;
            }
        }

    L_c59f:
        if (code == 0) goto L_c723;

    L_c5ab:
    L_c5af:
        if ((code & 6) == 0) goto L_c74e;
        if ((code & 4) != 0) {
            if (code != 0xd) hitFlag = 1;
        }
        r = obj->f2c6 * 3 / 4;
        if (x < minX + r || x > maxX - r || y < minY + r || y > maxY - r)
            goto L_c723;
        r = obj->f260 / 4;
        if (absDot >= r) goto L_c723;
        if (depth < 0) {
            if (dist2 >= obj->f25c / 16) {
                ADV();
                continue;
            }
        } else if (depth > segW8) {
            if (dist2b >= obj->f25c / 16) {
                ADV();
                continue;
            }
        }
        if ((code & 8) == 0) obj->f248 |= 0x400;
        if ((code & 1) != 0) goto L_c74e;
        if ((code & 0x10) != 0) goto L_c864;
        goto adv;

    L_c723:
        ADV();
        continue;

    L_c74e:
        if (g_00a5c204 != 0) goto L_c864;
        if (code == 0xd && keyObj == 0) {
            if (dot < 0 || cross > 0) e = absDot;
            else e = dot;
        } else {
            e = dot;
        }
        if (e < 0)
            r = -((e + obj->f260) / 4096);
        else
            r = (obj->f260 - e) / 4096;
        if (r != 0) {
            int px = segDx * r >> 8;
            int py = segDy * r >> 8;
            if (px != 0 || py != 0) {
                if (obj->f2ec != 0) {
                    if (r64 * segDx + r70 * segDy >= 0)
                        obj->f248 |= 4;
                }
                g_00a5c210 += px;
                g_00a5c218 -= py;
            }
        }
        if (code == 0xd && keyObj == 0) {
            ADV();
            continue;
        }

    L_c864:
        if (g_00a5c204 <= 0) {
            if (keyValue == 0) return 1;
            if (code == 0xd) return 1;
            if ((keyValue >> 16) != i) return 1;
            if ((keyValue & 0xffff) != idxSave) return 1;
            goto adv;
        }

    L_c86b:
        if (obj->f2f1 == 0 && keyObj == 0) {
            if (obj->f2ec == 0) {
                if (cross > 0) {
                    ADV();
                    continue;
                }
            } else if (rB8 * segDx + rBC * segDy > 0) {
                ADV();
                continue;
            }
        }
        {
            int out = g_00a5c220;
            result = 1;
            e = (segDy * g_00a5c200->v0 + segDx * g_00a5c200->v4) / 2048;
            g_00a5c000[out].f0 = e * segDy / 8192;
            g_00a5c000[out].f8 = e * segDx / 8192;
            g_00a5c000[out].fc = (i << 16) + idxSave;
            g_00a5c220 = out + 1;
        }
        goto adv;
    adv:
        if ((segFlags & 0xf) != 0)
            seg = (short *)((char *)seg + seg[5] * 2 + 10);
        else
            seg += 5;
        segFlags >>= 4;
        axv = nx;
        cxv = cy;
    }

L_ca70:
    if (hitFlag != 0) {
        result = 0;
        g_00a5c220 = savedCount;
        return (short)result;
    }
    if (g_00a5c220 > savedCount)
        obj->f248 |= 0x1000;
    return (short)result;

L_cac4:
    return 0;

    } else {
L_cad4:
    s2.p0 = 0;
    baseX = obj->f2b6;
    boundY = baseX;
    boundX = baseX + obj->f2c0;
    boundY2 = boundX;
    curX = boundX;
    curY = boundX;
    if ((obj->f248 & 0x4000) != 0) radius = 0x80;
    if (obj->f309 == 0x35 || obj->f309 == 0x37 ||
        obj->f309 == 0x34 || obj->f309 == 0x36)
        goto L_bdc4;
    if ((anim->f0 & 0x10000) != 0)
        return (short)(g_00a5c204 <= 0);
    flag800 = anim->f0 & 0x80800;
    goto L_bdcf;
    }
}
