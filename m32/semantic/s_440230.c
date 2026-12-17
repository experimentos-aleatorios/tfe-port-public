/* Imported semantic C from tfe-decomp-work/probes/screen_440230/BEST_DRAFT.c */
/*
 * PORT NOTES:
 * - Target: PC.EXE VA 0x00440230..0x0044094c (1820 B code / 1824 B span, TU 23).
 * - int __fastcall t_440230(int idx, int subIdx, int *out1, int *out2,
 *                           Poly *polyOut, Quad *quadOut);  (ret 0x10)
 * - Walks AnimInfo[idx] frame list to entry `subIdx`, decodes a variable
 *   length stream header, emits 8-byte quad records into quadOut and
 *   0x14-byte polygon records into polyOut, returns emitted poly count + 1
 *   (0 when the frame was not found).
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c) [g23].
 */

typedef struct AnimInfo {
    unsigned int field0;        /* +0x00 */
    unsigned int flags;         /* +0x04 (low nibble = entry count) */
    unsigned char pad08[0x10];
    int bits;                   /* +0x18 (nibble-packed per entry) */
    short *stream;              /* +0x1c */
    unsigned char pad20[4];
} AnimInfo;                     /* sizeof 0x24 */

typedef struct Quad {           /* 8-byte vertex record */
    short x;                    /* +0x0 */
    short col;                  /* +0x2 */
    short y;                    /* +0x4 */
    short attr;                 /* +0x6 */
} Quad;

typedef struct Poly {           /* 0x14-byte polygon record */
    short f0;
    short f2;
    short f4;
    short f6;
    short f8;
    short fA;
    short fC;
    short fE;
    short f10;
    short f12;
} Poly;

extern AnimInfo *g_00a2fa00;

