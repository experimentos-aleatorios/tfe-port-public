/* Imported semantic C from tfe-decomp-work/probes/screen_451b60/BEST_DRAFT.c */
/*
 * PORT NOTES (PC.EXE @ 0x00451b60, TU 26, __fastcall):
 * - Camera update for a CamObj `obj` and its controlled entity `ent = obj->f148`.
 * - Rebuilds the g_00a692xx/g_00a693xx camera globals from the entity pose,
 *   smooths yaw/pitch/distance over time (g_00a5c7d8 delta-time), runs ledge /
 *   collision probes (fn_4412f0, fn_441530, fn_4531b0, fn_454000, fn_454410)
 *   and commits the result with fn_4533c0(obj).
 * - 'short' locals are kept 16-bit on purpose: the target keeps them in 32-bit
 *   registers and repeatedly sign-extends them (movsx), matching MSVC 5.0 /O2.
 */
#include <stdlib.h>

typedef struct Vec3i
{
    int x;
    int y;
    int z;
} Vec3i;

typedef struct Src
{
    short f0;
    short f2;
    short f4;
    short f6;
} Src;

typedef struct Dst
{
    short code;
    short field_02;
    short field_04;
    unsigned char _pad06[14];
    short f14;
    short f16;
    short f18;
    unsigned char _pad1a[18];
    short f2c;
    short f2e;
    short f30;
    unsigned char _pad32[6];
    short f38;
    unsigned char _pad3a[4];
    short f3e;
    unsigned char _pad40[4];
    int f44;
} Dst;

typedef struct ScanEntry
{
    unsigned short id;
    short flags;
    unsigned char pad04[0x78];
} ScanEntry;

typedef struct Tbl5
{
    short v0;
    short v1;
    short v2;
    short v3;
    short v4;
} Tbl5;

typedef struct Ledge454410
{
    unsigned int flags;
    short key;
    short s_6;
    short s_8;
    short s_a;
    short pad_b[2];
} Ledge454410;

typedef struct Ent Ent;
typedef struct CamObj CamObj;

struct Ent
{
    unsigned char pad00[0x18];
    void *f18;                          /* +0x18 */
    unsigned char pad1c[0x60 - 0x1c];
    void *f60;                          /* +0x60 */
    unsigned char pad64[0x200 - 0x64];
    int f200;                           /* +0x200 */
    int f204;                           /* +0x204 */
    int f208;                           /* +0x208 */
    unsigned char pad20c[0x218 - 0x20c];
    short f218;                         /* +0x218 */
    short pad21a;
    short f21c;                         /* +0x21c */
    unsigned char pad21e[0x248 - 0x21e];
    unsigned int f248;                  /* +0x248 */
    unsigned int f24c;                  /* +0x24c */
    unsigned char pad250[0x294 - 0x250];
    unsigned int f294;                  /* +0x294 */
    unsigned char pad298[0x29c - 0x298];
    short f29c;                         /* +0x29c */
    short f29e;                         /* +0x29e */
    unsigned char pad2a0[0x2b6 - 0x2a0];
    short f2b6;                         /* +0x2b6 */
    short f2b8;                         /* +0x2b8 */
    unsigned char pad2ba[0x2bc - 0x2ba];
    unsigned short f2bc;                /* +0x2bc */
    unsigned short f2be;                /* +0x2be */
    short f2c0;                         /* +0x2c0 */
    unsigned char pad2c2[0x2ec - 0x2c2];
    unsigned char f2ec;                 /* +0x2ec */
    unsigned char pad2ed[0x2f1 - 0x2ed];
    unsigned char f2f1;                 /* +0x2f1 */
    unsigned char pad2f2[0x307 - 0x2f2];
    unsigned char f307;                 /* +0x307 */
};

struct CamObj
{
    unsigned char pad00[0x110];
    int f110;                           /* +0x110 */
    unsigned char pad114[0x148 - 0x114];
    Ent *f148;                          /* +0x148 */
    unsigned char pad14c[0x154 - 0x14c];
    short f154;                         /* +0x154 */
    unsigned char pad156[0x172 - 0x156];
    short f172;                         /* +0x172 */
    short f174;                         /* +0x174 */
    short f176;                         /* +0x176 */
};

