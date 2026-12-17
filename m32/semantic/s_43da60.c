/*
 * Clean semantic C reconstruction of PC.EXE VA 0x0043da60..0x0043efb0 (5456 B).
 * Verified directly against tfe-decomp/probes/r_43da60/disasm_intel.txt.
 *
 * Ceiling mesh polygon emitter (twin of t_43c470 floor emitter): decodes
 * ceiling vertices, transforms/projects through g_546bd8, applies distance fog,
 * and submits PolyGT3/PolyGT4 directly or subdivided via fn_459360/fn_459610.
 */
#include <stdint.h>
#include <stddef.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t  s16;

typedef struct SVector { s16 vx, vy, vz, pad; } SVector;
typedef struct Mat3x3s { s16 m00, m01, m02, m10, m11, m12, m20, m21, m22; } Mat3x3s;
typedef struct Vec3s { s16 x, y, z; } Vec3s;
typedef struct Vec3i { int x, y, z; } Vec3i;
typedef struct S { int f0, f4, f8; } S;

typedef union Color4 {
    u32 dword;
    struct { u8 r, g, b, a; } rgb;
} Color4;

typedef struct Obj21 {
    u32 flags;
    u8  pad04[0x1c];
    u8 *data;
} Obj21; /* 0x24 bytes */

/* local scratch vertex: memory order is (vx, vy, vz, col) matching SVector */
typedef struct LocalVert {
    s16 vx;
    s16 vy;
    s16 vz;
    s16 col;
} LocalVert;

typedef struct PolyGT3 {
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    u16 uv0;
    u16 clut;
    u8  r1, g1, b1, pad13;
    s16 x1, y1;
    u16 uv1;
    u16 tpage;
    u8  r2, g2, b2, pad1f;
    s16 x2, y2;
    u16 uv2;
    u16 pad26;
} PolyGT3;

typedef struct PolyGT4 {
    u32 tag;
    u8  r0, g0, b0, code;
    s16 x0, y0;
    u16 uv0;
    u16 clut;
    u8  r1, g1, b1, pad13;
    s16 x1, y1;
    u16 uv1;
    u16 tpage;
    u8  r2, g2, b2, pad1f;
    s16 x2, y2;
    u16 uv2;
    u16 pad26;
    u8  r3, g3, b3, pad2b;
    s16 x3, y3;
    u16 uv3;
    u16 pad32;
} PolyGT4;

extern Obj21 *g_00a2fa00;
extern u16 g_00a2da60[];
extern s16 g_00a2dc00[];
extern u32 g_00a2dda0[];
extern int g_00a2f270;
extern u8 *g_00a2d7f0;
extern u8 *g_00a2d7f4;
extern int g_00a2d7d8;
extern int g_00a2d7dc;
extern void **g_00a2d814;
extern int g_00a2da50;
extern int g_00a371c8, g_00a371cc;
extern u16 g_00a31f94[];
extern s16 g_00a5c662;
extern u8 g_00a2f760[], g_00a2f420[];

extern SVector g_546b60, g_546b68, g_546b70;
extern Color4 g_00546b78;
extern s16 g_00546b7c, g_00546b7e, g_00546b80;
extern int g_00546b84, g_00546b88, g_00546b8c;
extern s16 g_00546b94;
extern SVector g_546b96[4];
extern s16 g_546bae, g_546bb0, g_546bb2;
extern int g_546bb8;
extern Color4 g_00546bcc;
extern u8 g_00546bcd, g_00546bce;
extern Mat3x3s g_546bd8;
extern int g_00546c38, g_00546c3c, g_00546c40, g_00546c48;
extern S g_5d9418;

extern void __fastcall fn_40bd90(Mat3x3s *m, Vec3s *v, int *out);
extern void __fastcall fn_425b80(S *p);
extern void __fastcall fn_425bb0(s16 *v, s16 *out_xy, s16 *out_z);
extern void __fastcall fn_45ef80(Vec3i *in, void *out, float scale);
extern int  __fastcall fn_459ee0(void);
extern void __fastcall fn_454d20(void **head, void *prim);
extern int  __fastcall fn_459360(SVector *v0, SVector *v1, SVector *v2,
                                 u32 *uv0, u32 *uv1, u16 *uv2,
                                 u8 *c0, u8 *c1, u8 *c2,
                                 void *poly, void **ot, void *cfg);
extern int  __fastcall fn_459610(SVector *v0, SVector *v1, SVector *v2, SVector *v3,
                                 u32 *uv0, u32 *uv1, u16 *uv2, u16 *uv3,
                                 u8 *c0, u8 *c1, u8 *c2, u8 *c3,
                                 void *poly, void **ot, void *cfg);

