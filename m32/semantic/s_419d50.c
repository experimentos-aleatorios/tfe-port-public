/* Imported semantic C from tfe-decomp-work/probes/screen_419d50/BEST_DRAFT.c */
#include <stdlib.h>
#include <string.h>
#pragma optimize("a", on)
#pragma optimize("t", on)

/*
 * PORT NOTES:
 * Target: PC.EXE @ 0x00419d50 (2530 B code / 2544 B span) -- GAME / TU 11.
 * Signature: void __fastcall t_419d50(int a, int b, int c)  (ret 0x4 => 1 stack arg).
 * Edge/quad bin walker: builds a compacted edge list from the projected quads,
 * pairs matching opposite edges, walks the edge tree for the edge containing a
 * reference point, then interpolates position/texture for the four corners and
 * emits two triangles per corner through fn_419150 (plus optional fn_4194c0).
 * Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c).
 */

typedef struct Vtx {
    short v[4];
} Vtx;

typedef struct Vec3s {
    short v[4];
} Vec3s;

typedef union UV {
    unsigned short w;
    struct {
        unsigned char u, v;
    } c;
} UV;

/* 0x14-byte projected quad; f12 is the high half of the 32-bit w at +0x10. */
typedef struct Quad {
    union { int f00; unsigned short p[2]; } a;   /* +0x00 */
    union { int f04; unsigned short p[2]; } b;   /* +0x04 */
    UV uv[4];                                    /* +0x08 */
    union {
        int f10;
        struct { short lo, f12; } h;
    } u;                                         /* +0x10 */
} Quad;

/* 0x30-byte edge record */
typedef struct Edge {
    int f[4];     /* +0x00 */
    int idx[4];   /* +0x10 */
    int flag[4];  /* +0x20 */
} Edge;

typedef struct Draw {
    int f00, f04, f08, f0c, f10;
    Vec3s *f14;
} Draw;

extern short g_00a5f640, g_00a5f642, g_00a5f644, g_00a5f648, g_00a5f64a;
extern Vtx g_00a5f660[];
extern Edge g_00a5f880[];
extern Quad g_00a5fe80[];
extern void *g_00a5f870, *g_00a5f860, *g_00a5c810;
extern char g_00a5c840[], g_00a5d240[], g_00a5de40[];

extern int __fastcall fn_418d80(void);
extern int __fastcall fn_419150(int a, int b, int c, int d, Vec3s *p1,
                                Vec3s *p2, Vec3s *p3);
extern void __fastcall fn_4194c0(Draw *d);

