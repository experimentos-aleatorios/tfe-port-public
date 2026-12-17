/* Imported semantic C from tfe-decomp-work/probes/screen_43efb0/BEST_DRAFT.c */
/* PORT NOTES
 * Target : PC.EXE 0x0043efb0 (TU 22, GAME), merged span 0x0043efb0..0x00440230.
 * Role   : emits one model batch. Phase A walks 10-byte triangle records and
 *          fills PolyGT3 packets (stride 0x28), phase B walks 12-byte quad
 *          records and fills PolyGT4 packets (stride 0x34).  Every vertex is
 *          projected through the fixed-point matrix g_546bd8, shaded, and the
 *          finished packet is linked into the ordering table g_00a2d814[].
 * Frame  : one local context record (0x1a0 bytes); every scratch slot the
 *          original reused is a named field of Work.
 * Compiler: MSVC 5.0 SP3 (CL 11.00.7022), /nologo /Gr /O2 /c.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

typedef struct Color4 { u8 r, g, b, a; } Color4;
typedef union Color32 { u32 w; int dword; Color4 c; } Color32;

/* transformed vertex: x, depth, z, shade byte */
typedef struct Vtx { s16 x, y, z, c; } Vtx;

typedef struct PolyGT3 {
    u32 tag;
    Color32 color0;
    s16 x0, y0, uv0;
    u16 clut;
    Color32 color1;
    s16 x1, y1, uv1;
    u16 tpage;
    Color32 color2;
    s16 x2, y2, uv2;
    u16 pad26;
} PolyGT3;

typedef struct PolyGT4 {
    u32 tag;
    Color32 color0;
    s16 x0, y0, uv0;
    u16 clut;
    Color32 color1;
    s16 x1, y1, uv1;
    u16 tpage;
    Color32 color2;
    s16 x2, y2, uv2;
    u16 pad26;
    Color32 color3;
    s16 x3, y3, uv3;
    u16 pad32;
} PolyGT4;

typedef struct Mat3x3s { s16 m[9]; } Mat3x3s;
typedef struct SVector { s16 vx, vy, vz, pad; } SVector;
typedef struct S { int f0; int f4; int f8; } S;

typedef struct AnimInfo {
    u32 field0;
    u8 pad4[0x1c];
    u8 *field20;
} AnimInfo;

typedef struct Work {
    int spare0[4];      /* 0x00 */
    int f10;            /* 0x10 */
    int f14;            /* 0x14 */
    Vtx *pv1;           /* 0x18 */
    int f1C;            /* 0x1c */
    int f20;            /* 0x20 */
    int base;           /* 0x24 */
    Vtx *pv2;           /* 0x28 */
    short *pal;         /* 0x2c */
    int mask;           /* 0x30 */
    int ot2;            /* 0x34 */
    int ot1;            /* 0x38 */
    unsigned int i;     /* 0x3c */
    u32 tpage;          /* 0x40 */
    int f44;            /* 0x44 */
    int fade;           /* 0x48 */
    int f4C;            /* 0x4c */
    int col0;           /* 0x50 */
    int f54;            /* 0x54 */
    unsigned int count; /* 0x58 */
    int col2;           /* 0x5c */
    int f60;            /* 0x60 */
    int col1;           /* 0x64 */
    int f68;            /* 0x68 */
    int clut;           /* 0x6c */
    Vtx *pv3;           /* 0x70 */
    int col3;           /* 0x74 */
    int f78;            /* 0x78 */
    int f7C;            /* 0x7c */
} Work;

extern AnimInfo *g_00a2fa00;
extern u16 g_00a2da60[];
extern s16 g_00a2dc00[];
extern int g_00a2dda0[];
extern int g_00a2f270;
extern int g_00a2d7f0, g_00a2d7f4, g_00a2d7d8, g_00a2d7dc;
extern short g_00a5c662;
extern int g_00a2da50;
extern int *g_00a2d814;
extern int g_00a371c8, g_00a371cc;
extern s16 g_00a31f94[];