static inline u32 vtx_color(const LocalVert *v, int colorOff, u32 colorMask)
{
    int c = (int)v->col + colorOff;
    if (c > 0xff) c = 0xff;
    else if (c < 0) c = 0;
    return ((u32)c * 0x010101u) & colorMask;
}

static void shade(u32 *dst, u32 baseCol, int z)
{
    Color4 c;
    c.dword = baseCol;
    if (fn_459ee0() || z <= 0xbea) {
        *dst = c.dword;
        return;
    }
    {
        s16 t16 = (s16)(z * 4 - 0x2fa8);
        int t = (int)t16;
        int inv = 0x1000 - t;
        int r, g, b;

        g_00546b94 = t16;
        g_00546b78.dword = c.dword;

        r = ((int)c.rgb.r * inv + (int)g_00546bcc.rgb.r * t) >> 12;
        g = ((int)c.rgb.g * inv + (int)g_00546bcd * t) >> 12;
        b = ((int)c.rgb.b * inv + (int)g_00546bce * t) >> 12;

        if (r > 0xff) r = 0xff; else if (r < 0) r = 0;
        if (g > 0xff) g = 0xff; else if (g < 0) g = 0;
        if (b > 0xff) b = 0xff; else if (b < 0) b = 0;

        g_00546b78.rgb.r = (u8)r;
        g_00546b78.rgb.g = (u8)g;
        g_00546b78.rgb.b = (u8)b;
        g_00546b7c = (s16)(u8)r;
        g_00546b7e = (s16)(u8)g;
        g_00546b80 = (s16)(u8)b;
        g_00546b84 = (int)g_00546b7c;
        g_00546b88 = (int)g_00546b7e;
        g_00546b8c = (int)g_00546b80;
        *dst = g_00546b78.dword;
    }
}

