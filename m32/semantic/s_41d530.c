/* Imported semantic C from tfe-decomp-work/probes/screen_41d530/BEST_DRAFT.c */
#include <stdlib.h>
/* PORT NOTES:
 * PC.EXE 0x0041d530 (TU g12) -- 1328 B span, __fastcall, returns short.
 * ecx = index into g_00a2fa00 (AnimInfo, 0x24 B), edx = x.
 * Stack args (ret 0x14): y, a1, margin, a3, a4.
 * Returns 0 = no hit, 1 = hit but the output buffer is already full.
 * Walks the shape list of an animation frame: each shape carries a 16-bit
 * flag word with skip counts, a box test and per-edge tables.  A hit is
 * projected through g_00a5c200 and appended to g_00a5c000.
 */
#include <math.h>

typedef struct AnimInfo {
    unsigned int field0;
    int field4;
    unsigned char pad8[6];
    short fieldE;
    short field10;
    short field12;
    short field14;
    short pad16;
    int field18;
    short *field1c;
    int pad20;
} AnimInfo;

typedef struct Proj {
    short v0;
    short p2;
    short v4;
    short p6;
} Proj;

typedef struct OutEnt {
    int f0;
    int f4;
    int f8;
    int fc;
} OutEnt;

extern AnimInfo *g_00a2fa00;
extern Proj *g_00a5c200;
extern int g_00a5c204;
extern int g_00a5c220;
extern OutEnt g_00a5c000[];

short __fastcall t_41d530(int index, int x, int y, int a1, int margin, int a3, int a4)
{
    int bits;
    int nx;
    int xsave;
    int ny;
    int t24;
    int i;
    AnimInfo *anim;
    int t30;
    int gx;
    int gy;
    int count;
    int t1c;

    int x0, y0;
    int minX, maxX, minY, maxY;
    int dx, dy;
    short *p;
    int v, ax, si, di, t, lo, hi;
    int dot, cross;
    int m;

    anim = &g_00a2fa00[index];
    xsave = x;

    if (xsave < anim->fieldE - margin || xsave > anim->field10 + margin) return 0;
    if (y < anim->field12 - margin || y > anim->field14 + margin) return 0;

    bits = anim->field18;
    p = anim->field1c;
    count = anim->field4 & 0xF;
    x0 = -p[0];
    y0 = p[1];
    p += 2;

    for (i = 0; i < count; i++) {
        ny = p[1];
        nx = -p[0];
        t30 = anim->field0 & 0x800;

        if (!t30 && !(bits & 7)) {
            if (bits & 8) p += p[5] + 5;
            else p += 5;
            bits >>= 4;
            x0 = nx;
            y0 = ny;
            continue;
        }

        if (x0 > nx) {
            minX = nx - margin;
            maxX = x0 + margin;
        } else {
            maxX = nx + margin;
            minX = x0 - margin;
        }
        if (y0 > ny) {
            minY = ny - margin;
            maxY = y0 + margin;
        } else {
            maxY = ny + margin;
            minY = y0 - margin;
        }

        if (xsave < minX || xsave > maxX || y < minY || y > maxY) {
            if (bits & 0xf) p += p[5] + 5;
            else p += 5;
            bits >>= 4;
            x0 = nx;
            y0 = ny;
            continue;
        }

        dx = xsave - x0;
        dy = y - y0;
        t1c = p[2];
        t24 = p[3];
        gx = g_00a5c200->v0;
        gy = g_00a5c200->v4;

        if (-(p[2] * gx + p[3] * gy) > 0) {
            if (bits & 0xf) p += p[5] + 5;
            else p += 5;
            bits >>= 4;
            x0 = nx;
            y0 = ny;
            continue;
        }

        dot = dx * t1c + dy * t24;
        if (abs(dot) >= a3)
            goto advance;

        cross = (dx * t24 - dy * t1c) / 4096;
        if (cross < 0) {
            if (dx * dx + dy * dy >= a4) {
                if (bits & 0xf) p += p[5] + 5;
                else p += 5;
                bits >>= 4;
                x0 = nx;
                y0 = ny;
                continue;
            }
        } else {
            if (cross > p[4]) {
                int ddx = xsave - nx;
                int ddy = y - ny;
                if (ddx * ddx + ddy * ddy >= margin) {
                    if (bits & 0xf) p += p[5] + 5;
                    else p += 5;
                    bits >>= 4;
                    x0 = nx;
                    y0 = ny;
                    continue;
                }
            }
        }

        if (t30 != 0)
            goto record_hit;

        si = 6;
        t30 = bits & 1;
        if (t30) {
            ax = p[11];
            ax = ax + ax + 12;
            v = p[ax];
            si = v + ax;
            ax = si + v * 2;
            t = p[ax + 1];
            ax += t;
            t = p[ax + 2];
            if (t != 0) {
                lo = t & 0xff;
                if (lo != 0)
                    ax += lo + lo * 2 + 2;
                if (t & 0xff00) {
                    hi = t >> 8;
                    si = hi + ax;
                    ax = si + hi * 2 + 2;
                }
            }
            t = p[ax + 3];
            if (t != 0) {
                lo = t & 0xff;
                if (lo != 0)
                    ax = ax + lo * 4 + 1;
                if (t & 0xff00) {
                    hi = t >> 8;
                    ax = ax + hi * 4 + 1;
                }
            }
            t = p[ax + 4];
            si = (t << 3) - t;
            ax += si;
            t = p[ax + 5];
            si = ax + (t + t + t) * 2;
            si += 6;
        }
        ax = si;
        if (bits & 0xA) {
            ax = p[si + 5];
            ax = si + (ax + ax);
            ax += 6;
            v = p[ax];
            di = v + ax;
            ax = di + v * 2;
            t = p[ax + 1];
            ax += t;
            t = p[ax + 2];
            if (t != 0) {
                lo = t & 0xff;
                if (lo != 0)
                    ax = ax + lo + lo * 2 + 2;
                if (t & 0xff00) {
                    hi = t >> 8;
                    di = hi + ax;
                    ax = di + hi * 2 + 2;
                }
            }
            t = p[ax + 3];
            if (t != 0) {
                lo = t & 0xff;
                if (lo != 0)
                    ax = ax + lo * 4 + 1;
                if (t & 0xff00) {
                    hi = t >> 8;
                    ax = ax + hi * 4 + 1;
                }
            }
            t = p[ax + 4];
            di = (t << 3) - t;
            ax += di;
            t = p[ax + 5];
            ax = ax + (t + t * 2) * 2;
            do { ax += 6; } while (0);
        }

        if (bits & 4) {
            short hx = p[ax + 3];
            if (a1 >= p[ax + 1] - 16 && a1 <= hx + 16)
                goto record_hit;
        }
        if (bits & 2) {
            short hx2 = p[si + 3];
            if (a1 >= p[si + 1] - 16 && a1 <= hx2 + 16)
                goto record_hit;
        }
        if (bits & 1) {
            short hy = p[9];
            if (a1 >= p[7] - 16 && a1 <= hy + 16)
                goto record_hit;
        }

        goto advance;

record_hit:
        if (g_00a5c204 > 0) {
            g_00a5c000[g_00a5c220].f0 = (t24 * t24 - t1c * t1c) * gx / 4096 / 4096;
            g_00a5c000[g_00a5c220].f8 = (t1c * t1c - t24 * t24) * gy / 4096 / 4096;
            g_00a5c220++;
        } else {
            return 1;
        }

advance:
        m = bits & 0xf;
        if (m) p += p[5] + 5;
        else p += 5;
        bits >>= 4;
        x0 = nx;
        y0 = ny;
    }

    return 0;
}
