/* Imported semantic C from tfe-decomp-work/probes/screen_42bad0/BEST_DRAFT.c */
/*
 * PORT NOTES
 * Target: PC.EXE 0x0042bad0 (TU 14, GAME) - MSVC 5.0 SP3 11.00.7022 /Gr /O2.
 * Particle primitive emitter:
 *  - early-outs unless the pad mask (0x1e0) is active,
 *  - picks up to two scene objects from the pad bits,
 *  - builds the rotation triple handed to fn_458650,
 *  - walks the particle record table and emits one 0x28-byte POLY_FT4 packet
 *    per visible record, fog-blending the model colour.
 * Fog blend globals/idioms mirror the verified sibling t_446b30 (src/g24).
 * All frame slots live in one Locals block so every access lands on the
 * original [esp+off] (derived from the target disassembly).
 */

typedef struct Color4 { unsigned char r, g, b, a; } Color4;
typedef struct SVector { short x, y, z, w; } SVector;

typedef struct MATRIX {
    short m[9];                /* 0x00 */
    short pad;                 /* 0x12 */
    int t[3];                  /* 0x14 */
} MATRIX;

typedef struct Model {
    Color4 color;              /* 0x00 */
    int uv0;                   /* 0x04 */
    int uv1;                   /* 0x08 */
    unsigned short u2;                  /* 0x0c */
    unsigned char i0e;         /* 0x0e */
    unsigned char i0f;         /* 0x0f */
    short u3;                  /* 0x10 */
    unsigned char i12;         /* 0x12 */
    unsigned char i13;         /* 0x13 */
} Model;

typedef struct Node {
    char pad0[8];
    SVector *verts;            /* 0x08 */
    char pad0c[0xc];
    Model *model;              /* 0x18 */
} Node;

typedef struct ObjSub { char pad0[0x38]; Node *node; } ObjSub;
typedef struct Obj { char pad0[4]; ObjSub *f04; } Obj;

typedef struct AnimInfo {
    unsigned int field0;       /* 0x00 */
    unsigned char pad4[6];
    short fieldA;              /* 0x0a */
    short fieldC;              /* 0x0c */
    unsigned char padE[22];
} AnimInfo;

typedef struct POLY_FT4 {
    unsigned int tag;          /* 0x00 */
    unsigned char r0, g0, b0, code;  /* 0x04 */
    short x0, y0;              /* 0x08 */
    unsigned char u0, v0;      /* 0x0c */
    unsigned short clut;       /* 0x0e */
    short x1, y1;              /* 0x10 */
    unsigned char u1, v1;      /* 0x14 */
    unsigned short tpage;      /* 0x16 */
    short x2, y2;              /* 0x18 */
    unsigned char u2, v2;      /* 0x1c */
    unsigned short pad1e;      /* 0x1e */
    short x3, y3;              /* 0x20 */
    unsigned char u3, v3;      /* 0x24 */
    unsigned short pad26;      /* 0x26 */
} POLY_FT4;

typedef struct Locals {
    int dist;                  /* +0x00 -> S+0x10 */
    int clamp;                 /* +0x04 -> S+0x14 */
    int local;                 /* +0x08 -> S+0x18 */
    POLY_FT4 *out;             /* +0x0c -> S+0x1c */
    short *rec;                /* +0x10 -> S+0x20 */
    short rot[3];              /* +0x14 -> S+0x24 */
    short pad1a;               /* +0x1a */
    int color;                 /* +0x1c -> S+0x2c */
    int pad20;                 /* +0x20 */
    int i;                     /* +0x24 -> S+0x34 */
    Model *m;                  /* +0x28 -> S+0x38 */
    Model *n;                  /* +0x2c -> S+0x3c */
    short rotFlag;             /* +0x30 -> S+0x40 */
    short pad32;               /* +0x32 */
    SVector *v13a;             /* +0x34 -> S+0x44 */
    short n_u3;                /* +0x38 -> S+0x48 */
    short pad3a;               /* +0x3a */
    int m_uv0;                 /* +0x3c -> S+0x4c */
    SVector *v12a;             /* +0x40 -> S+0x50 */
    int m_uv1;                 /* +0x44 -> S+0x54 */
    SVector *v0fa;             /* +0x48 -> S+0x58 */
    short m_u2;                /* +0x4c -> S+0x5c */
    short pad4e;               /* +0x4e */
    int n_uv0;                 /* +0x50 -> S+0x60 */
    short m_u3;                /* +0x54 -> S+0x64 */
    short pad56;               /* +0x56 */
    short n_u2;                /* +0x58 -> S+0x68 */
    short pad5a;               /* +0x5a */
    SVector *v13b;             /* +0x5c -> S+0x6c */
    SVector *v12b;             /* +0x60 -> S+0x70 */
    SVector *v0fb;             /* +0x64 -> S+0x74 */
    int n_uv1;                 /* +0x68 -> S+0x78 */
    SVector sv;                /* +0x6c -> S+0x7c */
    SVector *v0ea;             /* +0x74 -> S+0x84 */
    SVector *v0eb;             /* +0x78 -> S+0x88 */
    MATRIX m2;                 /* +0x7c -> S+0x8c */
    MATRIX m1;                 /* +0x9c -> S+0xac */
} Locals;

