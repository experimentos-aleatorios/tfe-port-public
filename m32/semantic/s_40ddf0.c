/* Imported semantic C from tfe-decomp-work/probes/screen_40ddf0/BEST_DRAFT.c */
#include <stddef.h>
#include <stdlib.h>

/*
 * PORT NOTES
 * ----------
 * Readable C reconstruction of 0x0040ddf0 (TU 0, GAME).
 *
 * The routine is a two-stage event dispatcher for a player entity.  A first
 * event record (id in out0, value in out1) is fetched from the entity's slot
 * area; the id selects one of two large switch tables.  The id-0 pass performs
 * the animation/state transitions, the second pass performs the action
 * handlers.  Fetching the next record continues until the provider returns 0.
 *
 * The local frame is kept as one aggregate so the original stack slots
 * (two words of output, the saved threshold, the saved slot pointer, three
 * small vectors, two scratch vectors and two 16-byte work buffers) retain
 * their exact relative order.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short i16;
typedef int i32;

typedef struct AnimInfo {
    u32 field0;
    u32 field4;
    u8 pad08[0x1c];
} AnimInfo;

typedef struct Link {
    struct Link *next;
    struct Link *prev;
    u8 pad08[0x3e];
    u8 field46;
} Link;

typedef struct Vec3I {
    int x;
    int y;
    int z;
} Vec3I;

typedef struct Vec3s {
    i16 x;
    i16 y;
    i16 z;
    i16 w;
} Vec3s;

typedef union Int16View {
    int w[4];
    i16 s[8];
} Int16View;

typedef struct Locals {
    i16 outLimit;
    i16 out0;
    i16 out1;
    i16 pad06;
    i16 *idxPtr;
    int param;
    Vec3s objPos;
    Vec3s vec18;
    Vec3s vec20;
    i16 v28;
    i16 v2A;
    int v2C;
    Int16View out30;
    Int16View buf40;
    Int16View buf50;
} Locals;

typedef struct SlotArea {
    i16 idx290[2];
    u32 flags294[3];
    i16 f2A0;
    i16 f2A2;
    i16 f2A4;
    i16 f2A6;
    i16 f2A8;
    u8 pad2AA[0x0c];
    i16 f2B6;
    i16 f2B8;
    i16 f2BA;
    i16 f2BC;
    i16 f2BE;
    i16 f2C0;
    u8 pad2C2[0x18];
    i16 f2DA;
    u8 pad2DC[0x10];
    u8 f2EC;
    u8 pad2ED[4];
    u8 f2F1;
    u8 f2F2;
    u8 f2F3;
    u8 f2F4;
    u8 pad2F5[3];
    u8 f2F8;
    u8 pad2F9[7];
    u8 f300;
    u8 f301;
    u8 pad302[3];
    u8 f305;
    u8 pad306[4];
    u8 f30A;
    u8 pad30B;
    u8 f30C;
    u8 f30D;
    u8 pad30E[0x16];
    int f324[2];
    int f32C[2];
    int f334[2];
} SlotArea;

typedef struct Entity {
    u8 pad00[0x24];
    void *ctx24[2];
    u8 pad2C[4];
    void *ptr30[0x30];
    u16 flagsF0[0x7c];
    int f1E8;
    int f1EC;
    int pad1F0[2];
    int f1F8;
    int f1FC;
    int f200;
    int f204;
    int f208;
    u8 pad20C[0x0c];
    i16 f218;
    i16 f21A;
    i16 f21C;
    i16 f21E;
    i16 f220;
    i16 f222;
    i16 f224;
    u8 pad226[2];
    i16 f228;
    i16 f22A;
    i16 f22C;
    i16 f22E;
    u8 pad230[0x18];
    u32 flags248;
    u32 flags24C;
    int pad250;
    int f254;
    int f258;
    u8 pad25C[0x34];
    SlotArea area;
} Entity;

extern unsigned int *g_004b5c58;
extern int g_004c651c;
extern int g_004c6538;
extern Entity *g_004c6560;
extern Entity *g_00a2d660[];
extern AnimInfo *g_00a2fa00;
extern i16 g_00a371e0;
extern i16 g_00a37c40;
extern i16 g_00a68fc2;
extern u8 g_00a366d4;

extern int __fastcall fn_40d7e0(void *ctx, i16 *idx, i16 threshold,
                                i16 *outLimit, i16 *out0, i16 *out1);
extern void __fastcall fn_40c380(void *self, void *arg, int *out);
extern void __fastcall fn_40c3f0(void *self, Vec3I *vec);
extern void __fastcall fn_40c460(void *ent, void *out);
extern void __fastcall fn_40cee0(void *self, int enabled, int entity, int frame);
extern void __fastcall fn_40cf80(void *self, int idx);
extern void __fastcall fn_40cfb0(void *self, int idx);
extern void __fastcall fn_40d0d0(void *self, int value);
extern void __fastcall fn_40d350(Entity *self, int value, int a, int b);
extern void __fastcall fn_40dcf0(Entity *obj, u16 value, u8 extra);
extern void __fastcall fn_410b30(void *self);
extern int __fastcall fn_418d80(void);
extern i16 __fastcall fn_41ad00(void *owner);
extern void __fastcall fn_41ae10(void *self);
extern int __fastcall fn_4201c0(int x);
extern void *__fastcall fn_424b60(void *obj, int type, int a, int b);
extern void __fastcall fn_42b890(void *self);
extern void __fastcall fn_42e740(int slot, int a, int b, int c);
extern int __fastcall fn_430790(void *obj, void *self, int a, int b, void *out);
extern void __fastcall fn_431b10(void *self, int edx);
extern void __fastcall fn_431fc0(void *self, int edx);
extern void __fastcall fn_441290(void *obj, int idx);
extern int __fastcall fn_4412f0(void *obj, int x, int y, void *p);
extern void *__fastcall fn_445950(u16 key);
extern int __fastcall fn_448a30(int index);
extern void __fastcall fn_44bda0(void *obj);
extern void __fastcall fn_44bde0(void *obj);
extern void __fastcall fn_44d2b0(void *obj);
extern void __fastcall fn_4543b0(void *obj);
extern void __fastcall fn_4543e0(void *self);

void __fastcall t_40ddf0(Entity *self, int param, int idx)
{
    Locals l;
    int zero = 0;

    l.param = param;
    l.idxPtr = &self->area.idx290[idx];
    while (fn_40d7e0(self->ctx24[idx], l.idxPtr, (i16)l.param,
                     &l.outLimit, &l.out0, &l.out1)) {
            int c200 = 200;

            if (idx == zero) {
                switch (l.out0) {
                case 0:
                case 102:
                    if (self->area.f30D != zero)
                        break;
                    if ((i16)l.out0 == 0)
                        self->area.f2F1 = (u8)zero;
                    fn_40d0d0(self->ctx24[0], (int)l.outLimit);
                    fn_40d350(self, (int)l.outLimit, 0x1f00, zero);
                    {
                        int old = self->f1E8;

                        self->f1E8 = *((int *)self->ptr30 + (u8)l.out1);
                        self->area.f2F8 = (u8)l.out1;
                        self->f1EC = old;
                        if (self->flags248 & 1u) {
                            if (self->area.f305 == 1 || self->area.f305 == 5)
                                break;
                        }
                        if (self->f1E8 == zero)
                            break;
                        fn_40c380(self, (void *)self->f1E8, l.buf40.w);
                        fn_40c3f0(self, (Vec3I *)l.buf40.w);
                        self->f220 = l.buf40.s[0];
                        self->f224 = l.buf40.s[4];
                    }
                    break;
                case 3:
                    {
                        void *found = fn_445950((u16)self->area.f2BC);
                        fn_40c380(self, (void *)self->f1E8, l.buf50.w);
                        if (found != NULL)
                            *(u8 *)((char *)found + 0x7b) |= 0x10;
                        if (self->flags248 & 0x1000000u) {
                            self->flags248 &= 0xfeffffffu;
                            self->area.f2EC = (u8)zero;
                            l.vec20.z = (i16)((l.buf50.w[1] >> 4) +
                                              self->area.f2B6 +
                                              self->area.f2B8);
                            self->area.f2A8 = l.vec20.z;
                            self->area.f2A6 = l.vec20.z;
                            self->area.f2B6 += self->area.f2B8;
                            self->area.f2B8 = (i16)zero;
                        } else {
                            l.vec20.z = (i16)((-self->f204) >> 4);
                            self->area.f2A8 = l.vec20.z;
                            self->area.f2A6 = l.vec20.z;
                        }
                        self->f220 = (i16)zero;
                        self->f204 = -((int)self->area.f2A6) << 4;
                        {
                        u8 ec = self->area.f2EC;
                        self->f218 = (i16)zero;
                        self->f224 = (i16)zero;
                        self->f21C = (i16)zero;
                        self->f222 = (i16)zero;
                        self->f21A = (i16)zero;
                        self->area.f2DA = l.outLimit;
                        if (ec == zero)
                            self->area.f2BA = (i16)(self->area.f2A6 -
                                                   (l.buf50.w[1] >> 4));
                        }
                        if (self->area.f2C0 == c200)
                            self->area.f2A0 = l.out1;
                        else
                            self->area.f2A0 = (i16)((int)l.out1 * 66 / 100);
                        if (self->area.flags294[0] & 0x800u) {
                            self->area.flags294[0] =
                                (self->area.flags294[0] & 0xfffff7ffu) |
                                0x1000u;
                        }
                        if (self->flags248 & 1u)
                            g_00a366d4 = (u8)zero;
                    }
                    break;
                case 4:
                    if (self->area.f2C0 == c200)
                        self->area.f2A2 = l.out1;
                    else
                        self->area.f2A2 = (i16)((int)l.out1 * 66 / 100);
                    break;
                case 5:
                    if (self->area.f2C0 == c200)
                        self->area.f2A4 = l.out1;
                    else
                        self->area.f2A4 = (i16)((int)l.out1 * 66 / 100);
                    break;
                case 6:
                    if (self->area.f2EC != zero)
                        break;
                    if (!(self->flags248 & 0x20u)) {
                        int anim = (int)self->area.f2BC;
                        u32 m = g_00a2fa00[anim].field4 & 0xc00000u;
                        int r;

                        if (m != 0x400000u && m != 0x800000u)
                            self->flags248 &= 0xfffff7ffu;
                        self->flags248 |= 0x400u;
                        r = fn_4412f0(NULL, self->f200 >> 8,
                                      self->f208 >> 8, l.out30.w);
                        if (r != 0) {
                            fn_441290(self, (int)l.out30.s[2]);
                            if (l.out30.w[0] & 0x1000) {
                                i16 c = l.out30.s[5];
                                int d = (int)self->area.f2B8 - (int)c +
                                        (int)self->area.f2B6;
                                if (abs(d) <= 0x30) {
                                    self->flags248 |= 0x10000u;
                                    self->area.f2B6 = c;
                                    self->area.f2B8 = (i16)zero;
                                    goto store_pos;
                                }
                            }
                            if (l.out30.w[0] & 0x4000) {
                                i16 c = l.out30.s[4];
                                int d = (int)self->area.f2B8 - (int)c +
                                        (int)self->area.f2B6;
                                if (abs(d) <= 0x30) {
                                    self->flags248 &= 0xfffeffffu;
                                    self->area.f2B6 = c;
                                    self->area.f2B8 = (i16)zero;
                                    goto store_pos;
                                }
                            }
                        }
store_pos:
                        self->area.flags294[0] &= 0xffffe7ffu;
                        fn_410b30(self);
                    } else if (self->flags248 & 1u) {
                        g_00a366d4 = 1;
                    }
                    break;
                case 83:
                    self->area.flags294[0] &= 0xf7ffffffu;
                /* case 102 shares the handler above. */
                    break;
                case 61:
                    self->flags248 |= 0x20u;
                    break;
                case 44:
                    self->flags248 &= 0xffffdfffu;
                    break;
                case 62:
                    if (l.out1 == zero)
                        break;
                    fn_40cee0(self, self->f1E8, (int)l.out1, 0x2666);
                    break;
                default:
                    break;
                }
            }

            switch (l.out0) {
            case 10:
                {
                    u32 fl = self->flags248 & 1u;

                    if (fl == 0u && idx == 0)
                        goto counter;
                    if (fl == 0u)
                        break;
                    if (idx != 1)
                        break;
                    if (fn_448a30(0x16) == 0)
                        break;
                    if (self->area.f30A != 0x2b)
                        break;
counter:
                    if (self->flags248 & 1u) {
                        self->area.f30C = 1;
                    } else if (self->area.f30C != 0) {
                        self->area.f30C = (u8)(self->area.f30C - 1);
                    } else {
                        int ar = abs(fn_418d80());
                        int base = (int)l.out1 / 100;
                        int rem = (int)l.out1 % 100;
                        int div = rem - base + 1;

                        self->area.f30C = (u8)(ar % div + base);
                    }
                    if (self->area.f30C != 0)
                        goto exit_first;
                }
                break;
            case 1:
                if (l.out1 != zero)
                    fn_40cf80(self, (int)l.out1 - 1);
                break;
            case 9:
                if (l.out1 != zero)
                    fn_40cfb0(self, (int)l.out1 - 1);
                break;
            case 11:
                fn_44bda0(self);
                self->flags24C |= 2u;
                break;
            case 12:
                fn_44bde0(self);
                self->flags24C &= 0xfffffffdu;
                break;
            case 14:
                {
                    int a = (int)l.out1;
                    if ((self->flagsF0[a] & 0x1f00) == 0) {
                        self->area.f301 = (u8)l.out1;
                        self->f1F8 = (int)self->ptr30[a];
                    }
                }
                break;
            case 26:
                if (self->flags248 & 1u) {
                    self->flags24C |= 8u;
                    break;
                }
                if (l.out1 >= 0x22)
                    break;
                if (l.out1 <= zero)
                    break;
                self->area.f2F4 = (u8)l.out1;
                self->flags24C |= 8u;
                break;
            case 27:
                {
                    int a = (int)l.out1;
                    if (self->ptr30[a] != NULL &&
                        (self->flagsF0[a] & 0x1f00) == 0) {
                        int k;
                        i16 *p = &self->f228;

                        fn_40c460(self->ptr30[a], &l.v28);
                        for (k = 0; k < 4; k++) {
                            int add = k ? fn_4201c0(0x7f) : zero;
                            *p = (i16)(l.v28 + add);
                            self->f22A = l.v2A;
                            add = k ? fn_4201c0(0x7f) : zero;
                            self->f22E = 4;
                            self->f22C = (i16)(l.v2C + add);
                            {
                                i16 v = fn_41ad00(self);
                                int b = -(int)v - 0x4000;
                                fn_424b60(p, 7, self->f254, b);
                            }
                        }
                    }
                    fn_41ae10(self);
                }
                break;
            case 36:
                self->area.flags294[idx] &= 0xffff7fffu;
                break;
            case 41:
                {
                    int a = (int)l.out1;
                    if ((self->flagsF0[a] & 0x1f00) == 0) {
                        self->area.f300 = (u8)l.out1;
                        self->f1FC = (int)self->ptr30[a];
                    }
                }
                break;
            case 45:
                if ((*g_004b5c58 & 0x300000u) == 0) {
                    *g_004b5c58 |= 0x200000u;
                    g_00a371e0 = 0x1e;
                }
                break;
            case 46:
                fn_44d2b0(self);
                break;
            case 51:
                if (self->f1F8 != zero && g_00a68fc2 != 3 &&
                    (self->flags248 & 1u)) {
                    int c = self->area.f301;
                    int d = c;
                    self->flagsF0[c] &= (i16)0xdfff;
                    self->flagsF0[d] |= 0x10;
                }
                if ((g_004c6560->flags248 & 0x12080000u) == 0) {
                    if (self->flags248 & 1u)
                        fn_431b10(self, g_00a68fc2 != zero);
                    else
                        fn_431fc0(self, self->area.f2F2 == 0x0e);
                }
                break;
            case 52:
                if (self->f1F8 == zero)
                    break;
                {
                    int c = self->area.f301;
                    int d = c;
                    self->flagsF0[c] |= 0x2000;
                    self->flagsF0[d] &= (i16)0xffef;
                }
                break;
            case 53:
                self->flags248 |= 0x40u;
                break;
            case 63:
                self->area.flags294[idx] |= 0x8000u;
                break;
            case 65:
                {
                    int a = (int)l.out1;
                    if (self->ptr30[a & 0xff] == NULL)
                        break;
                    if (self->ptr30[a >> 8] == NULL)
                        break;
                    self->flags24C |= 0x80000000u;
                    fn_424b60(NULL, 9, self->f258,
                              ((int)self->area.f2F3 << 16) +
                              ((u16)l.out1));
                }
                break;
            case 66:
                fn_42b890(self);
                break;
            case 80:
                l.vec18.w = l.out1;
                l.vec18.x = (i16)((-self->f200) >> 8);
                l.vec18.z = (i16)(self->f208 >> 8);
                l.vec18.y = (i16)(-self->area.f2B6);
                fn_424b60(&l.vec18, 3, 0x404040, zero);
                break;
            case 84:
                fn_4543b0(self);
                break;
            case 85:
                fn_4543e0(self);
                break;
            case 90:
                self->area.flags294[0] |= 0x40000000u;
                break;
            case 92:
                self->area.flags294[0] |= 0x20000000u;
                break;
            case 101:
                {
                    int a = (int)l.out1;
                    void *p1 = self->ptr30[a & 0xff];
                    void *p2;
                    Link *lnk;

                    if (p1 == NULL)
                        break;
                    p2 = self->ptr30[a >> 8];
                    if (p2 == NULL)
                        break;
                    lnk = *(Link **)p1;
                    if (lnk == NULL)
                        break;
                    {
                        int code = (int)lnk->field46 - 1;
                        lnk->prev = NULL;
                        ((Link *)p2)->prev = (Link *)p1;
                        *(Link **)p1 = (Link *)p2;
                        fn_40dcf0(self, (u16)l.out1, (u8)code);
                    }
                }
                break;
            case 103:
                {
                    int a = (int)l.out1;
                    if (self->flags24C & 0x80000000u)
                        break;
                    if (self->ptr30[a & 0xff] == NULL)
                        break;
                    if (self->ptr30[a >> 8] == NULL)
                        break;
                    fn_424b60(NULL, 9, self->f258,
                              ((int)self->area.f2F3 << 16) + a);
                    self->flags24C |= 0x80000000u;
                }
                break;
            case 104:
                {
                    int a = (int)l.out1;
                    if (self->ptr30[a & 0xff] == NULL)
                        break;
                    if (self->ptr30[a >> 8] == NULL)
                        break;
                    fn_424b60(self, 0xc, zero, a);
                }
                break;
            case 105:
                {
                    int k;

                    l.vec20.y = (i16)(self->f204 >> 4);
                    l.vec20.x = (i16)((-self->f200) >> 8);
                    l.vec20.z = (i16)(self->f208 >> 8);
                    if (g_004c651c <= zero)
                        break;
                    for (k = 0; k < g_004c651c; k++) {
                        if (g_00a2d660[k]->flags248 & 1u)
                            continue;
                        l.objPos.x = (i16)(-(g_00a2d660[k]->f200 >> 8));
                        l.objPos.y = (i16)(g_00a2d660[k]->f204 >> 4);
                        l.objPos.z = (i16)(g_00a2d660[k]->f208 >> 8);
                        fn_430790(g_00a2d660[k], self, zero, 0x22, &l.vec20);
                        fn_424b60(&l.objPos.x, 0x25, g_00a2d660[k]->f254, zero);
                        l.vec20.w = 4;
                        fn_424b60(&l.objPos.x, 7, g_00a2d660[k]->f254, zero);
                        fn_424b60(&l.objPos.x, 0x24, g_00a2d660[k]->f254, zero);
                        fn_42e740((int)g_00a37c40, 0x2666, zero, (int)g_00a2d660[k]);
                    }
                }
                break;
            case 110:
                if (self->area.f30D != 2)
                    goto exit_second;
                self->area.f30D = 0;
                break;
            case 113:
                self->area.flags294[0] |= 0x100u;
                break;
            case 115:
                self->area.flags294[0] |= 0x200u;
                break;
            case 116:
                self->area.flags294[0] &= 0xfffffdffu;
                break;
            default:
                break;
            }

    }

    if (g_004c6560->flags248 & 0x12080000u)
        return;
    if ((self->area.flags294[idx] & 0x200u) == 0)
        return;
    if (fn_448a30(0x17) == 0)
        return;
    fn_431b10(self, g_00a68fc2 != zero);
    return;

exit_first:
    self->area.f334[idx] = g_004c6538;
    self->area.f324[idx] = g_004c6538;
    self->area.f32C[idx] = g_004c6538;
    *l.idxPtr = 0;
    return;

exit_second:
    self->area.f30D = (u8)(self->area.f30D + 1);
    self->area.f334[idx] = g_004c6538;
    self->area.f324[idx] = g_004c6538 - (int)l.out1;
    self->area.f32C[idx] = g_004c6538 - (int)l.out1;
    *l.idxPtr = 0;
    return;
}