void __fastcall t_43da60(int idx)
{
    Obj21 *obj = &g_00a2fa00[g_00a2da60[idx]];
    u8 *polyT = g_00a2d7f4;
    u8 *polyQ = g_00a2d7f0;
    int colorOff = (int)g_00a2dc00[idx] + g_00a2f270;
    u32 colorMask = g_00a2dda0[idx];
    int cntQ = g_00a2d7d8;
    int cntT = g_00a2d7dc;
    u32 flags;
    u8 *mesh;
    u8 *vp;
    u8 *fp;
    s16 bp;
    int nVert;
    u16 nTri, nQuad, uvS, uvM;
    LocalVert lv[128];

    flags = obj->flags;
    if (!(flags & 0x2000u))
        return;

    mesh = obj->data;
    vp = mesh + *(u16 *)(mesh + 0) * 2;
    bp = *(s16 *)vp;
    vp += 2;
    if (!(flags & 0x200u)) {
        if (g_00a5c662 >= bp)
            return;
    }

    nVert = *(u16 *)vp;
    vp += 2;

    if (flags & 0x200u) {
        u8 *cp = vp + (nVert + 1) * 6;
        for (int i = 0; i < nVert; i++) {
            lv[i].vx = *(s16 *)(vp + 0);
            lv[i].vz = *(s16 *)(vp + 2);
            lv[i].vy = *(s16 *)(vp + 4);
            lv[i].col = (s16)(*cp++);
            vp += 6;
        }
    } else {
        s16 yconst = (s16)(-bp);
        u8 *cp = vp + nVert * 4 + 6;
        for (int i = 0; i < nVert; i++) {
            lv[i].vx = *(s16 *)(vp + 0);
            lv[i].vz = *(s16 *)(vp + 2);
            lv[i].vy = yconst;
            lv[i].col = (s16)(*cp++);
            vp += 4;
        }
    }

    nTri = *(u16 *)(vp + 0);
    {
        u16 tw = *(u16 *)(vp + 2);
        uvS = (u16)(tw >> 12);
        uvM = (u16)(tw & 0x3ffu);
    }
    fp = vp + *(u16 *)(vp + 4) * 2 + 2;

    if (nTri != 0) {
        for (u32 i = 0; i < (u32)nTri; i++) {
            u16 w0, w2;
            LocalVert *v0, *v1, *v2;
            int z0, z1, z2, avg, clipFlags;
            u16 *tex;
            u8 *c0p = polyT + 0x04, *c1p = polyT + 0x10, *c2p = polyT + 0x1c;
            u8 *uv0p = polyT + 0x0c, *uv1p = polyT + 0x18, *uv2p = polyT + 0x24;

            if (cntT >= 0x2fc) {
                g_00a371c8 = 30;
                g_00a371cc = 0;
                goto done;
            }

            w0 = *(u16 *)(fp + 4);
            w2 = *(u16 *)(fp + 6);
            v0 = &lv[w0 & 0xffu];
            v1 = &lv[(w0 >> 8) & 0xffu];
            v2 = &lv[w2 & 0xffu];

            ((int *)&g_546b60)[0] = ((int *)v0)[0];
            ((int *)&g_546b60)[1] = ((int *)v0)[1];
            ((int *)&g_546b68)[0] = ((int *)v1)[0];
            ((int *)&g_546b68)[1] = ((int *)v1)[1];
            ((int *)&g_546b70)[0] = ((int *)v2)[0];
            ((int *)&g_546b70)[1] = ((int *)v2)[1];

            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60, (int *)&g_5d9418);
            fn_425b80(&g_5d9418);
            g_546bae = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[0], 1.0f);

            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b70, (int *)&g_5d9418);
            fn_425b80(&g_5d9418);
            g_546bb2 = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[2], 1.0f);

            fn_425bb0((s16 *)&g_546b68, (s16 *)&g_546b96[1], &g_546bb0);

            ((PolyGT3 *)polyT)->x0 = g_546b96[0].vx;
            ((PolyGT3 *)polyT)->y0 = g_546b96[0].vy;
            ((PolyGT3 *)polyT)->x1 = g_546b96[1].vx;
            ((PolyGT3 *)polyT)->y1 = g_546b96[1].vy;
            ((PolyGT3 *)polyT)->x2 = g_546b96[2].vx;
            ((PolyGT3 *)polyT)->y2 = g_546b96[2].vy;

            clipFlags = g_00546c48;
            z0 = (int)g_546bae;
            z1 = (int)g_546bb0;
            z2 = (int)g_546bb2;
            avg = ((z0 + z1 + z2) / 3) >> 2;
            g_546bb8 = avg;
            if (avg < 0) avg = 0;
            if (avg > 0x7ff) avg = 0x7ff;

            *(u16 *)uv0p = *(u16 *)(fp + 8);
            *(u16 *)uv1p = *(u16 *)(fp + 0xa);
            *(u16 *)uv2p = *(u16 *)(fp + 0xc);
            ((PolyGT3 *)polyT)->tpage = uvS;
            tex = &g_00a31f94[(u32)uvM * 8u];
            ((PolyGT3 *)polyT)->clut = *tex;

            shade((u32 *)c0p, vtx_color(v0, colorOff, colorMask), z0);
            shade((u32 *)c1p, vtx_color(v1, colorOff, colorMask), z1);
            shade((u32 *)c2p, vtx_color(v2, colorOff, colorMask), z2);

            ((PolyGT3 *)polyT)->code = 0x34;
            if (avg > 0xe6 && !(clipFlags & 0x20000)) {
                if (fn_459ee0()) {
                    ((PolyGT3 *)polyT)->clut = *tex;
                } else if (g_00a2da50) {
                    int t = avg - 0x17d;
                    if (t > 0) {
                        t = (t > 0x1c0) ? 7 : (t >> 6);
                        ((PolyGT3 *)polyT)->clut = g_00a31f94[t + (u32)uvM * 8u];
                    } else {
                        ((PolyGT3 *)polyT)->clut = *tex;
                    }
                } else {
                    ((PolyGT3 *)polyT)->clut = *tex;
                }
                fn_454d20(g_00a2d814 + avg, polyT);
                polyT += 0x28;
                cntT++;
            } else {
                fn_459360((SVector *)v0, (SVector *)v1, (SVector *)v2,
                          (u32 *)uv0p, (u32 *)uv1p, (u16 *)uv2p,
                          c0p, c1p, c2p, polyT, g_00a2d814 + avg, g_00a2f760);
                polyT += 0xa0;
                cntT += 4;
            }
            fp += 0xa;
        }
    }

    nQuad = *(u16 *)(fp + 4);
    if (nQuad != 0) {
        u8 *qp = fp + 8;
        for (u32 i = 0; i < (u32)nQuad; i++) {
            u16 w0, w1;
            LocalVert *v0, *v1, *v2, *v3;
            int z0, z1, z2, z3, avg, clipFlags;
            u16 *tex;
            u8 *c0p = polyQ + 0x04, *c1p = polyQ + 0x10, *c2p = polyQ + 0x1c, *c3p = polyQ + 0x28;
            u8 *uv0p = polyQ + 0x0c, *uv1p = polyQ + 0x18, *uv2p = polyQ + 0x24, *uv3p = polyQ + 0x30;

            if (cntQ >= 0x3bc) {
                g_00a371c8 = 30;
                g_00a371cc = 1;
                goto done;
            }

            w0 = *(u16 *)(qp - 2);
            w1 = *(u16 *)(qp + 0);
            v0 = &lv[w0 & 0xffu];
            v1 = &lv[(w0 >> 8) & 0xffu];
            v2 = &lv[w1 & 0xffu];
            v3 = &lv[(w1 >> 8) & 0xffu];

            ((int *)&g_546b60)[0] = ((int *)v0)[0];
            ((int *)&g_546b60)[1] = ((int *)v0)[1];
            ((int *)&g_546b68)[0] = ((int *)v1)[0];
            ((int *)&g_546b68)[1] = ((int *)v1)[1];
            ((int *)&g_546b70)[0] = ((int *)v2)[0];
            ((int *)&g_546b70)[1] = ((int *)v2)[1];

            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60, (int *)&g_5d9418);
            fn_425b80(&g_5d9418);
            g_546bae = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[0], 1.0f);

            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b70, (int *)&g_5d9418);
            fn_425b80(&g_5d9418);
            g_546bb2 = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[2], 1.0f);

            fn_425bb0((s16 *)&g_546b68, (s16 *)&g_546b96[1], &g_546bb0);
            g_546bb8 = g_5d9418.f8 / 4;

            ((PolyGT4 *)polyQ)->x0 = g_546b96[0].vx;
            ((PolyGT4 *)polyQ)->y0 = g_546b96[0].vy;
            ((PolyGT4 *)polyQ)->x1 = g_546b96[1].vx;
            ((PolyGT4 *)polyQ)->y1 = g_546b96[1].vy;
            ((PolyGT4 *)polyQ)->x2 = g_546b96[2].vx;
            ((PolyGT4 *)polyQ)->y2 = g_546b96[2].vy;

            clipFlags = g_00546c48;
            z0 = (int)g_546bae;
            z1 = (int)g_546bb0;
            z2 = (int)g_546bb2;

            ((int *)&g_546b60)[0] = ((int *)v3)[0];
            ((int *)&g_546b60)[1] = ((int *)v3)[1];
            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60, (int *)&g_5d9418);
            g_5d9418.f0 += g_00546c38;
            g_5d9418.f4 += g_00546c3c;
            g_5d9418.f8 += g_00546c40;
            g_546bae = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[0], 1.0f);
            g_546bb8 = g_5d9418.f8 / 4;

            z3 = (int)g_546bae;
            clipFlags |= g_00546c48;
            *(u16 *)uv0p = *(u16 *)(qp + 2);
            *(u16 *)uv1p = *(u16 *)(qp + 4);
            *(u16 *)uv2p = *(u16 *)(qp + 6);
            *(u16 *)uv3p = *(u16 *)(qp + 8);
            ((PolyGT4 *)polyQ)->x3 = g_546b96[0].vx;
            ((PolyGT4 *)polyQ)->y3 = g_546b96[0].vy;

            ((PolyGT4 *)polyQ)->tpage = uvS;
            tex = &g_00a31f94[(u32)uvM * 8u];
            ((PolyGT4 *)polyQ)->clut = *tex;

            shade((u32 *)c0p, vtx_color(v0, colorOff, colorMask), z0);
            shade((u32 *)c1p, vtx_color(v1, colorOff, colorMask), z1);
            shade((u32 *)c2p, vtx_color(v2, colorOff, colorMask), z2);
            shade((u32 *)c3p, vtx_color(v3, colorOff, colorMask), z3);

            avg = (z0 + z1 + z2 + z3) >> 4;
            if (avg < 0) avg = 0;
            if (avg > 0x7ff) avg = 0x7ff;

            ((PolyGT4 *)polyQ)->code = 0x3c;
            if (avg > 0xe6 && !(clipFlags & 0x20000)) {
                if (fn_459ee0()) {
                    ((PolyGT4 *)polyQ)->clut = *tex;
                } else if (g_00a2da50) {
                    int t = avg - 0x17d;
                    if (t > 0) {
                        t = (t > 0x1c0) ? 7 : (t >> 6);
                        ((PolyGT4 *)polyQ)->clut = g_00a31f94[t + (u32)uvM * 8u];
                    } else {
                        ((PolyGT4 *)polyQ)->clut = *tex;
                    }
                } else {
                    ((PolyGT4 *)polyQ)->clut = *tex;
                }
                fn_454d20(g_00a2d814 + avg, polyQ);
                polyQ += 0x34;
                cntQ++;
            } else {
                fn_459610((SVector *)v0, (SVector *)v1, (SVector *)v2, (SVector *)v3,
                          (u32 *)uv0p, (u32 *)uv1p, (u16 *)uv2p, (u16 *)uv3p,
                          c0p, c1p, c2p, c3p,
                          polyQ, g_00a2d814 + avg, g_00a2f420);
                polyQ += 0xd0;
                cntQ += 4;
            }
            qp += 0xc;
        }
    }

done:
    g_00a2d7f0 = polyQ;
    g_00a2d7f4 = polyT;
    g_00a2d7d8 = cntQ;
    g_00a2d7dc = cntT;
}
