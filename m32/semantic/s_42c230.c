/* Imported semantic C from tfe-decomp-work/probes/screen_42c230/BEST_DRAFT.c */
#include <stdlib.h>
/* PORT NOTES:
 * t_42c230 (PC.EXE 0x0042c230..0x0042cde2, TU 14). Trail-ring subdivision and
 * POLY packet emission: walks the eight 0x64-byte entries at g_00a37d80 through
 * their s5e/s60/s62 ring cursors, smooths and subdivides the segment between the
 * ring head and tail, transforms points through g_546bd8 and writes 0x20-byte
 * packets at g_00a2d7d0 while advancing the packet count g_00a2d7e0.
 * MSVC 5.0 SP3 CL 11.00.7022, /nologo /Gr /O2 /c.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;

typedef struct SVector { s16 vx, vy, vz, pad; } SVector;
typedef struct Vec3s { s16 x, pad0, y, pad1, z, pad2; } Vec3s;
typedef struct Vec3i { int x, y, z; } Vec3i;
typedef struct Mat3x3s { s16 m00, m01, m02, m10, m11, m12, m20, m21, m22; } Mat3x3s;
typedef struct Ent Ent;

typedef struct OutRec {
    int f00;
    int f04;
    s16 x0, y0;
    int f0c;
    s16 x1, y1;
    int f14;
    s16 x2, y2;
    s16 f1c, pad1e;
} OutRec;

/* One trail ring entry.  The s5e/s60/s62 shorts at +0x5e form the ring cursor
 * that the renderer walks; everything else is reached relative to it. */
typedef struct Entry {
    Ent *a, *b;             /* +0x00, +0x04 */
    SVector pts[10];        /* +0x08 .. +0x57 */
    s16 s58, s5a, s5c;      /* smoothed segment state */
    s16 s5e, s60, s62;      /* ring cursor */
} Entry;

#define ENTRY_AT(e)   ((Entry *)((e) - 0x2f))    /* entry whose s5e is (e)  */
#define ENTRY_PTS(e)  ((SVector *)((e) - 0x2b))  /* pts[] of that entry    */

extern OutRec *g_00a2d7d0;
extern int g_00a2d7e0;
extern int g_00a2d7e4;
extern int *g_00a2d814;
extern int g_00a366b8;
extern s16 g_00a365de;
extern int g_00a36604;
extern int g_00a37238;
extern Entry g_00a37d80[8];
extern char g_00a5c680[];
extern SVector g_546b60;
extern SVector g_546b68;
extern SVector g_546b70;
extern SVector g_546b96[4];
extern int g_546bb8;
extern Mat3x3s g_546bd8;
extern short g_00546bd8, g_00546bda, g_00546bdc, g_00546bde;
extern short g_00546be0, g_00546be2, g_00546be4, g_00546be6, g_00546be8;
extern short g_00546bae;
extern s16 g_546bb0, g_546bb2;
extern int g_546c38, g_546c3c, g_546c40;
extern Vec3i g_5d9418;

extern void __fastcall fn_40bd90(Mat3x3s *m, Vec3s *v, int *out);
extern void __fastcall fn_40c460(Ent *e, SVector *out);
extern int __fastcall fn_41ae40(int x);
extern void __fastcall fn_425b80(Vec3i *p);
extern void __fastcall fn_425bb0(short *v, short *unused, short *out);
extern void __fastcall fn_454d20(void *tbl, OutRec *out);
extern void __fastcall fn_4585e0(char *p);
extern void __fastcall fn_458630(char *p);
extern void __fastcall fn_45ef80(Vec3i *p, SVector *out, float f);