int __fastcall t_440230(int idx, int subIdx, int *out1, int *out2,
                        Poly *polyOut, Quad *quadOut)
{
    AnimInfo *ai;
    short *p;
    int bits;
    int count;
    int i;
    int x, y;
    int curX, curY;
    int total = 0;
    int ofs;
    short *rec;
    short *vbase;
    unsigned char *bptr;
    Quad *q;
    Poly *o;
    int n, k, v, m, lo, hi;
    short h0, h2, h3, h4;
    int c1;
    int tail;
    short *vp;

    ai = &g_00a2fa00[idx];
    bits = ai->bits;
    p = ai->stream;
    count = ai->flags & 0xf;
    x = *p++;
    y = *p++;
    i = 0;
    while (i < count) {
        curX = p[0];
        curY = p[1];
        if ((bits & 7) == 0) {
            if (bits & 8)
                p += p[5];
        } else {
            if (i == subIdx)
                goto found;
            if (bits & 0xf)
                p += p[5];
        }
        i++;
        bits >>= 4;
        p += 5;
        x = curX;
        y = curY;
    }
    return 0;

found:
    *out1 = p[2];
    *out2 = p[3];
    ofs = 6;
    if (bits & 1) {
        k = p[11] * 2 + 12;
        v = p[k];
        k = k + v + v * 2;
        v = p[k + 1];
        k += v;
        v = p[k + 2];
        if (v != 0) {
            if ((v & 0xff) != 0) {
                k += v & 0xff;
                k = k + (v & 0xff) * 2 + 2;
            }
            if (v & 0xff00) {
                v >>= 8;
                k = v + k + v * 2 + 2;
            }
        }
        v = p[k + 3];
        if (v != 0) {
            m = v & 0xff;
            if (m != 0)
                k = k + m * 4 + 1;
            if (v & 0xff00) {
                v >>= 8;
                k = k + v * 4 + 1;
            }
        }
        v = p[k + 4];
        k += v * 7;
        v = p[k + 5];
        ofs = k + v * 6 + 6;
    }

    rec = p + ofs;
    h2 = rec[2];
    h4 = rec[4];
    h0 = rec[0];
    c1 = rec[1];
    h3 = rec[3];
    n = rec[5];
    rec += 6;
    vbase = rec + n * 2;
    bptr = (unsigned char *)vbase + vbase[0] * 6 + 4;
    q = quadOut;

    if (h0 & 0x4000) {
        q->x = x;
        q->y = y;
        q->col = c1;
        q->attr = *bptr++;
        q++;
        vp = rec;
        for (m = n; m > 0; m--) {
            q->x = vp[0];
            q->y = vp[1];
            q->col = c1;
            q->attr = *bptr++;
            vp += 2;
            q++;
        }
        q->col = c1;
        q->x = curX;
        q->y = curY;
        q->attr = *bptr++;
        q++;
    }

    k = (h0 & 0xff) + 1;
    for (; k > 0; k--) {
        q->x = x;
        q->y = y;
        q->col = h2;
        q->attr = *bptr++;
        q++;
        vp = rec;
        for (m = n; m > 0; m--) {
            q->x = vp[0];
            q->y = vp[1];
            q->col = h2;
            q->attr = *bptr++;
            vp += 2;
            q++;
        }
        q->col = h2;
        q->x = curX;
        q->y = curY;
        q->attr = *bptr++;
        q++;
        h2 -= h4;
    }

    if (h0 & 0x8000) {
        q->x = x;
        q->y = y;
        q->col = h3;
        q->attr = *bptr++;
        q++;
        {
            short *vq = rec;
        for (m = n; m > 0; m--) {
                q->x = vq[0];
                q->y = vq[1];
                q->col = h3;
                q->attr = *bptr++;
                vq += 2;
                q++;
            }
        }
        q->x = curX;
        q->y = curY;
        q->col = h3;
        q->attr = *bptr;
        q++;
    }

    vp = vbase;
    n = vp[0];
    if (n != 0) {
        for (k = n; k > 0; k--) {
            q->x = vp[1];
            q->col = vp[2];
            q->y = vp[3];
            vp += 3;
            q++;
        }
    }

    tail = vp[1];
    n = vp[tail + 2];
    vp += tail;
    o = polyOut;

    if (n != 0) {
        short c0, fa, fc;
        m = n & 0xff;
        if (m != 0) {
            c0 = vp[3];
            c1 = vp[4];
            total += m;
            fa = ((c1 ^ c0) & 0xff) ^ c0;
            fc = ((c1 ^ c0) & 0xff) ^ c1;
            for (; m > 0; m--) {
                o->f0 = vp[5] & 0xff;
                o->f2 = vp[5] >> 8;
                o->f4 = vp[6] & 0xff;
                o->f6 = vp[6] >> 8;
                o->f8 = c0;
                o->fA = fa;
                o->fC = fc;
                o->fE = c1;
                o->f10 = vp[7];
                o->f12 = 0;
                vp += 3;
                o++;
            }
            vp += 2;
        }
        m = n >> 8;
        if (m != 0) {
            c0 = vp[3];
            c1 = vp[4];
            total += n;
            fa = ((c1 ^ c0) & 0xff) ^ c0;
            fc = ((c1 ^ c0) & 0xff) ^ c1;
            for (; m > 0; m--) {
                o->f0 = vp[5] & 0xff;
                o->f2 = vp[5] >> 8;
                o->f4 = vp[6] & 0xff;
                o->f6 = vp[6] >> 8;
                o->f8 = c0;
                o->fA = fa;
                o->fC = fc;
                o->fE = c1;
                o->f10 = vp[7];
                o->f12 = 0;
                vp += 3;
                o++;
            }
            vp += 2;
        }
    }

    n = vp[3];
    if (n != 0) {
        m = n & 0xff;
        if (m != 0) {
            short c0 = vp[7];
            short c1 = vp[8];
            total += m;
            for (; m > 0; m--) {
                o->f12 = 0;
                o->f0 = vp[5] & 0xff;
                o->f2 = vp[5] >> 8;
                o->f4 = vp[6] & 0xff;
                o->f6 = vp[6] >> 8;
                o->f8 = c0;
                o->fE = c1;
                o->f10 = vp[4];
                o->fA = ((c1 ^ c0) & 0xff) ^ c0;
                o->fC = ((c1 ^ c0) & 0xff) ^ c1;
                vp += 4;
                o++;
            }
            vp += 1;
        }
        m = n >> 8;
        if (m != 0) {
            short c0 = vp[7];
            short c1 = vp[8];
            total += m;
            for (; m > 0; m--) {
                o->f12 = 0;
                o->f0 = vp[5] & 0xff;
                o->f2 = vp[5] >> 8;
                o->f4 = vp[6] & 0xff;
                o->f6 = vp[6] >> 8;
                o->f8 = c0;
                o->fE = c1;
                o->f10 = vp[4];
                o->fA = ((c1 ^ c0) & 0xff) ^ c0;
                o->fC = ((c1 ^ c0) & 0xff) ^ c1;
                vp += 4;
                o++;
            }
            vp += 1;
        }
    }

    n = vp[4];
    if (n != 0) {
        total += n;
        if (n > 0) {
            for (; n > 0; n--) {
                o->f12 = 0;
                o->f0 = vp[5] & 0xff;
                o->f2 = vp[5] >> 8;
                o->f4 = vp[6] & 0xff;
                o->f6 = vp[6] >> 8;
                o->f10 = vp[7];
                o->f8 = vp[8];
                o->fA = vp[9];
                o->fC = vp[10];
                o->fE = vp[11];
                vp += 7;
                o++;
            }
        }
    }

    n = vp[5];
    if (n != 0) {
        total += n;
            for (k = n; k > 0; k--) {
            short *r = vp + 6;
            for (; n > 0; n--) {
                o->f12 = 1;
                o->f0 = r[0] & 0xff;
                o->f2 = r[0] >> 8;
                o->f4 = r[1];
                o->f10 = r[2];
                o->f8 = r[3];
                o->fA = r[4];
                o->fC = r[5];
                r += 6;
                o++;
            }
        }
    }

    return total + 1;
}