extern void __fastcall fn_40c380(void *ecx, void *edx, int *out);
extern short __fastcall fn_40cff0(int x);
extern short __fastcall fn_40d010(int x);
extern void __fastcall fn_41ac40(Src *src, Dst *dst);
extern short __fastcall fn_41ad00(Ent *owner);
extern int __fastcall fn_41ae40(int x);
extern int __fastcall fn_41ae90(int dx, int dy);
extern void __fastcall fn_422d10(void);
extern void *__fastcall fn_424b60(Ent *obj, int type, int a, int b);
extern void __fastcall fn_43b0f0(short id, Ledge454410 *out);
extern int __fastcall fn_4412f0(Ent *ent, int x, int y, Ledge454410 *p);
extern int __fastcall fn_441530(int arg);
extern int __fastcall fn_4531b0(void *ent, Vec3i *target, Vec3i *out, int arg4);
extern short __fastcall fn_453280(short first, int count, short last);
extern void __fastcall fn_4533c0(void *self);
extern int __fastcall fn_454000(int *a, int *b, int c, int d, int e, int f, int g);
extern int __fastcall fn_454410(Ent *actor, Ledge454410 *ledge, int arg3, int *p_y);
extern int __fastcall fn_45e8a0(void);

extern int g_004c6560;
extern int g_004c6564;
extern int g_00a2d880;
extern int g_00a2d884;
extern int g_00a2d888;
extern int g_00a2d890;
extern int g_00a2d894;
extern int g_00a2d898;
extern int g_00a2d8a4;
extern ScanEntry g_00a2fc54[];
extern short g_00a371dc;
extern int g_00a5c7d8;
extern int g_00a5c7dc;
extern int g_00a5c7e0;
extern int g_00a692a0;
extern int g_00a692c4;
extern int g_00a692c8;
extern int g_00a692cc;
extern int g_00a692d4;
extern int g_00a692d8;
extern int g_00a692dc;
extern int g_00a692f4;
extern int g_00a692f8;
extern int g_00a692fc;
extern int g_00a69304;
extern int g_00a69308;
extern int g_00a6930c;
extern int g_00a69314;
extern int g_00a69318;
extern int g_00a6931c;
extern int g_00a69324;
extern int g_00a69328;
extern int g_00a6932c;
extern int g_00a69334;
extern int g_00a69338;
extern short g_00a6933e;
extern short g_00a69340;
extern short g_00a69342;
extern short g_00a69344;
extern int g_00a69348;
extern int g_00a6934c;
extern short g_00a69350;
extern short g_00a69352;
extern short g_00a69354;
extern short g_00a69356;
extern unsigned short g_00a69358;
extern short g_00a6935a;
extern int g_00a6935c;
extern int g_00a69364;
extern Tbl5 g_00a69370[];

