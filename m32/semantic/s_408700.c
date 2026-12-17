/* Imported semantic C from /home/thiago/Downloads/tfe-rea/tfe-decomp-work/probes/screen_408700/BEST_DRAFT.c */
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/*
 * probes/r_408700/cand.c
 * PORT NOTES:
 * - Reconstruction of PC.EXE 0x00408700: per-object angular-window culling
 *   over two interleaved views of a 10-byte-record array at g_00a69370
 *   (the second view is exactly 200 records later), updating four direction
 *   accumulators and a flag byte.
 */
extern short g_00a69370[];
extern int g_00a6a310;
extern int g_004c6560;
extern int g_00a692c4;
extern int g_00a692cc;
extern int g_00a692e4;
extern int g_00a692ec;
extern short g_00a6933c;
extern int g_00a692a4;
extern int g_00a692ac;
extern int g_00a692b4;
extern int g_00a692bc;

extern short __fastcall fn_40d010(int x);
extern short __fastcall fn_40cff0(int x);
extern short __fastcall fn_41ad00(int owner);

void __fastcall t_408700(int arg0, int unused)
{
    int flags, end, j, raw1, i;
    short *p;
    int start, raw0;
    (void)unused;

    if (g_00a6a310 <= 0)
        return;
    p = g_00a69370 + 3;
    i = 0;
    do {
        short *scan;
        int x, y, ok1, ok2;
        short *mirror;

        mirror = p + 997;
        raw0 = mirror[0];
        raw1 = mirror[1];
        start = raw0 - arg0;
        end = raw1 + arg0;
        if (start > end)
            end += 0x10000;

        j = 0;
        if (g_00a6a310 > 0) {
            scan = g_00a69370 + 1001;
            for (;;) {
                if (j != i) {
                    x = scan[-1] - arg0;
                    y = arg0 + scan[0];
                    if (x > y)
                        y += 0x10000;
                    ok1 = (end >= x && end <= y) ||
                          (end + 0x10000 >= x && end + 0x10000 <= y);
                    ok2 = (start >= x && start <= y) ||
                          (start + 0x10000 >= x && start + 0x10000 <= y);
                    if (ok1 && ok2 && !(start >= x && end <= y)) {
                        if (start + 0x10000 < x)
                            break;
                        if (end + 0x10000 > y)
                            break;
                    }
                }
                j++;
                scan += 5;
                if (j >= g_00a6a310)
                    break;
            }
        }

        j = 0;
        if (g_00a6a310 > 0) {
            scan = g_00a69370 + 1001;
            for (;;) {
                if (j != i) {
                    x = scan[-1];
                    y = scan[0];
                    ok1 = (x <= raw0 && y >= raw0) ||
                          (x <= raw0 + 0x10000 && y >= raw0 + 0x10000);
                    ok2 = (x <= raw1 && y >= raw1) ||
                          (x <= raw1 + 0x10000 && y >= raw1 + 0x10000);
                    if (ok1 && ok2 && !(x <= raw0 && y >= raw1)) {
                        if (raw0 + 0x10000 < x)
                            break;
                        if (raw1 + 0x10000 > y)
                            break;
                    }
                }
                j++;
                scan += 5;
                if (j >= g_00a6a310)
                    break;
            }
        }

        {
            int s = p[-3];
            int f = p[-2];
            int v, w, w2, sx, cx, a2, c2, base, d2, sum, q, cval, dval;
            int base2, a22, c22, d22, sum2, q2;

            flags = 0;
            cval = p[-1];
            dval = p[0];
            v = (short)fn_41ad00(g_004c6560);
            if (!((v >= start && v <= end) ||
                  (v + 0x10000 >= start && v + 0x10000 <= end))) {
                w = (short)g_00a6933c;
                if (!((w >= start && w <= end) ||
                      (w + 0x10000 >= start && w + 0x10000 <= end)))
                    goto writeback;
            }

            sx = (short)fn_40d010(v);
            cx = (short)fn_40cff0(v);
            base = g_00a692e4 + ((((cx * 3) * 5) << 2) >> 14);
            a2 = (((cx * 3) * 5) << 2) >> 14;
            c2 = (((sx * 3) * 5) << 2) >> 14;
            d2 = c2 - g_00a692ec;
            g_00a692a4 = base << 8;
            g_00a692ac = (-d2) << 8;
            sum = (base + cval) * s + (d2 + dval) * f;
            if (sum >= 0)
                flags = 2;
            q = g_00a692e4 - a2;
            w = -(g_00a692ec + c2);
            g_00a692b4 = q << 8;
            g_00a692bc = (-w) << 8;
            sum = (cval + q) * s + (dval + w) * f;
            if (sum >= 0)
                flags |= 4;

            w2 = (short)g_00a6933c;
            sx = (short)fn_40d010(w2);
            cx = (short)fn_40cff0(w2);
            a22 = ((cx * 15) * 4) >> 14;
            c22 = ((sx * 15) * 4) >> 14;
            base2 = g_00a692c4 + (((cx * 15) * 4) >> 14);
            d22 = c22 - g_00a692cc;
            g_00a692a4 = base2 << 8;
            g_00a692ac = (-d22) << 8;
            sum2 = (base2 + cval) * s + (d22 + dval) * f;
            if (sum2 >= 0)
                flags |= 8;
            q2 = g_00a692c4 - a22;
            w2 = -(g_00a692cc + c22);
            g_00a692b4 = q2 << 8;
            g_00a692bc = (-w2) << 8;
            sum2 = (cval + q2) * s + (dval + w2) * f;
            if (sum2 >= 0)
                flags |= 0x10;
        }
writeback:
        *((char *)mirror + 9) = (char)flags;
        p[-2] = (short)end;
        p[-3] = (short)start;
        mirror[1] = (short)raw1;
        mirror[0] = (short)raw0;
        i++;
        p += 5;
    } while (i < g_00a6a310);
}
