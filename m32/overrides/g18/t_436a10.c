/* PORT OVERRIDE of tfe-decomp-2/src/g18/t_436a10.c -- hooks 3D mission briefing into --smooth. */
/*
 * PORT NOTES:
 * PC.EXE VA 0x00436a10..0x00438150 (TU 18, GAME). Full merged game-tick/init
 * routine: global setup, item creation, camera/scene state, input switch,
 * entity updates and early exits. __fastcall (ecx/edx), FPO (no stack frame).
 * MSVC 5.0 SP3 /nologo /Gr /O2 /c.
 *
 * BREAKTHROUGH: keep the config pointer live in eax across the initial global
 * stores; increment the byte argument of fn_458460 to an int parameter so
 * MSVC emits xor ecx,ecx before the fastcall.
 */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef short s16; typedef int s32;
typedef struct { s16 lo, hi; } Pair16;
typedef union { int i; Pair16 w; } IntPair;

typedef struct PanelA { u8 p0[0x16]; u8 f16, f17, f18; u8 p19[0x43]; } PanelA;
typedef struct POLY_FT4 {
 u32 tag; u8 r0,g0,b0,code; s16 x0,y0; u8 u0,v0; u16 clut;
 s16 x1,y1; u8 u1,v1; u16 tpage; s16 x2,y2; u8 u2,v2; u16 pad1e;
 s16 x3,y3; u8 u3,v3; u16 pad26;
} POLY_FT4;
typedef struct Item414980 {
 u8 p0[0x0c]; s16 f0c,f0e,f10,f12,f14,f16; u8 p18[8]; int f20,f24; u8 p28[4]; u8 f2c; u8 p2d[3];
} Item414980;
typedef struct GameObj {
 u8 p0[0x200]; int f200; u8 p204[4]; int f208; u8 p20c[0x88]; u32 flags; u8 p294[0x2c];
} GameObj;
typedef struct Ent409070 {
 u8 p0[0x250]; u32 active; u8 p254[0x14]; int result; u8 p26c[0x28];
 u32 flags, state; u8 p29c[0x20]; s16 counter; u8 p2c2[0x30]; u8 mode; u8 p2f3[8];
 u8 prev302, src303, p304, cur305, src306, p307, src308, cur309, cur30a, src30b;
} Ent409070;

extern char g_004c6418;
typedef union { u8 b; int i; } ByteInt;
extern ByteInt g_004c6400;
extern u8 g_004c63fc;
extern int g_004c64a4, g_004c64a8, g_004c64c0, g_004c64c8, g_004c6538;
extern s16 g_004c6558;
extern int g_00a2c16c;
extern POLY_FT4 *g_00a2d7cc;
extern void *g_00a2d7d4;
extern unsigned int g_00a2d7e4;
extern s16 g_00a2da5c, g_00a2da5e;
extern u32 g_00a2fac0[0x1db7];
extern int g_00a365dc;
extern u16 g_00a365ee;
extern u32 g_00a3719c, g_00a371a0;
extern s16 g_00a371d4, g_00a371d6, g_00a371dc, g_00a371e0;
extern s16 g_00a37cd8[], g_00a37cda[], g_00a37cdc[], g_00a37cde[], g_00a37ce0[];
extern s16 g_00a37ce2[], g_00a37ce4[], g_00a37ce6[], g_00a37cea[];
extern PanelA g_00a380c0, g_00a4a058;
extern u8 g_004b39d8[], g_004b39e8[], g_004b39f8[], g_004b5858[], g_004b58c8[];
extern u16 g_004b58d6;
extern s16 g_00a5c660, g_00a5c662, g_00a5c664, g_00a5c668, g_00a5c66a;
extern s16 g_00a5c66c, g_00a5c670, g_00a5c672, g_00a5c674, g_00a5c678, g_00a5c67a, g_00a5c67c;
extern int g_00a5c7b0;
extern u16 g_00a5c7b4;