void __fastcall t_42c230(void)
{
    OutRec *out = g_00a2d7d0;
    register unsigned short uv;
    int uvBase, color, uvA, uvB;
    SVector apt, bpt, np, p;
    OutRec *out0;
    short *entry;
    short *os;
    int dist, t, i0, cnt, shade, n, ns, step, i;
    s16 dX, dY, dZ;
    int *q;

    if (g_00a366b8 == 1) {
        color = 0x3c;
        uv = g_00a365de + 0x1f;
        uvBase = g_00a36604;
    } else {
        color = ((g_00a37238 + 2) * 5 << 2) & 0xff;
        uvBase = g_00a36604;
        uv = g_00a365de + 0x5f;
    }
    uvA = (uvBase % 0x10000) * 0x10000 + 0xe000;
    uvB = ((uv & 0xffff) << 16) + 0xe020;

    for (entry = &g_00a37d80[0].s5e; entry < &g_00a37d80[8].s5e; entry += 0x32) {
        if (entry[2] == 0) continue;
        t = entry[0] + entry[1];
        if (t >= 10) t -= 10;
        i0 = t - 1;
        if (i0 < 0) i0 += 10;
        fn_40c460(ENTRY_AT(entry)->a, &apt);
        fn_40c460(ENTRY_AT(entry)->b, &bpt);
        dY = bpt.vy - ENTRY_PTS(entry)[i0].vy;
        dX = bpt.vx - ENTRY_PTS(entry)[i0].vx;
        dZ = bpt.vz - ENTRY_PTS(entry)[i0].vz;
        dist = fn_41ae40(dX * dX + dZ * dZ + dY * dY);
        if (dist > 25) {
            dX = dX * 25 / dist;
            dY = dY * 25 / dist;
            dZ = dZ * 25 / dist;
        }
        entry[-3] += (dX - entry[-3]) >> 1;
        entry[-2] += (dY - entry[-2]) >> 1;
        entry[-1] += (dZ - entry[-1]) >> 1;
        ENTRY_PTS(entry)[t].vx = ENTRY_PTS(entry)[i0].vx + dX;
        ENTRY_PTS(entry)[t].vy = ENTRY_PTS(entry)[i0].vy + dY;
        ENTRY_PTS(entry)[t].vz = ENTRY_PTS(entry)[i0].vz + dZ;
        fn_4585e0(g_00a5c680);
        fn_458630(g_00a5c680);

        t = entry[1] + entry[0];
        if (t >= 10) t -= 10;
        p = ENTRY_PTS(entry)[t];
        out0 = out;
        os = &out->y1;
        shade = entry[-3];
        n = entry[-2];
        step = entry[-1];
        cnt = 0;
        dX = bpt.vx - p.vx;
        dY = bpt.vy - p.vy;
        dZ = bpt.vz - p.vz;
        do {
            dist = fn_41ae40(dX * dX + dZ * dZ + dY * dY);
            if (dist > 25) {
                dX = dX * 25 / dist;
                dY = dY * 25 / dist;
                dZ = dZ * 25 / dist;
            }
            shade += (dX - shade) >> 1;
            n += (dY - n) >> 1;
            step += (dZ - step) >> 1;
            np.vx = p.vx + shade;
            np.vy = p.vy + n;
            np.vz = p.vz + step;
            if (g_00a2d7e0 == 0x280) goto finish;
            g_546b60 = apt;
            g_546b68 = p;
            g_546b70 = np;
            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60, (int *)&g_5d9418);
            g_5d9418.x += g_546c38;
            g_5d9418.y += g_546c3c;
            g_5d9418.z += g_546c40;
            g_546b96[3].vx = (s16)g_5d9418.z;
            fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b70, (int *)&g_5d9418);
            g_5d9418.x += g_546c38;
            g_5d9418.y += g_546c3c;
            g_5d9418.z += g_546c40;
            g_546b96[3].vz = (s16)g_5d9418.z;
            fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);
            fn_425bb0((short *)&g_546b68, (short *)&g_546b96[1], &g_546bb0);
            *(int *)&os[-7] = 0x26000000;
            os[-5] = g_546b96[0].vx;
            os[-4] = g_546b96[0].vy;
            os[-1] = g_546b96[1].vx;
            os[0] = g_546b96[1].vy;
            os[3] = g_546b96[2].vx;
            os[4] = g_546b96[2].vy;
            *(int *)&os[-3] = uvA;
            *(int *)&os[1] = uvB;
            t = g_546b96[3].vx / 4;
            g_546bb8 = t;
            if (t < 0) t = 0;
            if (t > 0x7ff) t = 0x7ff;
            g_546bb8 = t;
            os[5] = 0xe220;
            fn_454d20(g_00a2d814 + t, out);
            out++;
            os += 0x10;
            g_00a2d7e0++;
            cnt++;
            p.vx = np.vx;
            p.vy = np.vy;
            p.vz = np.vz;
            dX = bpt.vx - p.vx;
            dY = bpt.vy - p.vy;
            dZ = bpt.vz - p.vz;
        } while (dX * dX + dY * dY + dZ * dZ > 0x271);

        if (g_00a2d7e0 == 0x280) goto finish;
        g_546b60 = apt;
        g_546b68 = p;
        g_546b70 = bpt;
        fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60, (int *)&g_5d9418);
        g_5d9418.x += g_546c38;
        g_5d9418.y += g_546c3c;
        g_5d9418.z += g_546c40;
        g_546b96[3].vx = (s16)g_5d9418.z;
        fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
        fn_40bd90(&g_546bd8, (Vec3s *)&g_546b70, (int *)&g_5d9418);
        g_5d9418.x += g_546c38;
        g_5d9418.y += g_546c3c;
        g_5d9418.z += g_546c40;
        g_546b96[3].vz = (s16)g_5d9418.z;
        fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);
        fn_40bd90(&g_546bd8, (Vec3s *)&g_546b68, (int *)&g_5d9418);
        g_5d9418.x += g_546c38;
        g_5d9418.y += g_546c3c;
        g_5d9418.z += g_546c40;
        g_546b96[3].vy = (s16)g_5d9418.z;
        fn_45ef80(&g_5d9418, &g_546b96[1], 1.0f);

        out->f04 = 0x26000000 + color * 0x010101;
        out->x0 = g_546b96[0].vx;
        out->y0 = g_546b96[0].vy;
        out->x1 = g_546b96[1].vx;
        out->y1 = g_546b96[1].vy;
        out->x2 = g_546b96[2].vx;
        out->y2 = g_546b96[2].vy;
        out->f0c = uvA;
        out->f14 = uvB;
        t = g_546b96[3].vx / 4;
        g_546bb8 = t;
        if (t < 0) t = 0;
        if (t > 0x7ff) t = 0x7ff;
        g_546bb8 = t;
        os[5] = 0xe220;
        fn_454d20(g_00a2d814 + t, out);
        out++;
        os += 0x10;
        g_00a2d7e0++;

        for (i = 0; i < cnt; i++)
            out0[i].f04 = 0x26000000 + (((i + entry[1]) * color) / (cnt + entry[1])) * 0x010101;

        ns = entry[1];
        if (ns >= 1) {
            step = color * ns;
            do {
                t = ns + entry[0];
                if (t >= 10) t -= 10;
                i0 = t - 1;
                if (i0 < 0) i0 += 10;
                if (g_00a2d7e4 == 0x310) goto finish;
                shade = (step - color) / (cnt + entry[1]);
                if (g_00a2d7e0 == 0x280) goto finish;
                g_546b60 = apt;
                g_546b68 = ENTRY_PTS(entry)[t];
                g_546b70 = ENTRY_PTS(entry)[i0];
                dist = g_00546bd8 * apt.vx + g_00546bda * apt.vy + g_00546bdc * apt.vz;
                g_5d9418.x = dist >> 12;
                dist = g_00546bde * apt.vx + g_00546be0 * apt.vy + g_00546be2 * apt.vz;
                g_5d9418.y = dist >> 12;
                dist = g_00546be4 * apt.vx + g_00546be6 * apt.vy + g_00546be8 * apt.vz;
                g_5d9418.z = dist >> 12;
                fn_425b80(&g_5d9418);
                g_546b96[3].vx = (s16)g_5d9418.z;
                fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
                fn_40bd90(&g_546bd8, (Vec3s *)&g_546b70, (int *)&g_5d9418);
                g_5d9418.x += g_546c38;
                g_5d9418.y += g_546c3c;
                g_5d9418.z += g_546c40;
                g_546b96[3].vz = (s16)g_5d9418.z;
                fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);
                g_5d9418.x = ((g_00546bd8 * g_546b68.vx + g_00546bda * g_546b68.vy + g_00546bdc * g_546b68.vz) >> 12) + g_546c38;
                g_5d9418.y = ((g_00546bde * g_546b68.vx + g_00546be0 * g_546b68.vy + g_00546be2 * g_546b68.vz) >> 12) + g_546c3c;
                g_5d9418.z = ((g_00546be4 * g_546b68.vx + g_00546be6 * g_546b68.vy + g_00546be8 * g_546b68.vz) >> 12) + g_546c40;
                g_546b96[3].vy = (s16)g_5d9418.z;
                fn_45ef80(&g_5d9418, &g_546b96[1], 1.0f);
                *(int *)&os[-7] = 0x26000000 + shade * 0x010101;
                os[-5] = g_546b96[0].vx;
                os[-4] = g_546b96[0].vy;
                os[-1] = g_546b96[1].vx;
                os[0] = g_546b96[1].vy;
                os[3] = g_546b96[2].vx;
                os[4] = g_546b96[2].vy;
                *(int *)&os[-3] = uvA;
                *(int *)&os[1] = uvB;
                t = g_546b96[3].vx / 4;
                if (t < 0) t = 0;
                if (t > 0x7ff) t = 0x7ff;
                os[5] = 0xe220;
                fn_454d20(g_00a2d814 + t, out);
                out++;
                os += 0x10;
                g_00a2d7e0++;
                step -= color;
                ns--;
            } while (ns >= 1);
        }

        entry[1]++;
        t = entry[0] + entry[1];
        if (t >= 10) t -= 10;
        if (entry[0] != t) {
            entry[0]++;
            entry[1]--;
            if (entry[0] > 9) entry[0] = entry[0] - 10;
        }
    }
finish:
    g_00a2d7d0 = out;
}