extern unsigned int *g_004b5c58;
extern POLY_FT4 *g_00a2d7cc;
extern int g_00a2d7e4;
extern int *g_00a2d814;
extern AnimInfo *g_00a2fa00;
extern Obj *g_00a319d4, *g_00a319d8, *g_00a319dc, *g_00a319e0;
extern short g_00a5c66a;
extern short g_00a2e0c6;
extern short g_00a2e0c8[];
extern char g_00a5c680[];
extern Color4 g_00546b78;
extern short g_00546b7c;
extern short g_00546b7e;
extern short g_00546b80;
extern int g_00546b84;
extern int g_00546b88;
extern int g_00546b8c;
extern short g_00546b94;
extern Color4 g_00546bcc;
extern unsigned char g_00546bcd;
extern unsigned char g_00546bce;

extern void __fastcall fn_454d20(int *a, POLY_FT4 *b);
extern void __fastcall fn_4585e0(void *p);
extern void __fastcall fn_458630(void *p);
extern short *__fastcall fn_458650(const short *angles, short *out);
extern void *__fastcall fn_458810(void *m0, MATRIX *m1, MATRIX *m2);
extern int __fastcall fn_459020(SVector *a, SVector *b, SVector *c, SVector *d,
                                SVector *o1, SVector *o2, SVector *o3, SVector *o4,
                                int *unused, int *outFlag);
extern int __fastcall fn_459280(SVector *in, int *out, int *out2);