extern SVector g_546b60, g_546b68, g_546b70;
extern SVector g_546b96[4];
extern Mat3x3s g_546bd8;
extern S g_5d9418;
extern Color32 g_00546b78;
typedef struct CameraProj { short x, y, z, pad; int rx, ry, rz; } CameraProj;
extern CameraProj g_00546b7c;
extern short g_546b94;
extern short g_546bae, g_546bb0, g_546bb2;
extern int g_546bb8;
extern int g_00546bcc;
extern u8 g_00546bcd, g_00546bce;
extern int g_546c38, g_546c3c, g_546c40;

extern void __fastcall fn_40bd90(Mat3x3s *m, SVector *v, int *out);
extern void __fastcall fn_425b80(S *p);
extern void __fastcall fn_425bb0(SVector *v, SVector *w, short *out);
extern void __fastcall fn_454d20(void *ot, void *prim);
extern int __fastcall fn_459ee0(void);
extern void __fastcall fn_45ef80(S *p, SVector *v, float s);

/* shade one vertex, fade its colour and emit the packed result */
#define COLOR(vp, chk, outc, tmp) do { \
    int vv_ = (vp)->c + w.base; \
    if (vv_ > 0xff) vv_ = 0xff; \
    vv_ = vv_ < 0 ? 0 : vv_; \
    tmp = vv_ * 0x10101 & w.mask; \
    if (fn_459ee0() || (chk) <= 0xbea) { \
        outc = tmp; \
    } else { \
        int t_ = (short)((chk) * 4 - 0x2fa8); \
        int inv_ = 0x1000 - t_; \
        int r_, g_, b_; \
        g_546b94 = (short)t_; \
        g_00546b78.dword = tmp; \
        r_ = ((tmp & 0xff) * (0x1000 - t_) + (g_00546bcc & 0xff) * t_) >> 12; \
        g_ = (((tmp >> 8) & 0xff) * (0x1000 - t_) + g_00546bcd * t_) >> 12; \
        b_ = (((tmp >> 16) & 0xff) * (0x1000 - t_) + g_00546bce * t_) >> 12; \
        if (r_ > 0xff) r_ = 0xff; else if (r_ < 0) r_ = 0; \
        if (g_ > 0xff) g_ = 0xff; else if (g_ < 0) g_ = 0; \
        if (b_ > 0xff) b_ = 0xff; else if (b_ < 0) b_ = 0; \
        g_00546b78.c.r = (u8)r_; \
        g_00546b78.c.g = (u8)g_; \
        g_00546b7c.x = g_00546b78.c.r; \
        g_00546b78.c.b = (u8)b_; \
        g_00546b7c.rx = g_00546b7c.x; \
        g_00546b7c.y = g_00546b78.c.g; \
        g_00546b7c.ry = g_00546b7c.y; \
        g_00546b7c.z = g_00546b78.c.b; \
        outc = g_00546b78.dword; \
        g_00546b7c.rz = g_00546b7c.z; \
    } \
} while (0)

