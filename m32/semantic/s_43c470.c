/* Imported semantic C from tfe-decomp-work/probes/screen_43c470/BEST_DRAFT.c */
/* PORT NOTES:
 * t_43c470 @ 0x0043c470 (TU 21, GAME) -- mesh primitive emitter.
 *   Decodes the mesh header, copies vertices into a local scratch buffer,
 *   transforms/projects them through g_546bd8 and emits shaded GT3
 *   triangles / GT4 quads into the ordering tables g_00a2d7f0/g_00a2d7f4.
 *   MSVC 5.0 SP3, /nologo /Gr /O2 /c.
 */

#include <windows.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;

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
} Obj21;

/* local scratch vertex: memory order is (vx, vz, vy, col) */
typedef struct LocalVert {
    s16 vx;
    s16 vz;
    s16 vy;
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
    u8  r3, g3, b3, pad27;
    s16 x3, y3;
    u16 uv3;
    u16 pad32;
} PolyGT4;

extern u8  *g_00a2fa00;
extern u16  g_00a2da60[];
extern int  g_00a2f270;
extern s16  g_00a2dc00[];
extern u8  *g_00a2d7f4;
extern u8  *g_00a2d7f0;
extern u32  g_00a2dda0[];
extern int  g_00a2d7dc;
extern int  g_00a2d7d8;
extern s16  g_00a5c662;

extern Mat3x3s g_546bd8;
extern S g_5d9418;
extern SVector g_546b60, g_546b68, g_546b70;
extern SVector g_546b96[4];
extern s16 g_546bae, g_546bb0, g_546bb2;
extern int g_546bb8;
extern Color4 g_00546b78;
extern s16 g_00546b7c, g_00546b7e, g_00546b80;
extern int g_00546b84, g_00546b88, g_00546b8c;
extern s16 g_00546b94;
extern Color4 g_00546bcc;
extern int g_546c38, g_546c3c, g_546c40, g_546c48;
extern int g_00a2da50;
extern int *g_00a2d814;
extern u8 g_00a2f760[], g_00a2f420[];
extern u16 g_00a31f94[];
extern int g_00a371c8, g_00a371cc;

extern void __fastcall fn_40bd90(Mat3x3s *m, Vec3s *v, int *out);
extern void __fastcall fn_425b80(S *p);
extern void __fastcall fn_425bb0(short *v, int unused, short *out);
extern void __fastcall fn_454d20(void *ot, void *poly);
extern int  __fastcall fn_459360(SVector *v0, SVector *v1, SVector *v2,
                                 u32 *uv0, u32 *uv1, u16 *uv2,
                                 u8 *c0, u8 *c1, u8 *c2,
                                 void *poly, void *ot, void *unused);
extern int  __fastcall fn_459610(SVector *v0, SVector *v1, SVector *v2, SVector *v3,
                                 u32 *uv0, u32 *uv1, u32 *uv2, u32 *uv3,
                                 u8 *c0, u8 *c1, u8 *c2, u8 *c3,
                                 void *poly, void *ot, void *unused);
extern int  __fastcall fn_459ee0(void);
extern void __fastcall fn_45ef80(Vec3i *p, SVector *out, float scale);

static __inline int vtx_color(LocalVert *v, int off, u32 mask)
{
    int c = (int)v->col + off;

    if (c > 0xff) c = 0xff;
    c = c < 0 ? 0 : c;
    return c * 0x10101 & mask;
}

static __inline void fog_color(int *dst, Color4 *color, int depth)
{
    int r, g, b;
    short t = (short)((depth - 0xbea) * 4);

    g_00546b78.dword = color->dword;
    g_00546b94 = t;
    r = ((color->dword & 0xff) * (0x1000 - t) + (g_00546bcc.dword & 0xff) * t) >> 12;
    g = ((color->rgb.g) * (0x1000 - t) + g_00546bcc.rgb.g * t) >> 12;
    b = ((color->rgb.b) * (0x1000 - t) + g_00546bcc.rgb.b * t) >> 12;
    if (r > 0xff) r = 0xff; else if (r < 0) r = 0;
    if (g > 0xff) g = 0xff; else if (g < 0) g = 0;
    if (b > 0xff) b = 0xff; else if (b < 0) b = 0;
    g_00546b78.rgb.r = (u8)r;
    g_00546b78.rgb.g = (u8)g;
    g_00546b7c = g_00546b78.rgb.r;
    g_00546b78.rgb.b = (u8)b;
    g_00546b7e = g_00546b78.rgb.g;
    g_00546b84 = g_00546b7c;
    g_00546b80 = g_00546b78.rgb.b;
    g_00546b88 = g_00546b7e;
    g_00546b8c = g_00546b80;
    *dst = (int)g_00546b78.dword;
}

