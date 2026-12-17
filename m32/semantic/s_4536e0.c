/* Imported semantic C from tfe-decomp-work/probes/screen_4536e0/BEST_DRAFT.c */
/* PORT NOTES
 * Target: PC.EXE VA 0x004536e0 (TU 26, GAME), 1526 B code / 1536 B span.
 * __fastcall (Pos3 *p1, Pos3 *p2, int range, int index, int a4, int a5,
 *              unsigned char flags) -- ret 0x14, frame 0x34, pushes
 *              ebx/ebp/esi/edi.
 * AnimInfo table walk: mark the entry's field0 busy bit, reject entries whose
 * visibility masks are clear, then clip each billboard segment of the short
 * record stream against the view cone, project the end points and emit the
 * two screen angles through fn_453690(a1, a2, 1).
 */
#include <string.h>

typedef struct AnimInfo {
    unsigned int field0;        /* +0x00 */
    unsigned int field4;        /* +0x04 */
    unsigned short pad8;        /* +0x08 */
    short fieldA;               /* +0x0a */
    short fieldC;               /* +0x0c */
    unsigned char padE[10];     /* +0x0e */
    int field18;                /* +0x18 */
    short *field1c;             /* +0x1c */
    unsigned char pad20[4];     /* +0x20 */
} AnimInfo;

typedef struct Pos3 {
    int x, y, z;
} Pos3;

extern AnimInfo *g_00a2fa00;
extern int __fastcall fn_41ae40(int x);
extern int __fastcall fn_41ae90(int dx, int dy);
extern void __fastcall fn_453690(unsigned short a, unsigned short b, unsigned char flag);

/* Decode one child record; returns the short index of its next field. */
static __inline int walk(short *t, int i)
{
    int k = i + t[i + 5] * 2 + 6;
    int j = t[k];
    int c;

    j = k + j * 3;
    j += t[j + 1];
    c = t[j + 2];
    if (c != 0) {
        if (c & 0xff)
            j += (c & 0xff) * 3 + 2;
        if (c & 0xff00)
            j += (c >> 8) * 3 + 2;
    }
    c = t[j + 3];
    if (c != 0) {
        if (c & 0xff)
            j += (c & 0xff) * 4 + 1;
        if (c & 0xff00)
            j += (c >> 8) * 4 + 1;
    }
    j += t[j + 4] * 7;
    j = j + t[j + 5] * 6 + 6;
    return j;
}

void __fastcall t_4536e0(Pos3 *p1, Pos3 *p2, int range, int index, int a4,
                        int a5, unsigned char flags)
{
    short *rec;
    int a1, a2;
    short sy, sx;
    int ex, ey, nx, nz, v20, v40, count;
    unsigned int field18, v34, m1, m2, f;

    f = g_00a2fa00[index].field0;
    if (f & 0x20)
        return;
    f |= 0x20;
    g_00a2fa00[index].field0 = f;
    if (flags & 1) {
        m1 = 0x2000000;
        m2 = 0x400000;
    } else {
        m1 = 0x10000;
        m2 = 0x48080000;
    }
    m2 += 0x800;
    if (f & m1)
        return;
    v34 = f & m2;
    if (v34 == 0 && g_00a2fa00[index].field18 == 0)
        return;
    field18 = g_00a2fa00[index].field18;
    rec = g_00a2fa00[index].field1c;
    sx = *rec++;
    count = g_00a2fa00[index].field4 & 0xf;
    sy = *rec++;
    if (count <= 0)
        return;

    do {
        ey = rec[1];
        ex = rec[0];
        nz = -rec[2];
        v40 = field18 & 0xf;
        nx = rec[3];
        if (v40 != 0 || v34 != 0) {
            if (flags & 8) {
                v20 = nx * (p2->z - sy) + nz * (p2->x - sx);
                if (v20 < 0)
                    goto next;
                v20 = nx * (p1->z - sy) + nz * (p1->x - sx);
                if (v20 < -(range << 12))
                    goto next;
                if (v20 > (range << 12))
                    goto next;
            } else {
                v20 = nx * (p1->z - sy) + nz * (p1->x - sx);
                if (v20 < 0)
                    goto next;
                if (v20 > (range << 12))
                    goto next;
            }
            if (v34 == 0) {
                int bit1 = field18 & 1;
                int di = 6;
                int si;

                if (bit1)
                    di = walk(rec, 6);
                si = di;
                if (field18 & 0xa)
                    si = walk(rec, di);
                if (bit1 && p1->y <= rec[9] && p1->y >= rec[7] - 50)
                    goto after;
                if ((field18 & 2) && p1->y <= rec[di + 3] && p1->y >= rec[di + 1])
                    goto after;
                if ((field18 & 4) && p1->y <= rec[si + 3] && p1->y >= rec[si + 1] - 50)
                    goto after;
                goto next;
            }
        after:
            {
            int ddx = ex - sx;
            int ddz = ey - sy;
            int dist2, dot, prod, t1, t2;
            short c1, c2;

            v20 >>= 12;
            dist2 = ddx * ddx + ddz * ddz;
            if (dist2 == 0)
                goto next;
            dot = ddz * (p1->z - sy) + ddx * (p1->x - sx);
            prod = fn_41ae40(range * range - v20 * v20) * fn_41ae40(dist2);
            t1 = dot + prod;
            t2 = dot - prod;
            if (t1 < 0 && t2 < 0)
                goto next;
            if (t2 > dist2 && t1 > dist2)
                goto next;
            c1 = (t2 >= 0 && t2 <= dist2);
            c2 = (t1 >= 0 && t1 <= dist2);
            if (c1 == 0 && c2 == 0) {
                a1 = fn_41ae90(ex - p2->x, p2->z - ey) << 4;
                a2 = fn_41ae90(sx - p2->x, p2->z - sy) << 4;
            } else if (c1 == 0) {
                int y = p2->z - t1 * ddz / dist2 - sy;
                int x = t1 * ddx / dist2 - p2->x + sx;

                a1 = fn_41ae90(x, y) << 4;
                a2 = fn_41ae90(sx - p2->x, p2->z - sy) << 4;
            } else if (c2 == 0) {
                int x = t2 * ddx / dist2 + sx - p2->x;
                int y = p2->z - t2 * ddz / dist2 - sy;

                a1 = fn_41ae90(ex - p2->x, p2->z - ey) << 4;
                a2 = fn_41ae90(x, y) << 4;
            } else {
                int x1 = t1 * ddx / dist2 + sx - p2->x;
                int y1 = p2->z - t1 * ddz / dist2 - sy;
                int y2 = p2->z - t2 * ddz / dist2 - sy;
                int x2 = t2 * ddx / dist2 + sx - p2->x;

                a2 = fn_41ae90(x2, y2) << 4;
                a1 = fn_41ae90(x1, y1) << 4;
            }
            fn_453690(a1, a2, 1);
            }
        }
    next:
        if (v40) {
            rec = rec + rec[5];
            rec += 5;
            sx = ex;
            sy = ey;
        } else {
            rec += 5;
            sx = ex;
            sy = ey;
        }
        field18 >>= 4;
    } while (--count);
}