void __fastcall t_43efb0(int idx)
{
    Vtx verts[35];
    Work w;
    AnimInfo *ai;
    PolyGT3 *out1;
    PolyGT4 *out2;
    unsigned char *p, *q;
    unsigned short *u;
    Vtx *v0;
    u32 flags;
    unsigned int nA;
    int a, b, d;
    short lod;

    ai = &g_00a2fa00[g_00a2da60[idx]];
    out2 = (PolyGT4 *)g_00a2d7f0;
    out1 = (PolyGT3 *)g_00a2d7f4;
    w.base = g_00a2dc00[idx] + g_00a2f270;
    w.mask = g_00a2dda0[idx];
    w.ot1 = g_00a2d7dc;
    w.ot2 = g_00a2d7d8;

    flags = ai->field0;
    w.fade = (flags & 0x40) ? 100 : 0;
    if (!(flags & 0x4000)) return;
    if (flags & 0x1000000) return;

    p = ai->field20 + 4;
    {
        short h = *(short *)p;
        p += 2;
        if (g_00a5c662 < h) return;
        w.count = *(unsigned short *)p;
        if (w.count == 0) return;
        w.f10 = -h;
        p += 2;
    }

    {
        Vtx *v = verts;
        unsigned int n = w.count;
        q = p + w.count * 4 + 6;
        while (n--) {
            v->x = ((short *)p)[0];
            v->z = ((short *)p)[1];
            v->c = *q++;
            v->y = (short)w.f10;
            v++;
            p += 4;
        }
    }

    u = (unsigned short *)p;
    w.count = u[0];
    w.tpage = u[1] >> 12;
    w.clut = u[1] & 0x3ff;
    p = (unsigned char *)(u + 1) + u[2] * 2;
    for (w.i = 0; w.i < w.count; w.i++) {
        if (w.ot1 >= 0x2fc) goto err1;
        a = *(unsigned short *)(p + 4);
        b = *(unsigned short *)(p + 6);
        v0 = &verts[a & 0xff];
        w.pv1 = &verts[b];
        w.pv2 = &verts[(unsigned int)a >> 8];
        g_546b60 = *(SVector *)v0;
        g_546b68 = *(SVector *)w.pv2;
        g_546b70 = *(SVector *)w.pv1;
        fn_40bd90(&g_546bd8, &g_546b60, (int *)&g_5d9418);
        fn_425b80(&g_5d9418);
        g_546b96[3].vx = (short)g_5d9418.f8;
        fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
        fn_40bd90(&g_546bd8, &g_546b70, (int *)&g_5d9418);
        fn_425b80(&g_5d9418);
        g_546b96[3].vz = (short)g_5d9418.f8;
        fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);
        fn_425bb0(&g_546b68, &g_546b96[1], &g_546b96[3].vy);
        out1->x0 = g_546b96[0].vx;
        out1->y0 = g_546b96[0].vy;
        out1->x1 = g_546b96[1].vx;
        out1->y1 = g_546b96[1].vy;
        out1->x2 = g_546b96[2].vx;
        out1->y2 = g_546b96[2].vy;

        w.f20 = g_546b96[3].vz;
        w.f44 = g_546b96[3].vy;
        w.f10 = g_546b96[3].vx;
        g_546bb8 = (w.f20 + w.f44 + w.f10) / 12;

        out1->uv0 = *(short *)(p + 8);
        out1->uv1 = *(short *)(p + 10);
        out1->uv2 = *(short *)(p + 12);
        w.f4C = w.clut & 0xffff;
        out1->tpage = (short)w.tpage;
        w.f1C = g_546bb8;
        w.pal = g_00a31f94 + w.f4C * 8;
        out1->clut = *w.pal;
        if (w.f1C >= 0x79c) w.fade = 0;
        if (w.f1C < 0) w.f1C = 0;
        if (w.f1C > 0x7ff) w.f1C = 0x7ff;

        COLOR(v0, w.f10, out1->color0.w, w.col0);
        COLOR(w.pv2, w.f44, out1->color1.w, w.col1);
        COLOR(w.pv1, w.f20, out1->color2.w, w.col2);
        out1->color0.c.a = 0x34;
        if (fn_459ee0()) out1->clut = *w.pal;
        else if (g_00a2da50) {
            a = w.f1C - 0x17d;
            if (a <= 0) out1->clut = *w.pal;
            else out1->clut = g_00a31f94[(a > 0x1c0 ? 7 : a >> 6) + w.f4C * 8];
        } else out1->clut = *w.pal;
        a = w.f1C + w.fade;
        if (a < 0) a = 0;
        if (a > 0x7ff) a = 0x7ff;
        fn_454d20(&g_00a2d814[a], out1);
        out1++;
        w.ot1++;
        p += 10;
    }