extern u8 *g_00a2fa04;
extern int g_00a2fa08, g_00a2fa0c;
extern u8 g_00a2fa10;
extern int *g_004b5c58;
extern int g_00a2fa14, g_00a2fa18, g_00a2fa1c, g_00a2fa20;
extern s16 g_00a2fa24, g_00a2fa26, g_00a2fa28;
extern int g_00a2fa2c, g_00a2fa30, g_00a2fa40, g_00a2fa38;
extern char g_00a2fa3c;
extern int g_00a2fa34, g_00a2fa44, g_00a2fa48, g_00a2fa4c;
extern u8 g_00a2fa50;
extern s16 g_00a2fa52;
extern Item414980 *g_00a2fa54;
extern int g_00a2fa58, g_00a2fa5c, g_00a2fa60;
extern IntPair g_00a2fa68, g_00a2fa6c;
extern s16 g_00a2fa70, g_00a2fa72, g_00a2fa74;
extern int g_00a2fa78;
extern u8 g_00a2fa7c;
extern int g_00a2fa80, g_00a2fa84, g_00a2fa88, g_00a2fa8c, g_00a2fa90;
extern Item414980 *g_00a2fa94;
extern u32 g_00a2fa98;

extern void __fastcall fn_409070(Ent409070 *);
extern s16 __fastcall fn_40cff0(int);
extern s16 __fastcall fn_40d010(int);
extern int __fastcall fn_4104b0(Ent409070 *, int);
extern void __fastcall fn_410940(Ent409070 *, int);
extern void __fastcall fn_4111d0(void *obj, u8 flag, u8 a04, u8 a08, u8 a0c, s16 a10, s16 a14, s16 a18, s16 a1c, u8 a20, u8 a24, u8 a28, u8 a2c, u8 a30, u8 a34, u8 a38, u8 a3c, s16 a40, s16 a44, void *a48);
extern Item414980 *__fastcall fn_414980(u16);
extern int __fastcall fn_41ae40(int);
extern void __fastcall fn_41b960(int, int);
extern void __fastcall fn_41b9e0(void);
extern void __fastcall fn_41ba00(int);
extern void __fastcall fn_41df30(Ent409070 *);
extern void __fastcall fn_422b50(int, int, int, int, u8, u8, u8, void *);
extern void __fastcall fn_422c00(void);
extern void __fastcall fn_422a80(int, int, int);
extern void __fastcall fn_42e740(int, int, int, int);
extern void __fastcall fn_42ef70(void);
extern int __fastcall fn_435950(void);
extern void __fastcall fn_435a90(void *);
extern void __fastcall fn_435de0(void);
extern void __fastcall fn_435860(void);
extern int __fastcall fn_4367c0(int);
extern int __fastcall fn_436820(void);
extern void __fastcall fn_436850(void *obj, int value);
extern int __fastcall fn_436860(int);
extern void __fastcall fn_4368c0(void);
extern int __cdecl fn_43af00(void);
extern void __fastcall fn_43af40(void), __fastcall fn_43af90(void), __fastcall fn_43afb0(void);
extern void __fastcall fn_43afd0(void), __fastcall fn_43aff0(void);
extern void __fastcall fn_4423d0(int, int);
extern void __fastcall fn_4425d0(void *, void *, u32);
extern void __fastcall fn_4441c0(int, int);
extern void __fastcall fn_445db0(u8 *);
extern void __fastcall fn_447870(void);
extern int __fastcall fn_448d60(int, int);
extern void __fastcall fn_449850(void), __fastcall fn_449d10(void), __fastcall fn_449fb0(void);
extern void __fastcall fn_44b240(Ent409070 *), __fastcall fn_44b290(void), __fastcall fn_44bc20(Ent409070 *);
extern void __fastcall fn_44f640(int, int, int), __fastcall fn_44fdf0(void *);
extern int __fastcall fn_4534d0(int, int);
extern void __fastcall fn_454bd0(void *), __fastcall fn_454cf0(int, int), __fastcall fn_456d70(u32 *);
extern void *__fastcall fn_454bf0(void *);
extern int __fastcall fn_457140(int);
extern void tfe_smooth_reset(void);
extern void tfe_smooth_begin_capture(void *panel_base);
extern void tfe_smooth_end_capture(void);
extern void tfe_smooth_record_camera_after(void);
extern void tfe_smooth_world_begin(void);
extern void tfe_smooth_world_end(int world_ok);
extern void tfe_smooth_run_subframes_ex(void *panel_base, unsigned int ot_tail_off);
extern void __fastcall fn_458150(int, u32);
extern void __fastcall fn_458460(int);
extern void *__fastcall fn_458470(void *);
extern int __fastcall fn_458320(int);