static __inline void shade(int *dst, Color4 *color, int depth)
{
    if (fn_459ee0() != 0) {
        *dst = (int)color->dword;
    } else if (depth <= 0xbea) {
        *dst = (int)color->dword;
    } else {
        fog_color(dst, color, depth);
    }
}

void __fastcall t_43c470(unsigned int idx)
{
    Obj21 *obj = (Obj21 *)(g_00a2fa00 + g_00a2da60[idx] * 0x24);
    int colorOff = g_00a2f270 + g_00a2dc00[idx];
    u8 *polyT = g_00a2d7f4;
    u8 *polyQ = g_00a2d7f0;
    u32 colorMask = g_00a2dda0[idx];
    int saved3c = g_00a2d7d8;
    int saved40 = g_00a2d7dc;
    u32 flags;
    u8 *mesh;
    u8 *vp;
    u8 *fp;
    u32 w;
    short bp;
    int nVert;
    u16 nTri;
    u16 nQuad;
    u16 uvS;
    u16 uvM;
    unsigned int i;
    short avg;
    int zsum;
    u16 *tex;
    LocalVert *v0, *v1, *v2, *v3;
    Color4 c0, c1, c2, c3;
    LocalVert lv[39];

    flags = obj->flags;

    if (!(flags & 0x1000))
        return;
    if (flags & 0x800000)
        return;

    mesh = obj->data;
    vp = mesh + *(u16 *)(mesh + 2) * 2;
    bp = *(s16 *)vp;
    vp += 2;
    if (!(flags & 0x100)) {
        if (g_00a5c662 <= bp)
            return;
    }

    nVert = *(u16 *)vp;
    vp += 2;
    if (nVert == 0)
        goto done;

    if (flags & 0x100) {
        u8 *src = vp;
        u8 *end = src + nVert * 6;
        u8 *cp = end + 6;
        u8 *dst = (u8 *)lv;

        while (src != end) {
            *(s16 *)(dst + 0) = *(s16 *)src;
            *(s16 *)(dst + 4) = *(s16 *)(src + 2);
            *(s16 *)(dst + 2) = *(s16 *)(src + 4);
            *(s16 *)(dst + 6) = *cp++;
            src += 6;
            dst += 8;
        }
        vp = src;
    } else {
        s16 zc = -bp;
        u8 *src = vp;
        u8 *cp = src + nVert * 4 + 6;
        u8 *dst = (u8 *)lv;

        i = nVert;
        while (i-- > 0) {
            *(s16 *)(dst + 0) = *(s16 *)src;
            *(s16 *)(dst + 4) = *(s16 *)(src + 2);
            *(s16 *)(dst + 2) = zc;
            *(s16 *)(dst + 6) = *cp++;
            src += 4;
            dst += 8;
        }
        vp = src;
    }

    {
        u8 *c0p, *c1p, *c2p;
        u8 *uv0p, *uv1p, *uv2p;

        uv0p = polyT + 0x0c;
        uv1p = polyT + 0x18;
        uv2p = polyT + 0x24;
        c0p = polyT + 0x04;
        c2p = polyT + 0x1c;
        c1p = polyT + 0x10;

    fp = vp;
    w = *(u16 *)(fp + 2);
    uvS = w;
    uvS >>= 12;
    uvM = w & 0x3ff;
    nTri = *(u16 *)fp;
    fp = fp + 2 + *(u16 *)(fp + 4) * 2;

        do {
        for (i = 0; i < nTri; i++) {
            int z0, z1, z2;

            if (saved40 >= 0x2fc) {
                g_00a2d7f0 = polyQ;
                g_00a2d7f4 = polyT;
                g_00a371c8 = 30;
                g_00a371cc = 0;
                g_00a2d7d8 = saved3c;
                g_00a2d7dc = saved40;
                return;
            }

            w = *(u16 *)(fp + 4);
            v0 = &lv[w & 0xff];
            v1 = &lv[w >> 8];
            v2 = &lv[*(u16 *)(fp + 6)];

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

            fn_425bb0((short *)&g_546b68, (int)&g_546b96[1], &g_546bb0);

            ((PolyGT3 *)polyT)->x0 = g_546b96[0].vx;
            ((PolyGT3 *)polyT)->y0 = g_546b96[0].vy;
            ((PolyGT3 *)polyT)->x1 = g_546b96[1].vx;
            ((PolyGT3 *)polyT)->y1 = g_546b96[1].vy;
            ((PolyGT3 *)polyT)->x2 = g_546b96[2].vx;
            ((PolyGT3 *)polyT)->y2 = g_546b96[2].vy;

            z0 = g_546b96[3].vx;
            z1 = g_546b96[3].vy;
            z2 = g_546b96[3].vz;
            g_546bb8 = (z2 + z1 + z0) / 3 / 4;

            *(u16 *)uv0p = *(u16 *)(fp + 8);
            *(u16 *)uv1p = *(u16 *)(fp + 10);
            *(u16 *)uv2p = *(u16 *)(fp + 12);

            avg = g_546bb8;
            ((PolyGT3 *)polyT)->tpage = uvS;
            tex = &g_00a31f94[(uvM & 0xffff) * 8];
            ((PolyGT3 *)polyT)->clut = *tex;
            if (g_546bb8 < 0) g_546bb8 = 0;
            if (g_546bb8 > 0x7ff) g_546bb8 = 0x7ff;
            avg = g_546bb8;

            c0.dword = vtx_color(v0, colorOff, colorMask);
            shade((int *)c0p, &c0, z0);
            c1.dword = vtx_color(v1, colorOff, colorMask);
            shade((int *)c1p, &c1, z1);
            c2.dword = vtx_color(v2, colorOff, colorMask);
            shade((int *)c2p, &c2, z2);

            ((PolyGT3 *)polyT)->code = 0x34;
            if (avg > 0x15e && !(g_546c48 & 0x20000)) {
                if (fn_459ee0()) {
                    ((PolyGT3 *)polyT)->clut = *tex;
                } else if (g_00a2da50) {
                    int t = avg - 0x17d;

                    if (t > 0) {
                        t = t > 0x1c0 ? 7 : t >> 6;
                        ((PolyGT3 *)polyT)->clut = g_00a31f94[t + uvM * 8];
                    } else {
                        ((PolyGT3 *)polyT)->clut = *tex;
                    }
                } else {
                    ((PolyGT3 *)polyT)->clut = *tex;
                }
                fn_454d20(g_00a2d814 + avg, polyT);
                c2p += 0x28;
                c1p += 0x28;
                c0p += 0x28;
                polyT += 0x28;
                uv2p += 0x28;
                uv1p += 0x28;
                uv0p += 0x28;
                saved40++;
            } else {
                fn_459360((SVector *)v0, (SVector *)v1, (SVector *)v2,
                          (u32 *)uv0p, (u32 *)uv1p, (u16 *)uv2p,
                          c0p, c1p, c2p, polyT, g_00a2d814 + avg, g_00a2f760);
                c2p += 0xa0;
                c1p += 0xa0;
                c0p += 0xa0;
                polyT += 0xa0;
                uv2p += 0xa0;
                uv1p += 0xa0;
                uv0p += 0xa0;
                saved40 += 4;
            }
            fp += 0xa;
        }
        } while (0);
    }

    nQuad = *(u16 *)(fp + 4);
    if (nQuad == 0)
        goto done;
    {
        u8 *qp = fp + 8;
        u8 *c0p, *c1p, *c2p, *c3p;
        u8 *uv0p, *uv1p, *uv2p, *uv3p;

        uv0p = polyQ + 0x0c;
        uv1p = polyQ + 0x18;
        uv2p = polyQ + 0x24;
        uv3p = polyQ + 0x30;
        c0p = polyQ + 0x04;
        c1p = polyQ + 0x10;
        c2p = polyQ + 0x1c;
        c3p = polyQ + 0x28;

        for (i = 0; i < (u32)nQuad; i++) {
            int z0, z1, z2, z3;

            if (saved3c >= 0x3bc) {
                g_00a371c8 = 30;
                g_00a371cc = 1;
                g_00a2d7f0 = polyQ;
                g_00a2d7f4 = polyT;
                g_00a2d7d8 = saved3c;
                g_00a2d7dc = saved40;
                return;
            }

            w = *(u16 *)(qp - 2);
            v0 = &lv[w & 0xff];
            v1 = &lv[w >> 8];
            w = *(u16 *)qp;
            v2 = &lv[w & 0xff];
            v3 = &lv[w >> 8];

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

            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b68, (int *)&g_5d9418);
            fn_425b80(&g_5d9418);
            g_546bb0 = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[1], 1.0f);

            g_546bb8 = g_5d9418.f8 / 4;

            ((PolyGT4 *)polyQ)->x0 = g_546b96[0].vx;
            ((PolyGT4 *)polyQ)->y0 = g_546b96[0].vy;
            ((PolyGT4 *)polyQ)->x1 = g_546b96[1].vx;
            ((PolyGT4 *)polyQ)->y1 = g_546b96[1].vy;
            ((PolyGT4 *)polyQ)->x2 = g_546b96[2].vx;
            ((PolyGT4 *)polyQ)->y2 = g_546b96[2].vy;

            z0 = g_546b96[3].vx;
            z1 = g_546b96[3].vy;
            z2 = g_546b96[3].vz;

            ((int *)&g_546b60)[0] = ((int *)v3)[0];
            ((int *)&g_546b60)[1] = ((int *)v3)[1];
            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60, (int *)&g_5d9418);
            g_5d9418.f0 += g_546c38;
            g_5d9418.f4 += g_546c3c;
            g_5d9418.f8 += g_546c40;
            g_546bae = (s16)g_5d9418.f8;
            fn_45ef80((Vec3i *)&g_5d9418, &g_546b96[0], 1.0f);
            g_546bb8 = g_5d9418.f8 / 4;

            z3 = g_546b96[3].vx;
            *(u16 *)uv0p = *(u16 *)(qp + 2);
            *(u16 *)uv1p = *(u16 *)(qp + 4);
            *(u16 *)uv2p = *(u16 *)(qp + 6);
            *(u16 *)uv3p = *(u16 *)(qp + 8);
            ((PolyGT4 *)polyQ)->x3 = g_546b96[0].vx;
            ((PolyGT4 *)polyQ)->y3 = g_546b96[0].vy;

            zsum = z3 + z2 + z1 + z0;
            ((PolyGT4 *)polyQ)->tpage = uvS;
            tex = &g_00a31f94[(uvM & 0xffff) * 8];
            ((PolyGT4 *)polyQ)->clut = *tex;

            c0.dword = vtx_color(v0, colorOff, colorMask);
            shade((int *)c0p, &c0, z0);
            c1.dword = vtx_color(v1, colorOff, colorMask);
            shade((int *)c1p, &c1, z1);
            c2.dword = vtx_color(v2, colorOff, colorMask);
            shade((int *)c2p, &c2, z2);
            c3.dword = vtx_color(v3, colorOff, colorMask);
            shade((int *)c3p, &c3, z3);

            avg = zsum >> 4;
            if (avg < 0) avg = 0;
            if (avg > 0x7ff) avg = 0x7ff;

            ((PolyGT4 *)polyQ)->code = 0x3c;
            if (avg > 0x15e && !(g_546c48 & 0x20000)) {
                if (fn_459ee0()) {
                    ((PolyGT4 *)polyQ)->clut = *tex;
                } else if (g_00a2da50) {
                    int t = avg - 0x17d;

                    if (t > 0) {
                        t = t > 0x1c0 ? 7 : t >> 6;
                        ((PolyGT4 *)polyQ)->clut = g_00a31f94[t + uvM * 8];
                    } else {
                        ((PolyGT4 *)polyQ)->clut = *tex;
                    }
                } else {
                    ((PolyGT4 *)polyQ)->clut = *tex;
                }
                fn_454d20(g_00a2d814 + avg, polyQ);
                c3p += 0x34;
                c2p += 0x34;
                c1p += 0x34;
                c0p += 0x34;
                uv3p += 0x34;
                uv2p += 0x34;
                uv1p += 0x34;
                uv0p += 0x34;
                polyQ += 0x34;
                saved3c++;
            } else {
                fn_459610((SVector *)v0, (SVector *)v1, (SVector *)v2, (SVector *)v3,
                          (u32 *)uv0p, (u32 *)uv1p, (u32 *)uv2p, (u32 *)uv3p,
                          c0p, c1p, c2p, c3p,
                          polyQ, g_00a2d814 + avg, g_00a2f420);
                c3p += 0xd0;
                c2p += 0xd0;
                c1p += 0xd0;
                c0p += 0xd0;
                uv3p += 0xd0;
                uv2p += 0xd0;
                uv1p += 0xd0;
                uv0p += 0xd0;
                polyQ += 0xd0;
                saved3c += 4;
            }
            qp += 0xc;
        }
    }

done:
    g_00a2d7f0 = polyQ;
    g_00a2d7f4 = polyT;
    g_00a2d7d8 = saved3c;
    g_00a2d7dc = saved40;
}