void __fastcall t_451b60(CamObj *obj, short flags)
{
    int t0, t1, t2;
    int i;
    int st;
    int old5c;
    int v90[3];
    int out80[4];
    Ledge454410 ledge;
    int v60[9];
    int l54;
    int l50;
    int l4c;
    int l48;
    Vec3i o;
    int l38;
    int l34a;
    int l34b;
    int l34c;
    int l2c;
    Vec3i p;
    short a10;
    int si0;
    int l14;
    int l14b;
    int l10;
    Ent *ent;

    if ((obj->f154 & 0x80) == 0)
        g_00a5c7e0 = fn_45e8a0();
    g_00a5c7dc = fn_45e8a0();
    g_00a5c7d8 = g_00a5c7dc - g_00a5c7e0;
    g_00a5c7e0 = g_00a5c7dc;

    ent = obj->f148;
    old5c = g_00a6935c;
    g_00a6935c = ent->f248 & 0x12080000;
    if (g_00a6935c != 0 && old5c == 0)
    {
        fn_422d10();
        fn_424b60(ent, 0x19, 0x808080, 0);
    }

    if (((ent->f294 & 0x1000) || (ent->f248 & 0x20)) && ent->f2ec == 0)
        g_00a69356 = 1;
    else
        g_00a69356 = 0;

    if (obj->f154 & 8)
    {
        obj->f154 &= ~8;
        t0 = g_00a692f4;
        t1 = g_00a692f8;
        t2 = g_00a692fc;
        g_00a69334 = g_00a692c8;
        g_00a69304 = t0;
        g_00a69308 = t1;
        g_00a6930c = t2;
        g_00a69324 = t0;
        g_00a69328 = t1;
        g_00a6932c = t2;
        g_00a69314 = t0;
        g_00a69318 = t1;
        g_00a6931c = t2;
        g_00a69364 = 0;
    }

    if ((obj->f154 & 0x80) == 0)
    {
        ent->f248 &= ~0x80000u;
        g_00a69352 = (flags == 1);
        obj->f110 = 0x200;
        if (g_00a371dc == 1 || g_00a371dc == 2 || g_00a371dc == 0x83)
            fn_41ac40((Src *)g_004c6560, (Dst *)obj);
        g_00a692c4 = ent->f29c;
        g_00a692cc = ent->f29e;
        if (obj->f154 & 0x100)
        {
            g_00a692c8 = ent->f2b6;
        }
        else
        {
            obj->f154 &= ~0x200;
            g_00a692c8 = ent->f2b6 + 200;
        }
        g_00a69334 = g_00a692c8;
        g_00a692f4 = ent->f29c << 8;
        g_00a692fc = ent->f29e << 8;
        g_00a69304 = ent->f29c << 8;
        g_00a6930c = ent->f29e << 8;
        g_00a692f8 = ent->f2b6;
        g_00a69308 = ent->f2b6;
        g_00a6932c = g_00a692fc;
        g_00a6931c = g_00a692fc;
        g_00a69324 = g_00a692f4;
        g_00a69328 = ent->f2b6;
        g_00a69314 = g_00a692f4;
        g_00a69318 = ent->f2b6;
        g_00a69338 = 0;
        si0 = fn_41ad00(ent);
        g_00a6933e = (short)si0;
        g_00a69344 = (short)si0;
        g_00a6935c = 0;
        g_00a69356 = 0;
        g_00a69354 = 0;
        g_00a69358 = 1;
        g_00a6935a = 0;
        g_00a69350 = 0;
        g_00a692a0 = 0;
        g_00a69348 = 0;
        g_00a6934c = 0;
        g_00a69364 = 0;
        g_00a692d4 = 0x200;
        g_00a692d8 = si0 >> 4;
        obj->f154 &= (short)~0x0300;
    }

    g_00a69354 = 0;
    if (flags == 0x10 || flags == 8 || flags == 4 || (ent->f24c & 0x4000))
        g_00a69354 = 1;

    if (g_00a69352 != 0)
    {
        g_00a69352 = (short)(flags == 1);
    }
    else
    {
        g_00a69352 = 0;
        if (flags == 1)
        {
            if (g_00a69350 != 0 && --g_00a69350 == 0)
                g_00a69352 = flags;
        }
        else
            g_00a69350 = 5;
    }

    if (ent->f294 & 0x40)
        si0 = g_00a69344;
    else if (obj->f154 & 0x4000)
        si0 = obj->f172;
    else
        si0 = fn_41ad00(ent);
    l10 = fn_40d010(si0);
    l34a = fn_40cff0(si0);
    g_00a69344 = (short)si0;

    if ((((ent->f294 & 0x1000000) != 0) && ((ent->f294 & 0x10) != 0) && g_00a69354 == 0) ||
        (ent->f294 & 0x40000000) != 0 ||
        g_004c6564 != 0)
    {
        if ((ent->f294 & 0x40000000) != 0)
        {
            g_004c6564 = 1;
            p.x = g_00a69324;
            p.y = g_00a69328;
            p.z = g_00a6932c;
        }
        else if (g_004c6564 != 0)
        {
            g_004c6564 = 0;
            if ((ent->f294 & 0x1000000) != 0)
            {
                ent->f294 |= 0x10;
                p.x = g_00a69324;
                p.y = g_00a69328;
                p.z = g_00a6932c;
            }
            else
            {
                p.x = ent->f29c << 8;
                p.z = ent->f29e << 8;
            }
        }
        else
        {
            p.x = g_00a69324;
            p.y = g_00a69328;
            p.z = g_00a6932c;
        }
    }
    else
    {
        p.x = ent->f29c << 8;
        p.z = ent->f29e << 8;
    }
    l2c = 0;

    for (i = 0; i < 0x20; i++)
    {
        ScanEntry *fe = &g_00a2fc54[i];
        if ((fe->flags & 1) && (fe->flags & 0x400) == 0)
        {
            if ((ent->f2f1 == 0 && ent->f2bc == fe->id) ||
                (ent->f2f1 != 0 && ent->f2be == fe->id))
            {
                p.x += ent->f218;
                l2c = 1;
                p.z -= ent->f21c;
                break;
            }
        }
    }

    if (ent->f307 != 0 && ent->f2f1 == 0)
    {
        p.x += ent->f218;
        p.z -= ent->f21c;
    }

    p.y = ent->f2b6 + ent->f2b8;
    if (ent->f248 & 0x780000)
    {
        fn_40c380(ent, ent->f60, out80);
        p.x -= out80[0] << 8;
        p.z += out80[2] << 8;
        p.y -= (((out80[1] >> 4) + ent->f2c0 - 20) / 2);
    }
    g_00a69328 = p.y;
    o.x = p.x;
    o.z = p.z;
    g_00a69324 = p.x;
    g_00a6932c = p.z;
    g_00a6935a = 0;
    if (ent->f2f1 != 0)
    {
        g_00a692a0 = 0;
    }
    else if (fn_4531b0(ent->f18, &p, &o, ent->f2b6))
    {
        g_00a6935a = 1;
        g_00a692a0 = (int)ent->f18;
    }
    else if (fn_4531b0((void *)g_00a692a0, &p, &o, ent->f2b6))
    {
        g_00a6935a = 1;
    }
    else
    {
        g_00a692a0 = 0;
    }

    if (g_00a6935a == 0)
    {
        if (l2c != 0)
        {
            o.x = p.x;
            o.z = p.z;
        }
        else if (flags == 0xA || flags == 0xB)
        {
            o.x = g_00a692f4 + ((((l10 * 5) * 5) * 5 * 2) >> 6);
            o.z = g_00a692fc + ((((l34a * 5) * 5) * 5 * 2) >> 6);
        }
        else
        {
            o.x = p.x + ((((l10 * 5) * 5) * 5 * 2) >> 6);
            o.z = p.z + ((((l34a * 5) * 5) * 5 * 2) >> 6);
        }
    }

    {
        int d;
        int acc;
        int n;

        d = (p.x - g_00a692f4) >> 2;
        st = (g_00a5c7d8 * 30 + 500) / 1000;
        acc = d;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 2;
                acc += d;
            } while (--n);
        }
        g_00a692f4 += (short)acc;

        d = (p.z - g_00a692fc) >> 2;
        acc = d;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 2;
                acc += d;
            } while (--n);
        }
        g_00a692fc += (short)acc;

        d = (o.x - g_00a69304) >> 3;
        acc = d;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 3;
                acc += d;
            } while (--n);
        }
        g_00a69304 += (short)acc;

        d = (o.z - g_00a6930c) >> 3;
        acc = d;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 3;
                acc += d;
            } while (--n);
        }
        g_00a6930c += (short)acc;

        d = (((p.x + o.x) >> 1) - g_00a69314) >> 3;
        acc = d;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 3;
                acc += d;
            } while (--n);
        }
        g_00a69314 += (short)acc;

        d = (((p.z + o.z) >> 1) - g_00a6931c) >> 3;
        acc = d;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 3;
                acc += d;
            } while (--n);
        }
        g_00a6931c += (short)acc;
    }

    {
        int dist;

        dist = fn_41ae40((((o.x - p.x) >> 9) * ((o.x - p.x) >> 9)) +
                         (((o.z - p.z) >> 9) * ((o.z - p.z) >> 9)));
        l10 = dist;
        if (obj->f154 & 0x4000)
            l10 += obj->f174 - 0x10e;

        if (ent->f2f1 != 0)
            l10 += (g_00a69352 ? -28 : 0) + 0x10e + 100;
        else if (g_00a6935a != 0)
            l10 += 0x10e;
        else if (g_00a69358 != 0)
            l10 += (g_00a69352 ? -27 : 0) + 0x10e;
        else
            l10 += (g_00a69352 ? -28 : 0) + 0x10e;
        if (g_00a69354 != 0)
            l10 += 20;
        l2c = l10;
    }

    {
        int cur;
        int d;
        int acc;
        int st;
        int n;

        cur = g_00a69338 + g_00a69364;
        d = (l2c - cur) >> 2;
        acc = d;
        st = (g_00a5c7d8 * 30 + 500) / 1000;
        if (st > 1)
        {
            n = st - 1;
            do
            {
                d >>= 2;
                acc += d;
            } while (--n);
        }
        g_00a69338 = cur + (short)acc;
    }

    if ((obj->f154 & 0x80) == 0)
    {
        g_00a69304 = o.x;
        g_00a69338 = l10 + 100;
        g_00a692f4 = p.x;
        g_00a692fc = p.z;
        g_00a6930c = o.z;
        g_00a69314 = p.x;
        g_00a6931c = p.z;
    }

    {
        int ax, az, px, pz;

        if (obj->f154 & 0x80)
        {
            ax = g_00a69314;
            az = g_00a6931c;
            px = g_00a692f4;
            pz = g_00a692fc;
        }
        else
        {
            ax = px = p.x;
            az = pz = p.z;
        }
        v60[0] = -ax >> 8;
        v60[1] = -g_00a69334;
        v60[2] = az >> 8;
        v90[0] = -px >> 8;
        v90[1] = -g_00a69334;
        v90[2] = pz >> 8;

        l34b = (short)fn_454000(v60, v90, g_00a69338, 0, 0xaaa, si0, 0xb);
        l38 = (l34b >= 1 && g_00a69370[0].v0 == g_00a69370[0].v1);
    }

    if (g_00a69352 != 0 && g_00a69354 == 0 &&
        flags != 0 && flags != 0xa && flags != 0xb && flags != 6 &&
        flags != 7 && flags < 0x29)
        l14 = 1;
    else
        l14 = 2;

    a10 = (short)si0;
    if (g_00a6935a != 0)
        a10 = g_00a6933e;

    {
        short ok = 1;

        for (i = 0; i < l34b; i++)
        {
            short lo = g_00a69370[i].v0;
            short hi = g_00a69370[i].v1;
            if (a10 >= lo && a10 <= hi)
            {
                ok = 0;
                break;
            }
            if (lo > hi && (a10 >= lo || a10 <= hi))
            {
                ok = 0;
                break;
            }
        }

        if (ok)
        {
            short base = g_00a6933e;
            short delta = (short)(a10 - base);
            int sh = l14;
            int st = (g_00a5c7d8 * 30 + 500) / 1000;
            int n;

            g_00a69364 = 0;
            if (sh != 0)
            {
                int d = delta >> sh;
                int acc = d;
                if (st > 1)
                {
                    n = st - 1;
                    do
                    {
                        d >>= sh;
                        acc += d;
                    } while (--n);
                }
                base = (short)(base + (short)acc);
            }
            g_00a6933e = base;

            ok = 1;
            for (i = 0; i < l34b; i++)
            {
                short lo = g_00a69370[i].v0;
                short hi = g_00a69370[i].v1;
                if (base >= lo && base <= hi)
                {
                    ok = 0;
                    break;
                }
                if (lo > hi && (base >= lo || base <= hi))
                {
                    ok = 0;
                    break;
                }
            }
            if (ok == 0)
            {
                base = a10;
                g_00a6933e = base;
            }
        }
        else
        {
            short r;
            a10 = g_00a6933e;
            r = fn_453280(a10, l34b, 0);

            if (obj->f154 & 0x80)
            {
                int sh = l14;
                int d = (int)(short)(r - g_00a6933e) >> sh;
                int acc = d;
                int st = (g_00a5c7d8 * 30 + 500) / 1000;
                int n;

                if (st > 1)
                {
                    n = st - 1;
                    do
                    {
                        d >>= sh;
                        acc += d;
                    } while (--n);
                }
                g_00a6933e = (short)(g_00a6933e + (short)acc);
            }
            else
            {
                g_00a6933e = r;
                g_00a692d8 = r >> 4;
            }

            ok = 1;
            for (i = 0; i < l34b; i++)
            {
                short lo = g_00a69370[i].v0;
                short hi = g_00a69370[i].v1;
                if (g_00a6933e >= lo && g_00a6933e <= hi)
                {
                    ok = 0;
                    break;
                }
                if (lo > hi && (g_00a6933e >= lo || g_00a6933e <= hi))
                {
                    ok = 0;
                    break;
                }
            }
            if (ok != 0)
            {
                g_00a69364 = 0;
            }
            else
            {
                short g42 = g_00a69342;
                if (r != g42)
                    g_00a69364 = 0;
                if (g_00a69364 == 0)
                {
                    g_00a69340 = a10;
                    g_00a69342 = r;
                }
                {
                    short d1 = (short)(g_00a69342 - g_00a6933e);
                    short d2 = (short)(g_00a6933e - g_00a69340);
                    if (abs((int)d1 + (int)d2) > 0x7d00)
                    {
                        g_00a69364 = 0;
                    }
                    else
                    {
                        int v;
                        int s1 = (int)(short)fn_40d010(d2 / 2);
                        int c1 = (int)(short)fn_40d010(d1 / 2);
                        int c2 = (int)(short)fn_40cff0((d1 - d2) / 2);
                        if (c2 != 0)
                            v = abs((c1 * s1) / c2);
                        else
                            v = 0;
                        g_00a69364 = (g_00a69338 * v) >> 13;
                        g_00a69338 -= g_00a69364;
                    }
                }
            }
        }
    }

    {
        int sn = (int)(short)fn_40d010(g_00a6933e);
        int cs = (int)(short)fn_40cff0(g_00a6933e);
        int dx = (g_00a69314 - g_00a692f4) >> 8;
        int dz = (g_00a6931c - g_00a692fc) >> 8;
        int v;
        int h2;
        int w;
        int nx;
        int nz;
        int d;
        int acc;
        int st;
        int n;

        v = dx * cs - dz * sn;
        v = abs(v) >> 14;
        h2 = g_00a69338;
        h2 = fn_41ae40(h2 * h2 - v * v);
        w = (-(dz * cs + dx * sn)) >> 14;
        w += h2;

        nx = (g_00a692f4 >> 8) - ((w * sn) >> 14);
        nz = (g_00a692fc >> 8) - ((w * cs) >> 14);
        l4c = nx;
        l54 = nz;
        l14b = w;
        if ((obj->f154 & 0x80) == 0)
        {
            g_00a692c4 = nx;
            g_00a692cc = nz;
        }

        dx = nx - g_00a692c4;
        dz = nz - g_00a692cc;

        if (l38 != 0)
        {
            g_00a69348 = 0;
            g_00a6934c = 0;
        }
        else
        {
            int len0;
            int len;
            int lim;

            len0 = fn_41ae40(dx * dx + dz * dz);
            len = len0;
            lim = (1230 * g_00a5c7d8 + 20500) / 1000;
            if (len > lim)
                len = lim;
            if (len < 0)
                len = 0;
            if (len0 != 0)
            {
                dx = dx * len / len0;
                dz = dz * len / len0;
            }

            if (abs(dx) < abs(g_00a69348))
                g_00a69348 = dx;
            else
            {
                d = (dx - g_00a69348) >> 1;
                acc = d;
                st = (g_00a5c7d8 * 30 + 500) / 1000;
                if (st > 1)
                {
                    n = st - 1;
                    do
                    {
                        d >>= 1;
                        acc += d;
                    } while (--n);
                }
                g_00a69348 += (short)acc;
            }
            if (abs(dz) < abs(g_00a6934c))
                g_00a6934c = dz;
            else
            {
                d = (dz - g_00a6934c) >> 1;
                acc = d;
                st = (g_00a5c7d8 * 30 + 500) / 1000;
                if (st > 1)
                {
                    n = st - 1;
                    do
                    {
                        d >>= 1;
                        acc += d;
                    } while (--n);
                }
                g_00a6934c += (short)acc;
            }
        }
    }

    {
        int bx0 = 0;

        g_00a692c4 += g_00a69348;
        g_00a692cc += g_00a6934c;
        g_00a69358 = 0;
        l10 = 0;

        if (fn_4412f0(ent, g_00a692f4 >> 8, g_00a692fc >> 8, &ledge))
        {
            if (ledge.flags & 0x2000)
                g_00a69358 |= 1;
            fn_43b0f0(ledge.key, &ledge);
            l14b = ledge.s_6;
            l10 = ledge.flags & 0x140081;
        }
        if (fn_4412f0(ent, g_00a692c4, g_00a692cc, &ledge))
        {
            if (ledge.flags & 0x2000)
                g_00a69358 |= 2;
        }
        if (g_00a69358 == 0)
        {
            g_00a2d884 = 0;
            g_00a2d880 = -g_00a692c4;
            g_00a2d888 = g_00a692cc;
            g_00a2d898 = g_00a692fc >> 8;
            g_00a2d890 = (-g_00a692f4) >> 8;
            g_00a2d894 = 0;
            if (fn_441530(0x80))
            {
                g_00a69358 |= 4;
                l14b = g_00a2d8a4;
            }
        }

        l50 = p.y;
        l38 = 0;
        if ((ent->f248 & 0x1000000) == 0)
        {
            if (((ent->f294 & 0x1000) || (ent->f248 & 0x20)) && ent->f2ec == 0)
            {
                if (g_00a69358 & 5)
                {
                    int t = l14b - p.y;
                    if (t < 0x15e && t > 0)
                    {
                        p.y = ent->f2b6;
                        l50 = p.y;
                        l38 = -ent->f2b8;
                    }
                    else
                    {
                        int y = p.y - ent->f2b8;
                        l50 = y;
                        if (ent->f2b8 >= 0)
                        {
                            l50 = y + ent->f2b8 * 384 / 256;
                            p.y += (-100 * ent->f2b8) / 256;
                        }
                        else
                        {
                            l50 = (-ent->f204) >> 4;
                            p.y += ent->f2b8;
                        }
                    }
                }
                else
                {
                    int y = p.y - ent->f2b8;
                    l50 = y;
                    if (ent->f2b8 >= 0)
                    {
                        l50 = y + ent->f2b8 * 384 / 256;
                        p.y += (-100 * ent->f2b8) / 256;
                    }
                    else
                    {
                        l50 = (-ent->f204) >> 4;
                        p.y += ent->f2b8;
                    }
                }
            }
            else
            {
                if (obj->f154 & 0x4000)
                    l50 = p.y + obj->f176;
                else if (ent->f248 & 0x10000)
                {
                    if (l10 == 0x40080)
                        l50 = p.y + 0x48;
                }
                else
                {
                    if (l10 == 0x100001)
                        l50 = p.y + 0x48;
                }
            }
            if (g_00a69358 & 5)
            {
                int t = l14b - p.y;
                if (t < 0x1e && t > 0)
                    l50 -= 0x1e;
            }
        }
        if (ent->f2f1 != 0)
            l50 -= 0x58;
        if (ent->f2c0 == 0x31)
            l50 -= 0x64;

        if (g_00a6935a != 0)
        {
            if (g_00a69358 != 0)
            {
                l50 += 0xc8;
                g_00a692f8 = p.y + 0x91;
            }
            else
            {
                l50 += 0x10e;
                g_00a692f8 = p.y + 0x82;
            }
        }
        else
        {
            if (g_00a69358 != 0)
            {
                l50 += 0xbe;
                g_00a692f8 = p.y + 0x82;
            }
            else
            {
                if (g_00a69352 != 0 && g_00a69354 == 0 &&
                    flags != 0 && flags != 0xa && flags != 0xb && flags != 6 &&
                    flags != 7 && flags < 0x29)
                    l50 += 0xfa;
                else
                    l50 += 0xc8;
                g_00a692f8 = p.y + 0x6e;
            }
        }
        bx0 = 0;

        g_00a69334 += (l50 - g_00a69334) / 10;

        {
            int dist = fn_41ae40(((g_00a69314 >> 8) - g_00a692c4) * ((g_00a69314 >> 8) - g_00a692c4) +
                                 ((g_00a6931c >> 8) - g_00a692cc) * ((g_00a6931c >> 8) - g_00a692cc));
            if (l2c > dist && g_00a69358 == 0 && g_00a6935a != 0)
                l50 += fn_41ae40(l2c * l2c - dist * dist);
        }

        l34c = fn_454410(ent, &ledge, p.y, &l50);
        {
            int d = (l50 - g_00a692c8) / 10;
            int acc = d;
            int st = (g_00a5c7d8 * 30 + 500) / 1000;
            int n;

            if (st > 1)
            {
                n = st - 1;
                do
                {
                    d /= 10;
                    acc += d;
                } while (--n);
            }
            g_00a692c8 += (short)acc;
        }
        if (l34c == 1)
        {
            if (g_00a692c8 > l50)
                g_00a692c8 = l50;
        }
        else if (l34c == 2)
        {
            if (g_00a692c8 < l50)
                g_00a692c8 = l50;
        }

        if ((obj->f154 & 0x80) == 0)
        {
            g_00a69334 = l50;
            g_00a692c8 = l50 + 200;
            g_00a692f8 = p.y - 100;
            obj->f154 |= 0x80;
        }
        (void)bx0;
    }

    {
        int a64;
        int d;
        int dist2;

        a64 = fn_41ae90((g_00a692f4 >> 8) - g_00a692c4, (g_00a692fc >> 8) - g_00a692cc);
        dist2 = fn_41ae40((((p.x + o.x) >> 9) - g_00a692c4) * (((p.x + o.x) >> 9) - g_00a692c4) +
                          (((p.z + o.z) >> 9) - g_00a692cc) * (((p.z + o.z) >> 9) - g_00a692cc));
        d = fn_41ae90((g_00a69304 >> 8) - g_00a692c4, (g_00a6930c >> 8) - g_00a692cc) - a64;
        d &= 0xFFF;
        if ((short)d <= (short)0xF800)
            d += 0x1000;
        else if ((short)d >= 0x7FF)
            d -= 0x1000;
        a64 += (short)d >> 1;

        {
            int step;
            if (((ent->f294 & 0x1000) != 0 || (ent->f248 & 0x20) != 0) && ent->f2ec == 0)
                step = l38;
            else if (ent->f248 & 0x10000)
                step = (l10 == 0x40080) ? 0x4E : l38;
            else
                step = (l10 == 0x100001) ? 0x4E : l38;
            if (ent->f2f1 != 0)
                step = 0x58;
            if (ent->f2c0 == 0x31)
                step = 0x64;

            {
                int v = fn_41ae90(g_00a692c8 + step - g_00a692f8, dist2);
                int v1 = (v - g_00a692d4) & 0xFFF;
                int v2;

                if ((short)v1 <= (short)0xF800)
                    v1 += 0x1000;
                else if ((short)v1 >= 0x7FF)
                    v1 -= 0x1000;
                g_00a692d4 += (short)v1 >> 4;

                v2 = (a64 - g_00a692d8) & 0xFFF;
                g_00a692dc = 0;
                if ((short)v2 <= (short)0xF800)
                    v2 += 0x1000;
                else if ((short)v2 >= 0x7FF)
                    v2 -= 0x1000;
                g_00a692d8 += (short)v2 >> 1;
            }
        }
    }

    fn_4533c0(obj);
}