void __cdecl t_42bad0(void)
{
    Locals l;
    Obj *objA = 0;
    Obj *objB = 0;
    Node *na;
    Node *nb;
    SVector *av;
    SVector *bv;
    AnimInfo *ai;
    unsigned char *p;
    int idx;
    int scaled;

    l.out = g_00a2d7cc;
    if ((*g_004b5c58 & 0x1e0u) == 0)
        return;

    if (*g_004b5c58 & 0x80u) {
        objA = g_00a319d4;
        objB = objA;
    }
    if (*g_004b5c58 & 0x40u) {
        objA = g_00a319d8;
        objB = objA;
    }
    if (*g_004b5c58 & 0x20u) {
        objA = g_00a319dc;
        objB = g_00a319e0;
    }

    l.rot[0] = 0;
    l.rot[2] = 0xc00;
    l.rot[1] = 0x400 - g_00a5c66a;
    if ((*g_004b5c58 & 0x20u) && (*g_004b5c58 & 0x100u))
        l.rot[0] = 0;
    else
        l.rot[0] = 0x38;
    if (*g_004b5c58 & 0x80u)
        l.rot[0] = (l.rot[0] + (g_00a2e0c6 >> 2)) & 0xfff;

    fn_458650(l.rot, (short *)&l.m1);

    if (objA != 0 && objB != 0) {
        na = objA->f04->node;
        nb = objB->f04->node;
        l.m = na->model;
        l.n = nb->model;
        if (l.m != 0 && l.n != 0) {
            av = na->verts;

            l.v0ea = av + l.m->i0e;
            l.v0fa = av + l.m->i0f;
            l.v12a = av + l.m->i12;
            l.v13a = av + l.m->i13;
            bv = nb->verts;
            l.v0eb = bv + l.m->i0e;
            l.v0fb = bv + l.m->i0f;
            l.v12b = bv + l.m->i12;
            l.v13b = bv + l.m->i13;

            l.m_uv0 = l.m->uv0;
            l.m_uv1 = l.m->uv1;
            l.m_u2 = l.m->u2;
            l.m_u3 = l.m->u3;
            l.n_uv0 = l.n->uv0;
            l.n_uv1 = l.n->uv1;
            l.n_u2 = l.n->u2;
            l.n_u3 = l.n->u3;

            l.rec = g_00a2e0c8;
            l.i = 0;
            p = (unsigned char *)l.out + 0x18;
            for (l.rec = g_00a2e0c8; l.rec < g_00a2e0c8 + 0x800; l.rec += 8, l.i++) {
                idx = l.rec[-4];
                if (idx == -1)
                    continue;
                if ((*g_004b5c58 & 0x80u) && (l.i & 1))
                    continue;
                {
                    fn_4585e0(g_00a5c680);
                    fn_458630(g_00a5c680);

                    ai = &g_00a2fa00[idx];
                    l.sv.z = ai->fieldC + l.rec[2];
                    l.sv.x = ai->fieldA + l.rec[0];
                    l.sv.y = -(l.rec[-2] + l.rec[-3] + l.rec[1]);

                    fn_459280(&l.sv, &l.m2.t[0], &l.local);
                    fn_458810(g_00a5c680, &l.m1, &l.m2);
                    fn_4585e0(&l.m2);
                    fn_458630(&l.m2);

                    if ((*g_004b5c58 & 0x20u) && l.rec[-1] != 0) {
                        l.rotFlag = 1;
                        l.dist = fn_459020(l.v0eb, l.v0fb, l.v13b, l.v12b,
                                           (SVector *)(p - 0x10), (SVector *)(p - 8),
                                           (SVector *)p, (SVector *)(p + 8),
                                           &l.local, &l.local);
                        l.color = *(int *)&l.n->color;
                    } else {
                        l.rotFlag = 0;
                        l.dist = fn_459020(l.v0ea, l.v0fa, l.v13a, l.v12a,
                                           (SVector *)(p - 0x10), (SVector *)(p - 8),
                                           (SVector *)p, (SVector *)(p + 8),
                                           &l.local, &l.local);
                        l.color = *(int *)&l.m->color;
                    }

                    if (g_00a2d7e4 == 0x310)
                        break;

                    l.dist = l.dist > 0x7ff ? 0x7ff : l.dist;
                    l.dist = l.dist < 0 ? 0 : l.dist;

                    scaled = l.dist * 4;
                    if (scaled > 0xbea) {
                        short t = (short)((scaled - 0xbea) * 4);
                        int r, g, b;

                        g_00546b94 = t;
                        *(int *)&g_00546b78 = l.color;
                        r = ((l.color & 0xff) * (0x1000 - t) + (*(int *)&g_00546bcc & 0xff) * t) >> 12;
                        g = (((l.color >> 8) & 0xff) * (0x1000 - t) + g_00546bcd * t) >> 12;
                        b = (((l.color >> 16) & 0xff) * (0x1000 - t) + g_00546bce * t) >> 12;
                        if (r > 0xff) r = 0xff;
                        else if (r < 0) r = 0;
                        if (g > 0xff) g = 0xff;
                        else if (g < 0) g = 0;
                        if (b > 0xff) b = 0xff;
                        else if (b < 0) b = 0;
                        g_00546b78.r = (unsigned char)r;
                        g_00546b78.g = (unsigned char)g;
                        g_00546b7c = g_00546b78.r;
                        g_00546b84 = g_00546b7c;
                        g_00546b78.b = (unsigned char)b;
                        g_00546b7e = g_00546b78.g;
                        g_00546b88 = g_00546b7e;
                        g_00546b80 = g_00546b78.b;
                        g_00546b8c = g_00546b80;
                        *(int *)(p - 0x14) = *(int *)&g_00546b78;
                        p[-0x11] = l.m->color.a;
                    } else if (scaled < 0x2bc) {
                        short t = (short)((0x2bc - scaled) << 4);
                        int r, g, b;

                        *(int *)&g_00546b78 = l.color;
                        g_00546b94 = t;
                        r = ((l.color & 0xff) * (0x1000 - t) + (*(int *)&g_00546bcc & 0xff) * t) >> 12;
                        g = (((unsigned char)(l.color >> 8)) * (0x1000 - t) + g_00546bcd * t) >> 12;
                        b = (((l.color >> 16) & 0xff) * (0x1000 - t) + g_00546bce * t) >> 12;
                        if (r > 0xff) r = 0xff;
                        else if (r < 0) r = 0;
                        if (g > 0xff) g = 0xff;
                        else if (g < 0) g = 0;
                        if (b > 0xff) b = 0xff;
                        else if (b < 0) b = 0;
                        g_00546b78.r = (unsigned char)r;
                        g_00546b78.g = (unsigned char)g;
                        g_00546b7c = g_00546b78.r;
                        g_00546b84 = g_00546b7c;
                        g_00546b78.b = (unsigned char)b;
                        g_00546b7e = g_00546b78.g;
                        g_00546b88 = g_00546b7e;
                        g_00546b80 = g_00546b78.b;
                        g_00546b8c = g_00546b80;
                        *(int *)(p - 0x14) = *(int *)&g_00546b78;
                        p[-0x11] = l.m->color.a;
                    } else {
                        *(int *)(p - 0x14) = l.color;
                    }

                    if (l.rotFlag != 0) {
                        int t = 4 - l.rec[-1];

                        t = ((t & 2) << 7) + (t & 1);
                        t <<= 4;
                        *(int *)(p - 0xc) = t + l.n_uv0;
                        *(int *)(p - 4) = t + l.n_uv1;
                        *(short *)(p + 4) = (short)(t + l.n_u2);
                        *(short *)(p + 0xc) = (short)(t + l.n_u3);
                    } else {
                        *(int *)(p - 0xc) = l.m_uv0;
                        *(int *)(p - 4) = l.m_uv1;
                        *(short *)(p + 4) = l.m_u2;
                        *(short *)(p + 0xc) = l.m_u3;
                    }

                    fn_454d20(&g_00a2d814[l.dist], l.out);
                    g_00a2d7e4++;
                    l.out++;
                    p += 0x28;
                }
            }
        }
    }
    g_00a2d7cc = l.out;
}