int __fastcall t_436a10(void)
{
    int *p;
    int idx, tmp;
    s16 scx, sax, hx, hz; Ent409070 *ent; int frame, cc, cf;

    p = g_004b5c58;
    g_00a2fa2c = 0; g_00a2fa80 = 0;
    g_00a2fa04 = g_004b39d8;
    g_00a2fa0c = -300;
    g_00a2fa48 = 0; g_00a2fa78 = 0; g_00a2fa40 = 0; g_00a2fa34 = 0;
    g_00a2fa44 = 0; g_00a2fa38 = 0; g_00a2fa90 = 0; g_00a2fa60 = 0;
    g_00a2fa30 = 0; g_00a2fa20 = 0; g_00a2fa58 = 0; g_00a2fa18 = 0;
    g_00a2fa08 = 0; g_00a2fa5c = -1; g_00a2fa8c = 0; g_00a2fa84 = 1;
    g_00a2fa52 = 0; g_00a2fa50 = 0; g_00a2fa7c = 0; g_00a2fa24 = 0;
    g_00a2fa28 = 0; g_00a2fa26 = 0; g_00a2fa14 = 0x60; g_00a2fa3c = 4;
    g_00a2fa10 = 0; g_00a2fa4c = 0; g_00a2fa1c = 0;
    p[0] |= 0x60002;
    fn_458460(0);
    fn_422b50(0x140, 0xf0, 0, 0xfa, 0, 0, 0, &g_00a380c0);
    fn_422c00();
    if (*(u8 *)((u8 *)g_004b5c58 + 7)) g_004c64a8 = 0x14;
    g_00a2c16c = fn_458320(0x1f8003fc);
    g_004c6558 = 0x10;
    if (fn_4367c0(0x22)) {
        g_004b5c58[0] &= 0xfff9ffff;
        *(u8 *)((u8 *)g_004b5c58 + 7) = 0;
        fn_458320(g_00a2c16c);
        return 1;
    }
    fn_41b9e0(); fn_41b960(0, 0); fn_41ba00(9);
    *(u8 *)((u8 *)g_004b5c58 + 7) = 0;
    fn_435de0(); g_004c64a8 = 0x13; fn_4423d0((int)g_004b5858, 0x10);
    g_00a5c66a = 0x800; g_00a5c672 = 0x800;
    g_00a5c668 = 0x71; g_00a5c66c = 0; g_00a5c670 = 0x71; g_00a5c674 = 0;
    scx = g_00a2da5c; sax = (s16)(0xfff6 - g_00a2da5e);
    g_00a5c660 = scx;
    g_00a5c662 = 0xaa;
    g_00a5c664 = sax;
    g_00a5c678 = scx;
    g_00a5c67a = 0xaa;
    g_00a5c67c = sax;
    g_00a5c7b4 = 0; g_00a371dc = 3;
    g_00a2fa54 = fn_414980(0);
    g_00a2fa94 = fn_414980(1);
    g_00a2fa34 = g_00a2fa94->f0c;
    g_00a2fa38 = g_00a2fa94->f10;
    g_00a2fa40 = g_00a2fa54->f0c;
    g_00a2fa44 = g_00a2fa54->f10;
    g_00a2fa54->f0e = -60; g_00a2fa94->f0e = -60;
    hx = (s16)((g_00a2fa34 + g_00a2fa40) / 2);
    g_00a2fa70 = hx;
    g_00a2fa72 = (s16)((g_00a2fa54->f0e + g_00a2fa94->f0e) / 2);
    hz = (s16)((g_00a2fa38 + g_00a2fa44) / 2);
    g_00a2fa74 = hz;
    tmp = (g_00a2fa40 - hx) * (g_00a2fa40 - hx)
        + (g_00a2fa44 - hz) * (g_00a2fa44 - hz);
    g_00a2fa52 = fn_41ae40(tmp);
    g_00a2fa10 = (u8)fn_436820();
    g_004c6400.b = g_00a2fa10;
    fn_436860(g_00a2fa10);
    p = g_004b5c58; idx = g_00a2fa10;
    if (!((1u << idx) & p[0x64/4])) {
        if (!((1u << (idx + 0x10)) & p[0x64/4])) {
            g_00a2fa24 = 0x680; g_00a2fa28 = 0xe80; g_00a371d6 = 3;
            g_00a2fa54->f20 = 0x808080; g_00a2fa94->f20 = 0x808080;
            g_00a2fa54->f2c |= 1; g_00a2fa94->f2c |= 1;
            g_00a2fa94->f0e = (s16)(g_00a2fa94->f0e - 90);
            goto common;
        }
    }
    if ((1u << idx) & p[0x64/4]) {
        g_00a2fa24 = 0x680; g_00a2fa28 = 0xe80; g_00a371d6 = 3;
        g_00a2fa94->f0e = (s16)(g_00a2fa94->f0e - 3000);
        g_00a2fa54->f20 = 0x808080; g_00a2fa54->f2c |= 1; g_00a2fa94->f2c &= 0xfe;
    } else if (p[0x64/4] & (1u << (idx + 0x10))) {
        g_00a2fa24 = 0xe80; g_00a2fa28 = 0x680; g_00a371d6 = 0;
        g_00a2fa54->f0e = (s16)(g_00a2fa54->f0e - 3000);
        g_00a2fa94->f20 = 0x808080; g_00a2fa54->f2c &= 0xfe; g_00a2fa94->f2c |= 1;
    }
common:
    g_00a2fa48 = g_00a2fa54->f0e;
    g_00a2fa78 = g_00a2fa94->f0e;
    g_00a5c66a = 0x8c8; g_00a5c672 = 0x8c8;
    g_00a2fa68.w.lo = g_00a5c660;
    g_00a5c67c = (s16)(g_00a5c67c - 20); g_00a5c664 = (s16)(g_00a5c664 - 20);
    g_00a2fa68.w.hi = g_00a5c662;
    g_00a5c668 = 0x71; g_00a5c66c = 0; g_00a5c670 = 0x71; g_00a5c674 = 0;
    g_00a2fa6c.w.lo = (s16)(*(int *)&g_00a5c664 - 100); g_00a2fa18 = g_004c6538 + 0x7d0;
    p = g_004b5c58;
    p[0] |= 0x100000;
    g_00a371e0 = 0; g_00a2fa98 = g_00a2fac0[0];
    if (g_00a2fa98) {
        fn_436850((void *)g_00a2fac0[0], g_00a2fa04[g_00a2fa2c * 2] + 0x28);
        g_00a2fa2c++;
    }
    tfe_smooth_reset();
    while (1) {
    frame = 2;
    if (fn_435950()) {
        tfe_smooth_reset();
        fn_458150(0, 0xffffff); g_004c6418 = 0; fn_435860(); fn_422c00();
        p = g_004b5c58; p[0] &= 0xfff9ffff;
        fn_422a80(0x140, 0xf0, 0xfa); fn_454bd0((u8 *)&g_00a4a058 + 0x5c);
        if (g_00a2fa10 == 0xff) { fn_458320(g_00a2c16c); return -1; }
        if (g_004c63fc) { fn_458320(g_00a2c16c); return -1; }
        g_00a371d4 = g_00a2fa10; fn_458320(g_00a2c16c);
        return g_00a2fa10;
    }
    if (g_00a2fa60 == 2 || g_00a2fa60 == 3) {
        if (g_00a2fa60 == 2) {
        g_00a2fa2c = 0; g_00a2fa04 = g_004b39f8;
        fn_436850((void *)g_00a2fa98, 0x39); g_00a2fa60 = 3;
        }
        if (g_00a2fa60 == 3 && (((GameObj *)g_00a2fa98)->flags & 0x10)) {
            fn_436850((void *)g_00a2fa98, 0x34);
            g_00a2fa60 = 4; g_00a2fa80 = g_004c6538;
        }
    }
    if (g_00a2fa60 == 1) {
        g_00a2fa60 = 0;
        fn_436850((void *)g_00a2fa98, g_00a2fa04[g_00a2fa2c * 2 + 1] + 0x28);
        g_00a2fa2c = 0; g_00a2fa04 = g_004b39f8;
    }
    if (g_00a2fa60 == 10) {
        g_00a2fa60 = 0;
        fn_436850((void *)g_00a2fa98, g_00a2fa04[g_00a2fa2c * 2 + 1] + 0x28);
        g_00a2fa2c = 0; g_00a2fa04 = g_004b39e8;
    }
    if (g_00a2fa04 != g_004b39d8) {
        ((GameObj *)g_00a2fa98)->f200 += (0x428900 - ((GameObj *)g_00a2fa98)->f200) / 2;
        ((GameObj *)g_00a2fa98)->f208 += (0x6b5c60 - ((GameObj *)g_00a2fa98)->f208) / 2;
    }
    ent = (Ent409070 *)g_00a2fac0[0]; g_00a2fa98 = (u32)ent;
    if (ent && g_00a2fa04[g_00a2fa2c * 2] != 0x63 && (ent->flags & 0x10)) {
        fn_436850((void *)g_00a2fa98, g_00a2fa04[g_00a2fa2c * 2] + 0x28);
        g_00a2fa2c++;
        if (g_00a2fa2c == 4 && g_00a2fa04 == g_004b39d8)
            g_00a2fa90 = g_004c6538;
    }
    if (g_00a2fa04[g_00a2fa2c * 2] == 0x63) {
        if (g_00a2fa04 == g_004b39d8) { g_00a2fa04 = g_004b39e8; g_00a2fa2c = 0; }
        else g_00a2fa2c--;
    }
    if (g_00a2fa90) {
        g_00a2fa0c = (g_004c6538 - g_00a2fa90) / 2 - 300;
        if (g_00a2fa0c > 0) {
            g_00a5c7b4 |= 0x20; g_00a5c7b0 = g_004c6538;
            fn_42e740(g_00a37cd8[0], 0x2666, frame, 0);
            g_00a2fa0c = 0; g_00a2fa90 = 0;
        }
    }
    g_00a2fa54->f0c = (s16)(fn_40cff0(g_004c6538 * 16) / 0x400 + g_00a2fa40);
    g_00a2fa54->f0e = (s16)(fn_40d010(g_004c6538 * 16) / 0x400 + g_00a2fa48 + g_00a2fa0c);
    g_00a2fa54->f10 = g_00a2fa44;
    g_00a2fa94->f0c = (s16)(fn_40cff0((g_004c6538 + 0x400) * 16) / 0x400 + g_00a2fa34);
    g_00a2fa94->f0e = (s16)(fn_40d010((g_004c6538 + 0x400) * 16) / 0x400 + g_00a2fa78 + g_00a2fa0c);
    g_00a2fa94->f10 = g_00a2fa38;
    g_00a2fa54->f16 = 0x4000; g_00a2fa94->f16 = 0x4000;
    g_00a2fa14 += g_00a2fa3c;
    if (g_00a2fa14 == 0x78) g_00a2fa3c = -4;
    if (g_00a2fa14 == 0x40) g_00a2fa3c = 4;
    if (!g_00a2fa7c) {
        g_00a2fa40 = g_00a2fa70 - ((fn_40cff0(g_00a2fa24 * 16) * g_00a2fa52) >> 14);
        g_00a2fa44 = ((fn_40d010(g_00a2fa24 * 16) * g_00a2fa52) >> 14) + g_00a2fa74;
        g_00a2fa34 = g_00a2fa70 - ((fn_40cff0(g_00a2fa28 * 16) * g_00a2fa52) >> 14);
        g_00a2fa38 = ((fn_40d010(g_00a2fa28 * 16) * g_00a2fa52) >> 14) + g_00a2fa74;
    }
    if (g_004b5c58[0] & 0x300000) { g_00a2fa94->f20 = 0x404040; g_00a2fa54->f20 = 0x404040; }
    else {
        cc = g_00a2fa14;
        if (g_00a371d6 == 3) {
            g_00a2fa54->f20 = ((cc | 0x4000) << 8) | cc;
            g_00a2fa94->f20 = 0x404040;
        } else {
            g_00a2fa94->f20 = ((cc | 0x4000) << 8) | cc;
            g_00a2fa54->f20 = 0x404040;
        }
    }
    g_004c64c0 = fn_448d60(0, 0);
    if ((g_004c64c0 & 1) && (g_004c64c0 & 8)) {
        if (g_004c64c8 == 0) g_004c64c8 = g_004c6538;
        if (g_004c6538 - g_004c64c8 > 0x7d0) {
            p = g_004b5c58;
            if (!(p[0] & 0x200000)) {
                p[0] |= 0x200000; g_00a371e0 = 0x1e; g_00a2fa10 = 0xff;
            }
        }
    } else g_004c64c8 = 0;
    g_00a371a0 = (g_00a371a0 - 1) & 1;
    {
        u32 base = (u32)&g_00a380c0;
        if (g_00a3719c == base) base = (u32)&g_00a4a058;
        g_00a3719c = base;
        fn_445db0((u8 *)base);
    }
    tfe_smooth_begin_capture((void *)g_00a3719c);
    fn_454cf0((int)((u8 *)g_00a3719c + 0x70), 0x845);
    g_00a2fa98 = g_00a2fac0[0];
    if (g_00a2fac0[0]) {
        fn_409070((Ent409070 *)g_00a2fa98);
        g_00a2fa88 = fn_4104b0((Ent409070 *)g_00a2fa98, 0);
        fn_44b240((Ent409070 *)g_00a2fa98);
        fn_410940((Ent409070 *)g_00a2fa98, g_00a2fa88);
        fn_41df30((Ent409070 *)g_00a2fa98);
        fn_44bc20((Ent409070 *)g_00a2fa98);
    }
    fn_44fdf0(&g_00a5c660);
    tfe_smooth_record_camera_after();
    fn_435a90((void *)g_00a3719c);
    tfe_smooth_world_begin();
    if (fn_43af00()) { fn_43af40(); fn_43af90(); fn_43afb0(); fn_43afd0(); fn_43aff0(); tfe_smooth_world_end(1); } else { tfe_smooth_world_end(0); }
    fn_447870(); fn_44b290(); fn_449850(); fn_449d10(); fn_449fb0();
    if (g_004c64a8 >= 0x2a && g_004c64a8 <= 0x39) {
        g_004b58d6 = g_004c6400.b;
        fn_4425d0((void *)g_00a3719c, (void *)g_004b58c8, (u32)frame);
        if (g_00a2d7e4 < 0x310) {
            fn_4111d0((void *)g_00a2d7cc, 1, 0, 0, 0, 0x102, 0x14, 0x278, 0xb9, 0x4c, 0x8f, 0x57, 0x8f, 0x4c, 0x9b, 0x57, 0x9b, g_00a365dc - 1, g_00a365ee, (void *)g_00a2d7d4);
            g_00a2d7cc++;
            g_00a2d7e4++;
        }
        if (g_00a2d7e4 < 0x310) {
            fn_4111d0((void *)g_00a2d7cc, 1, 0, 0, 0, 0x102, 0x14, 0x278, 0xb9, 0x4c, 0x8f, 0x57, 0x8f, 0x4c, 0x9b, 0x57, 0x9b, g_00a365dc - 1, g_00a365ee, (void *)g_00a2d7d4);
            g_00a2d7cc++;
            g_00a2d7e4++;
        }
        fn_4441c0((int)g_00a3719c, g_004c64c0); g_004c64a4 = 0;
    } else fn_4441c0((int)g_00a3719c, 0);
    fn_4368c0(); fn_42ef70();
    p = g_004b5c58;
    if (!(p[0] & 0x300000) && g_00a2fa04 != g_004b39d8 && !g_00a2fa50) {
        if (!g_00a2fa7c) {
            cf = g_004c64c0;
            if ((cf & 8) && !(cf & 1)) {
                g_00a2fa60 = 1;
                fn_42e740(g_00a37cdc[0], 0x2666, frame, 0);
                g_00a2fa50 = 0x0a; g_00a2fa7c = 1; g_00a2fa26 = 0;
            } else if (cf & 0x4000) {
                g_00a2fa60 = 1;
                fn_42e740(g_00a37cdc[0], 0x2666, frame, 0);
                g_00a2fa50 = 0x0a; g_00a2fa7c = 1; g_00a2fa26 = 0;
            } else if (!(p[0x64/4] & (1u << g_00a2fa10)) &&
                       !(p[0x64/4] & (1u << (g_00a2fa10 + 0x10)))) {
                if (cf & 0x80) {
                    if (g_00a371d6 == 0) {
                        fn_42e740(g_00a37cda[0], 0x2666, frame, 0);
                        g_00a371d6 = 3; g_00a2fa50 = 1;
                    } else {
                        fn_42e740(g_00a37cda[0], 0x2666, frame, 0);
                        g_00a371d6 = 0; g_00a2fa50 = 2;
                    }
                } else if (cf & 0x20) {
                    if (g_00a371d6 == 0) {
                        fn_42e740(g_00a37cda[0], 0x2666, frame, 0);
                        g_00a371d6 = 3; g_00a2fa50 = 3;
                    } else {
                        fn_42e740(g_00a37cda[0], 0x2666, frame, 0);
                        g_00a371d6 = 0; g_00a2fa50 = 4;
                    }
                }
            }
        } else {
            cf = g_004c64c0;
            if (((cf & 8) && !(cf & 1)) || (cf & 0x4000)) {
                g_00a2fa60 = 2; g_004c64a8 = 0; g_00a2fa50 = 0x1e; g_00a2fa26 = 0xfa0;
            } else if (cf & 0x1000) {
                g_00a2fa60 = 10; g_00a2fa7c = 0; g_00a2fa50 = 0x14; g_00a2fa26 = 0xfa0;
                fn_42e740(g_00a37cdc[0], 0x2666, frame, 0); g_004c64a8 = 0x13;
            }
        }
    }
    switch (g_00a2fa50 - 1) {
    case 0:
        g_00a2fa24 += 0x80;
        g_00a2fa28 += 0x80;
        if (g_00a2fa24 >= 0x1000) g_00a2fa24 -= 0x1000;
        if (g_00a2fa28 >= 0x1000) g_00a2fa28 -= 0x1000;
        goto tailA;
    case 1:
        g_00a2fa24 += 0x80;
        g_00a2fa28 += 0x80;
        if (g_00a2fa24 >= 0x1000) g_00a2fa24 -= 0x1000;
        if (g_00a2fa28 >= 0x1000) g_00a2fa28 -= 0x1000;
        g_00a2fa48 -= 6; g_00a2fa78 += 6;
        if (g_00a2fa28 == 0x680) {
            g_00a2fa28 = 0x680; g_00a2fa24 = 0xe80; g_00a2fa48 = -150; g_00a2fa78 = -60;
            g_00a2fa50 = 0;
            fn_42e740(g_00a37ce4[0], 0x2666, frame, 0);
        }
        break;
    case 2:
        g_00a2fa24 -= 0x80;
        g_00a2fa28 -= 0x80;
        if (g_00a2fa24 < 0) g_00a2fa24 += 0x1000;
        if (g_00a2fa28 < 0) g_00a2fa28 += 0x1000;
    tailA:
        g_00a2fa48 += 6; g_00a2fa78 -= 6;
        if (g_00a2fa24 == 0x680) {
            g_00a2fa24 = 0x680; g_00a2fa28 = 0xe80; g_00a2fa48 = -60;
            g_00a2fa78 = -150; g_00a2fa50 = 0;
            fn_42e740(g_00a37ce2[0], 0x2666, frame, 0);
        }
        break;
    case 3:
        g_00a2fa24 -= 0x80;
        g_00a2fa28 -= 0x80;
        if (g_00a2fa24 < 0) g_00a2fa24 += 0x1000;
        if (g_00a2fa28 < 0) g_00a2fa28 += 0x1000;
        g_00a2fa48 -= 6; g_00a2fa78 += 6;
        if (g_00a2fa28 == 0x680) {
            fn_42e740(g_00a37ce4[0], 0x2666, frame, 0);
            g_00a2fa28 = 0x680; g_00a2fa24 = 0xe80; g_00a2fa48 = -150;
            g_00a2fa78 = -60; g_00a2fa50 = 0;
        }
        break;
    case 9:
        if (g_00a2fa26 == 0xfa0) {
            g_00a2fa50 = 0; g_00a2fa26 = 0;
            g_00a5c678 = (s16)(g_00a2fa68.i + ((fn_40d010(g_00a2fa26 * 16) * 30) >> 14));
            g_00a5c67c = (s16)(g_00a2fa6c.i + ((fn_40cff0(g_00a2fa26 * 16) * 100) >> 14));
            g_00a5c660 = (s16)(g_00a2fa68.i + ((fn_40d010(g_00a2fa26 * 16) * 30) >> 14));
            g_00a5c664 = (s16)(g_00a2fa6c.i + ((fn_40cff0(g_00a2fa26 * 16) * 100) >> 14));
            fn_42e740(g_00a37cde[0], 0x2666, frame, 0);
            fn_42e740(g_00a37ce6[0], 0x2666, frame, 0);
            g_004c64a8 = g_004c6400.b ? (unsigned char)g_004c6400.i + 0x2a : g_00a2fa10 + 0x2a;
        } else {
            g_00a5c678 = (s16)((fn_40d010(g_00a2fa26 * 16) * 30 >> 14) + g_00a2fa68.i);
            g_00a5c67c = (s16)((fn_40cff0(g_00a2fa26 * 16) * 100 >> 14) + g_00a2fa6c.i);
            g_00a5c660 = (s16)((fn_40d010(g_00a2fa26 * 16) * 30 >> 14) + g_00a2fa68.i);
            g_00a5c664 = (s16)((fn_40cff0(g_00a2fa26 * 16) * 100 >> 14) + g_00a2fa6c.i);
            g_00a2fa26 = (s16)(g_00a2fa26 + 0xc8);
            g_00a5c672 = (s16)(g_00a5c672 - 20); g_00a5c66a = (s16)(g_00a5c66a - 20);
            g_00a2fa40 -= 2; g_00a2fa34 -= 2;
        }
        break;
    case 19:
        if (g_00a2fa26 == 0) {
            g_00a2fa50 = 0; g_00a2fa26 = 0;
            g_00a5c678 = (s16)(g_00a2fa68.i + ((fn_40d010(g_00a2fa26 * 16) * 30) >> 14));
            g_00a5c67c = (s16)(g_00a2fa6c.i + ((fn_40cff0(g_00a2fa26 * 16) * 100) >> 14));
            g_00a5c660 = (s16)(g_00a2fa68.i + ((fn_40d010(g_00a2fa26 * 16) * 30) >> 14));
            g_00a5c664 = (s16)(g_00a2fa6c.i + ((fn_40cff0(g_00a2fa26 * 16) * 100) >> 14));
        } else {
            g_00a5c678 = (s16)(((fn_40d010(g_00a2fa26 * 16) * 30) >> 14) + g_00a2fa68.i);
            g_00a5c67c = (s16)(((fn_40cff0(g_00a2fa26 * 16) * 100) >> 14) + g_00a2fa6c.i);
            g_00a5c660 = (s16)(((fn_40d010(g_00a2fa26 * 16) * 30) >> 14) + g_00a2fa68.i);
            g_00a5c664 = (s16)(((fn_40cff0(g_00a2fa26 * 16) * 100) >> 14) + g_00a2fa6c.i);
            g_00a2fa26 = (s16)(g_00a2fa26 - 0xc8);
            g_00a5c672 = (s16)(g_00a5c672 + 20); g_00a5c66a = (s16)(g_00a5c66a + 20);
            g_00a2fa40 += 2; g_00a2fa34 += 2;
        }
        break;
    case 29:
        if (g_00a2fa26 == 0x7d0) g_00a2fa50 = 0x28;
        else {
            g_00a2fa26 = (s16)(g_00a2fa26 - 0xc8);
            g_00a5c67c = (s16)(g_00a5c67c - 5); g_00a5c664 = (s16)(g_00a5c664 - 5);
            g_00a5c672 = (s16)(g_00a5c672 + 20); g_00a5c66a = (s16)(g_00a5c66a + 20);
            if (g_00a371d6 == 3) {
                g_00a2fa40 += 4; g_00a2fa54->f16 = 0x800; g_00a2fa34 -= 0xc8;
            } else {
                g_00a2fa40 -= 0xc8; g_00a2fa34 += 4; g_00a2fa94->f16 = 0x800;
            }
        }
        break;
    case 39:
        if (g_004c6538 - g_00a2fa80 > 0x640 && g_00a2fa60 == 4) {
            fn_42e740(g_00a37cea[0], 0x2666, frame, 0);
            fn_42e740(g_00a37ce0[0], 0x2666, frame, 0);
            g_00a2fa50 = 0x29; g_00a2fa4c = 2; g_00a2fa1c = 0;
        }
        break;
    case 40:
        g_00a5c67c = (s16)(g_00a5c67c + g_00a2fa4c);
        if (g_00a2fa4c < 0x96) g_00a2fa4c += 8;
        else if (++g_00a2fa1c == 0x3b) {
            p = g_004b5c58; p[0] |= 0x200000; g_00a371e0 = 0x1e;
        }
        break;
    default: break;
    }
    tfe_smooth_end_capture();
    fn_457140(0); fn_458470((void *)frame);
    if (g_00a5c7b4 & 0x20)
        g_00a5c668 = (s16)(g_00a5c668 + fn_4534d0((int)&g_00a5c660, 8));
    fn_44f640(0, g_004b5c58[0] & 8, 0);
    tfe_smooth_run_subframes_ex((void *)g_00a3719c, 0x206cu);
    }
}