phase2:
    w.count = *(unsigned short *)(p + 4);
    if (w.count == 0) goto save;
    q = p + 8;
    for (w.i = 0; w.i < w.count; w.i++) {
        if (w.ot2 >= 0x3b8) goto err2;
        b = *(unsigned short *)(q - 2);
        a = q[0];
        v0 = &verts[b & 0xff];
        w.pv1 = &verts[a];
        w.pv2 = &verts[b >> 8];
        g_546b60 = *(SVector *)v0;
        g_546b68 = *(SVector *)w.pv2;
        g_546b70 = *(SVector *)w.pv1;
        fn_40bd90(&g_546bd8, &g_546b60, (int *)&g_5d9418);
        fn_425b80(&g_5d9418);
        g_546b96[3].vx = (short)g_5d9418.f8;
        fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
        fn_40bd90(&g_546bd8, &g_546b70, (int *)&g_5d9418);
        fn_425b80(&g_5d9418);
        g_546b96[3].vz = (short)g_5d9418.f8;
        fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);
        fn_40bd90(&g_546bd8, &g_546b68, (int *)&g_5d9418);
        fn_425b80(&g_5d9418);
        g_546b96[3].vy = (short)g_5d9418.f8;
        fn_45ef80(&g_5d9418, &g_546b96[1], 1.0f);
        w.pv3 = &verts[*(unsigned short *)q >> 8];
        out2->x0 = g_546b96[0].vx;
        out2->y0 = g_546b96[0].vy;
        out2->x1 = g_546b96[1].vx;
        out2->y1 = g_546b96[1].vy;
        out2->x2 = g_546b96[2].vx;
        out2->y2 = g_546b96[2].vy;
        w.f20 = (int)g_546b96[3].vx;
        w.f14 = (int)g_546b96[3].vy;
        w.f10 = (int)g_546b96[3].vz;
        g_546b60 = *(SVector *)w.pv3;
        fn_40bd90(&g_546bd8, &g_546b60, (int *)&g_5d9418);
        g_5d9418.f0 += g_546c38;
        g_5d9418.f4 += g_546c3c;
        g_5d9418.f8 += g_546c40;
        g_546b96[3].vx = (short)g_5d9418.f8;
        fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
        g_546bb8 = g_5d9418.f8 / 4;

        w.f7C = (int)g_546bae;
        out2->uv0 = *(short *)(q + 2);
        out2->uv1 = *(short *)(q + 4);
        out2->uv2 = *(short *)(q + 6);
        out2->uv3 = *(short *)(q + 8);
        out2->tpage = (short)w.tpage;
        out2->x3 = g_546b96[0].vx;
        out2->y3 = g_546b96[0].vy;
        w.f4C = w.clut & 0xffff;
        w.pal = g_00a31f94 + w.f4C * 8;
        out2->clut = *w.pal;
        w.f1C = (w.f10 + w.f7C + w.f14 + w.f20) >> 4;

        COLOR(v0, w.f20, out2->color0.w, w.col0);
        COLOR(w.pv2, w.f14, out2->color1.w, w.col1);
        COLOR(w.pv1, w.f10, out2->color2.w, w.col2);
        COLOR(w.pv3, w.f7C, out2->color3.w, w.col3);

        if (w.f1C >= 0x79c) w.fade = 0;
        if (w.f1C < 0) w.f1C = 0;
        if (w.f1C > 0x7ff) w.f1C = 0x7ff;
        out2->color0.c.a = 0x3c;
        if (fn_459ee0()) out2->clut = *w.pal;
        else if (g_00a2da50) {
            a = w.f1C - 0x17d;
            if (a <= 0) out2->clut = *w.pal;
            else out2->clut = g_00a31f94[(a > 0x1c0 ? 7 : a >> 6) + w.f4C * 8];
        } else out2->clut = *w.pal;
        a = w.f1C + w.fade;
        if (a < 0) a = 0;
        if (a > 0x7ff) a = 0x7ff;
        fn_454d20(&g_00a2d814[a], out2);
        out2++;
        w.ot2++;
        q += 12;
    }
    goto save;

err1:
    g_00a371c8 = 30;
    g_00a371cc = 0;
    g_00a2d7d8 = w.ot2;
    g_00a2d7dc = w.ot1;
    return;
err2:
    g_00a371c8 = 30;
    g_00a371cc = 1;
    g_00a2d7f0 = (int)out2;
    g_00a2d7f4 = (int)out1;
    g_00a2d7d8 = w.ot2;
    g_00a2d7dc = w.ot1;
    return;

save:
    g_00a2d7f0 = (int)out2;
    g_00a2d7f4 = (int)out1;
    g_00a2d7d8 = w.ot2;
    g_00a2d7dc = w.ot1;
}
