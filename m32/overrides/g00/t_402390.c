/* m32/overrides/g00/t_402390.c — Fix fn_41b2c0 prototype void -> int (matches src/g11/t_41b2c0.c: unsigned char __fastcall t_41b2c0(int)). */
/*
 * probes/r_402390/cand.c -- reconstruction of 0x00402390
 *
 * PORT NOTES:
 * - Target: PC.EXE VA 0x00402390..0x00402517 (392 B code, 400 B span)
 * - TU 0 (GAME), __fastcall void, 0 args, FPO frame 0x8, pushes ebx.
 * - fn_458320/fn_458340 are void/no-arg; fn_408e40(ecx=sum, edx=diff).
 * - hasCard lives in bl (0x0f init), incremented on card match.
 */

#include <stddef.h>
#include <stdlib.h>

typedef struct R454b40 {
    unsigned short f0;
    unsigned short f2;
    unsigned short f4;
    unsigned short f6;
    unsigned short f8;
    unsigned short fa;
    unsigned short fc;
    unsigned short fe;
    unsigned char  f10;
    unsigned char  f11;
} R454b40;

typedef struct PrimRect {
    unsigned short x0;
    unsigned short y0;
    unsigned short w0;
    unsigned short h0;
    unsigned short pad08;
    unsigned short pad0A;
    unsigned short x1;
    unsigned short y1;
    unsigned short w1;
    unsigned short h1;
    unsigned short field14;
    unsigned char  field16;
    unsigned char  field17;
    unsigned char  field18;
    unsigned char  field19;
    unsigned char  field1A;
    unsigned char  field1B;
} PrimRect;

typedef struct Obj454BF0 {
    unsigned char data[0x18];
    unsigned char b18;
    unsigned char b19;
    unsigned char b1a;
    unsigned char b1b;
    unsigned char rest[0x40];
} Obj454BF0;

typedef struct CardState {
    unsigned char pad00[4];
    signed char cardX;
    signed char cardY;
    unsigned char pad06[0x5a];
    unsigned char cardWarnDone;
    unsigned char cardWarnSeen;
} CardState;

extern unsigned char g_00a706a0[];
extern unsigned char g_00a70660[];
extern CardState *g_004b5c58;
extern char g_004ad0e8[];
extern char g_004ad0d4[];
extern int g_00545878;
extern int g_0054585c;

extern int __fastcall fn_458320(int arg);
extern void __fastcall fn_458460(int value);
extern void __fastcall fn_401500(void);
extern void __fastcall fn_401540(void);
extern void __fastcall fn_401620(void);
extern void __fastcall fn_401650(const char *name, int count, short flag);
extern unsigned char __fastcall fn_401fb0(void);
extern void __fastcall fn_4026a0(void);
extern void __fastcall fn_408e40(int a, int b);
extern void __fastcall fn_41af90(void);
extern void __fastcall fn_41b0e0(void);
extern char __fastcall fn_41b210(int arg);
extern char __fastcall fn_41b250(int arg0, const char *name);
extern char __fastcall fn_41b2c0(int);
extern R454b40 *__fastcall fn_454b40(R454b40 *self, unsigned short a1, unsigned short a2, unsigned int a3, unsigned int a4);
extern PrimRect *__fastcall fn_454b80(PrimRect *p, unsigned short x, unsigned short y, int w, int h);
extern void __fastcall fn_454bd0(R454b40 *p);
extern Obj454BF0 *__fastcall fn_454bf0(Obj454BF0 *src);
extern void __fastcall fn_457140(int arg);
extern int __fastcall fn_458310(void *r, int a2, int a3, int a4);
extern int __fastcall fn_458340(void);
extern void *__fastcall fn_458470(void *p);

void __fastcall t_402390(void)
{
    char hasCard;

    hasCard = 0x0f;
    ((int (__fastcall *)(void))fn_458320)();
    fn_458320(0);
    fn_458320(0);
    fn_458460(0);
    ((int (__fastcall *)(void))fn_458320)();
    fn_401500();
    fn_41af90();
    fn_401620();

    {
        int a;
        int b;
        int v;
        a = g_00545878;
        b = g_0054585c;
        v = 0x801ffd00 - a;
        v = v - b;
        fn_408e40(b + a, v);
    }

    fn_454b80((PrimRect *)g_00a706a0, 0, 0, 0x400, 0x200);
    fn_454bf0((Obj454BF0 *)g_00a706a0);

    {
        unsigned short r[4];
        r[0] = 0;
        r[1] = 0;
        r[2] = 0x400;
        r[3] = 0x200;
        ((int (__fastcall *)(void *, unsigned char, int, int))fn_458310)(r, 0, 0, 0);
    }

    fn_457140(0);
    fn_458320(1);

    fn_454b40((R454b40 *)g_00a70660, 0, 0, 0x280, 0x100);

    {
        CardState *st;
        st = g_004b5c58;
        ((R454b40 *)g_00a70660)->f8 = (unsigned short)(signed short)st->cardX;
        ((R454b40 *)g_00a70660)->fa = (unsigned short)(signed short)st->cardY;
        ((R454b40 *)g_00a70660)->fe = 0x00ff;
    }

    fn_454bd0((R454b40 *)g_00a70660);
    fn_458470((void *)2);

    {
        char v;
        v = fn_41b210(0);
        if (v == 1 || v == 4) {
            hasCard = fn_41b2c0(0);
            if (fn_41b250(0, g_004ad0e8) != 0) {
                hasCard++;
            }
        }
    }

    if (hasCard == 0) {
        fn_401650(g_004ad0d4, 0x384, 1);
    }

    {
        unsigned char v;
        v = fn_401fb0();
        g_004b5c58->cardWarnSeen = v;
    }
    fn_401540();
    fn_4026a0();
    fn_41b0e0();
    fn_458460(1);
    fn_458320(3);
    ((int (__fastcall *)(void))fn_458320)();
    fn_458340();
    g_004b5c58->cardWarnDone = 1;
}