void __fastcall t_419d50(int a, int b, int c)
{
    Draw dr;
    Vec3s ptA, ptB;
    Edge *e;
    int i, j, h, k, cnt;
    int h0, h1, h2;
    int f0, f1, qf10;
    int ang, inv, u, v, pu, pv, pa, pb, comp, sgn, s;
    Quad *q;
    Vtx *v0, *v1;
    Vtx *m0, *m1;

    g_00a5f648 = (short)b;
    g_00a5f64a = (short)c;
    g_00a5f870 = g_00a5c840;
    g_00a5f860 = g_00a5d240;
    g_00a5c810 = g_00a5de40;
    g_00a5f648 = (short)b;
    g_00a5f64a = (short)c;

    if (g_00a5f642 < 0) {
        int t = g_00a5fe80[0].a.f00 & 0xffff;
        int w = ((g_00a5f640 - g_00a5f660[t].v[0]) * c
                 - (g_00a5f644 - g_00a5f660[t].v[2]) * b) >> 12;

        ptA.v[0] = (short)(((w * c) >> 12) + g_00a5f660[t].v[0]);
        ptA.v[1] = g_00a5f642;
        ptA.v[2] = (short)(g_00a5f660[t].v[2] - ((w * b) >> 12));
    }

    cnt = a;
    e = g_00a5f880;
    for (i = 0; i < a; i++) {
        if (i >= 0x20)
            break;
        if (g_00a5fe80[i].u.h.f12) {
            cnt--;
        } else {
            e->flag[3] = 0;
            e->f[0] = g_00a5fe80[i].a.p[0];
            e->f[1] = g_00a5fe80[i].a.p[1];
            e->flag[2] = 0;
            e->f[2] = g_00a5fe80[i].b.p[1];
            e->flag[1] = 0;
            e->f[3] = g_00a5fe80[i].b.p[0];
            e->flag[0] = 0;
            e++;
        }
    }

    for (j = 0; j < cnt; j++) {
        if (j >= 0x20)
            break;
        for (h = 0; h < 4; h++) {
            h1 = (h + 1) & 3;
            h0 = (h - 1) & 3;
            h2 = (h1 + 1) & 3;
            if (g_00a5f880[j].flag[h])
                continue;
            {
                Edge *ep = g_00a5f880;
                for (k = 0; k < cnt; k++, ep++) {
                    if (k >= 0x20)
                        break;
                    if (ep->flag[h2])
                        continue;
                    if (g_00a5f880[j].f[h] != ep->f[h0])
                        continue;
                    if (g_00a5f880[j].f[h1] != ep->f[h2])
                        continue;
                    g_00a5f880[j].flag[h] = 1;
                    ep->flag[h2] = 1;
                    g_00a5f880[j].idx[h] = k;
                    ep->idx[h2] = j;
                    break;
                }
            }
        }
    }

    i = 0;
    if (g_00a5f642 < 0) {
        for (;;) {
            if (ptA.v[1] < g_00a5f660[g_00a5f880[i].f[0]].v[1]
                && g_00a5f880[i].flag[0]) {
                i = g_00a5f880[i].idx[0];
                continue;
            }
            if (ptA.v[1] >= g_00a5f660[g_00a5f880[i].f[2]].v[1]
                && g_00a5f880[i].flag[2]) {
                i = g_00a5f880[i].idx[2];
                continue;
            }
            break;
        }
        if (abs(c) > abs(b)) {
            comp = 0;
            sgn = (c <= 0) ? -1 : 1;
        } else {
            comp = 2;
            sgn = (b >= 0) ? -1 : 1;
        }
        s = ptA.v[comp] * sgn;
        for (;;) {
            if (s < g_00a5f660[g_00a5f880[i].f[0]].v[comp] * sgn
                && g_00a5f880[i].flag[3]) {
                i = g_00a5f880[i].idx[3];
                continue;
            }
            if (s < g_00a5f660[g_00a5f880[i].f[1]].v[comp] * sgn)
                break;
            if (!g_00a5f880[i].flag[1])
                break;
            i = g_00a5f880[i].idx[1];
        }
    }

    /* ---- corner 0: f[0], f[1]; uv 0, 1; draw id 2 ---- */
    q = &g_00a5fe80[i];
    m0 = &g_00a5f660[q->a.p[0]];
    m1 = &g_00a5f660[q->b.p[1]];
    ptA.v[0] = (short)((m0->v[0] + m1->v[0]) >> 1);
    ptA.v[1] = (short)((m0->v[1] + m1->v[1]) >> 1);
    ptA.v[2] = (short)((m1->v[2] + m0->v[2]) >> 1);
    ptA.v[3] = (short)((m0->v[3] + m1->v[3]) >> 1);
    pu = (q->uv[1].c.u + q->uv[0].c.u) >> 1;
    pv = (q->uv[2].c.v + q->uv[0].c.v) >> 1;
    qf10 = q->u.f10;
    e = &g_00a5f880[i];
    f0 = e->f[0];
    f1 = e->f[1];
    v0 = &g_00a5f660[f0];
    v1 = &g_00a5f660[f1];
    ang = fn_418d80() & 0x3f;
    inv = 0x40 - ang;
    u = (q->uv[0].c.u * ang + q->uv[1].c.u * inv) >> 6;
    v = (q->uv[0].c.v * ang + q->uv[1].c.v * inv) >> 6;
    ptB.v[0] = (short)((v0->v[0] * ang + v1->v[0] * inv) >> 6);
    ptB.v[1] = (short)((v1->v[1] * inv + v0->v[1] * ang) >> 6);
    ptB.v[2] = (short)((v1->v[2] * inv + v0->v[2] * ang) >> 6);
    ptB.v[3] = (short)((v0->v[3] + v1->v[3]) >> 1);
    if (g_00a5f880[i].flag[0]) {
        dr.f00 = g_00a5f880[i].idx[0];
        dr.f04 = 0;
        dr.f08 = 2;
        dr.f0c = 0;
        dr.f10 = inv;
        dr.f14 = &ptB;
        fn_4194c0(&dr);
    }
    pb = (v << 8) + u;
    pa = (pv << 8) + pu;
    if (fn_419150(pa, g_00a5fe80[i].uv[0].w, pb, qf10, &ptA,
                  v0, &ptB))
        return;
    if (fn_419150(pa, pb, g_00a5fe80[i].uv[1].w, qf10, &ptA, &ptB,
                  v1))
        return;

    /* ---- corner 1: f[1], f[2]; uv 1, 3; draw id 3 ---- */
    q = &g_00a5fe80[i];
    e = &g_00a5f880[i];
    f0 = e->f[1];
    f1 = e->f[2];
    v0 = &g_00a5f660[f0];
    v1 = &g_00a5f660[f1];
    ang = fn_418d80() & 0x3f;
    inv = 0x40 - ang;
    u = (q->uv[1].c.u * ang + q->uv[3].c.u * inv) >> 6;
    v = (q->uv[1].c.v * ang + q->uv[3].c.v * inv) >> 6;
    ptB.v[0] = (short)((v0->v[0] * ang + v1->v[0] * inv) >> 6);
    ptB.v[1] = (short)((v1->v[1] * inv + v0->v[1] * ang) >> 6);
    ptB.v[2] = (short)((v0->v[2] * ang + v1->v[2] * inv) >> 6);
    ptB.v[3] = (short)((v0->v[3] + v1->v[3]) >> 1);
    if (g_00a5f880[i].flag[1]) {
        dr.f04 = 0;
        dr.f0c = 0;
        dr.f10 = inv;
        dr.f00 = g_00a5f880[i].idx[1];
        dr.f08 = 3;
        dr.f14 = &ptB;
        fn_4194c0(&dr);
    }
    pb = (v << 8) + u;
    if (fn_419150(pa, g_00a5fe80[i].uv[1].w, pb, qf10, &ptA,
                  v0, &ptB))
        return;
    if (fn_419150(pa, pb, g_00a5fe80[i].uv[3].w, qf10, &ptA, &ptB,
                  v1))
        return;

    /* ---- corner 2: f[2], f[3]; uv 3, 2; draw id 0 ---- */
    f0 = g_00a5f880[i].f[2];
    f1 = g_00a5f880[i].f[3];
    v0 = &g_00a5f660[f0];
    v1 = &g_00a5f660[f1];
    ang = fn_418d80() & 0x3f;
    inv = 0x40 - ang;
    u = (g_00a5fe80[i].uv[3].c.u * ang + g_00a5fe80[i].uv[2].c.u * inv) >> 6;
    v = (g_00a5fe80[i].uv[3].c.v * ang + g_00a5fe80[i].uv[2].c.v * inv) >> 6;
    ptB.v[0] = (short)((g_00a5f660[f0].v[0] * ang + g_00a5f660[f1].v[0] * inv) >> 6);
    ptB.v[1] = (short)((g_00a5f660[f1].v[1] * inv + g_00a5f660[f0].v[1] * ang) >> 6);
    ptB.v[2] = (short)((g_00a5f660[f0].v[2] * ang + g_00a5f660[f1].v[2] * inv) >> 6);
    ptB.v[3] = (short)((g_00a5f660[f0].v[3] + g_00a5f660[f1].v[3]) >> 1);
    if (g_00a5f880[i].flag[2]) {
        dr.f00 = g_00a5f880[i].idx[2];
        dr.f04 = 0;
        dr.f08 = 0;
        dr.f0c = 0;
        dr.f10 = inv;
        dr.f14 = &ptB;
        fn_4194c0(&dr);
    }
    pb = (v << 8) + u;
    if (fn_419150(pa, g_00a5fe80[i].uv[3].w, pb, qf10, &ptA,
                  v0, &ptB))
        return;
    if (fn_419150(pa, pb, g_00a5fe80[i].uv[2].w, qf10, &ptA, &ptB,
                  v1))
        return;

    /* ---- corner 3: f[3], f[0]; uv 0, 2 (ang/inv swapped); draw id 1 ---- */
    f0 = g_00a5f880[i].f[3];
    f1 = g_00a5f880[i].f[0];
    v0 = &g_00a5f660[f0];
    v1 = &g_00a5f660[f1];
    ang = fn_418d80() & 0x3f;
    inv = 0x40 - ang;
    u = (g_00a5fe80[i].uv[0].c.u * inv + g_00a5fe80[i].uv[2].c.u * ang) >> 6;
    v = (g_00a5fe80[i].uv[2].c.v * ang + g_00a5fe80[i].uv[0].c.v * inv) >> 6;
    ptB.v[0] = (short)((g_00a5f660[f0].v[0] * ang + g_00a5f660[f1].v[0] * inv) >> 6);
    ptB.v[1] = (short)((g_00a5f660[f1].v[1] * inv + g_00a5f660[f0].v[1] * ang) >> 6);
    ptB.v[2] = (short)((g_00a5f660[f0].v[2] * ang + g_00a5f660[f1].v[2] * inv) >> 6);
    ptB.v[3] = (short)((g_00a5f660[f0].v[3] + g_00a5f660[f1].v[3]) >> 1);
    if (g_00a5f880[i].flag[3]) {
        dr.f00 = g_00a5f880[i].idx[3];
        dr.f04 = 0;
        dr.f08 = 1;
        dr.f0c = 0;
        dr.f10 = inv;
        dr.f14 = &ptB;
        fn_4194c0(&dr);
    }
    pb = (v << 8) + u;
    if (fn_419150(pa, g_00a5fe80[i].uv[2].w, pb, qf10, &ptA,
                  v0, &ptB))
        return;
    fn_419150(pa, pb, g_00a5fe80[i].uv[0].w, qf10, &ptA, &ptB,
              v1);
}
