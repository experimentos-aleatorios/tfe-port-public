/*
 * m32/overrides/g14/t_4302d0.c -- Override of PC.EXE VA 0x004302d0 (TU 14, GAME).
 *
 * Fixes upstream uninitialized local `Vec3s *srcp;` (in PC.EXE 0x0043033f, `ebx`
 * is loaded from `[esp+0x24]`, i.e. the original `src` parameter before `fn_4306e0`
 * may overwrite the stack slot via `(int *)&src`). Under GCC -m32, leaving `srcp`
 * uninitialized caused UB / potential garbage pointer dereference in `fn_4301e0`
 * when weapons such as the shock weapon (`g_00a68fc2 == 3`) call `t_4302d0` with
 * `src == NULL`.
 */

typedef struct Vec3s { short x; short pad0; short y; short pad1; short z; short pad2; } Vec3s;
typedef struct Obj {
    unsigned char pad0[0x200];
    int field_200;
    int field_204;
    int field_208;
    unsigned char pad20c[0x3c];
    unsigned int field_248;
    unsigned int field_24c;
    unsigned char pad250[0x3c];
    int field_28c;
    unsigned char pad290[4];
    unsigned int field_294;
    unsigned char pad298[0x3e];
    short field_2d6;
    short field_2d8;
    unsigned char pad2da[0x0e];
    unsigned char field_2e8;
    unsigned char pad2e9[9];
    unsigned char field_2f2;
    unsigned char pad2f3[0x12];
    unsigned char field_305;
    unsigned char pad306[3];
    unsigned char field_309;
} Obj;
typedef struct Arg0 { unsigned char pad[0x46]; unsigned char field_46; } Arg0;

extern int g_004c6538;
extern short g_00a37c50[];

extern int __fastcall fn_418dd0(void);
extern int __fastcall fn_41ae90(int dx, int dy);
extern Obj * __fastcall fn_424b60(Obj *obj, int type, int a, int b);
extern void __fastcall fn_42e740(int slot, int a, int b, int c);
extern int __fastcall fn_430160(Obj *self, Obj *arg2, int a3, int a4, int off);
extern void __fastcall fn_4301e0(Obj *self, Vec3s *src, int arg1, int arg2);
extern int __fastcall fn_4306e0(Obj *a, Obj *b, int off, int *out);
extern int __fastcall fn_430790(Obj *a, Obj *b, int p1, int p2, short *out);

void __fastcall t_4302d0(Arg0 *arg0, Obj *self, Obj *other, Vec3s *src, int a3, int a4, int off)
{
    short vals[3];
    Vec3s *srcp;
    unsigned int f248;
    unsigned int f24c;

    if (self) {
        f248 = self->field_248;
        if (f248 & 0x20000000) return;
        f24c = self->field_24c;
        if (f24c & 0x20000000) return;
        if (self->field_2f2 == 0x28) return;
        if ((f24c & 0x20000) || self->field_305 == 0x10 || self->field_305 == 0x12) {
            if (f248 & 1) return;
            if (self->field_305 != 0x12) return;
            if (!other) return;
            if (!src) return;
            if (g_004c6538 - self->field_28c <= 1000) return;
            {
                Vec3s *s = src;
                int r;
                r = fn_4306e0(self, other, off, (int *)&src);
                fn_4301e0(self, s, 0, r);
                fn_42e740((int)g_00a37c50[fn_418dd0() & 3], 0x2666, 0, (int)self);
                self->field_28c = g_004c6538;
            }
            return;
        }
        self->field_28c = g_004c6538;
    }

    srcp = src;

    if (self) {
        if (other && (self->field_2e8 & 0x80)) {
            if (off != 1 && off != 2 && off != 3 && off != 4 &&
                off != 9 && off != 0xb && off != 0xc && off != 0x23) {
                if (!(self->field_24c & 0x4000)) {
                    int r;
                    r = fn_4306e0(self, other, off, (int *)&src);
                    if (srcp)
                        fn_4301e0(self, srcp, 1, r);
                    self->field_24c |= 0x4000;
                    {
                        int dy = (self->field_208 - other->field_208) >> 8;
                        int dx = (self->field_200 - other->field_200) >> 8;
                        int d = fn_41ae90(dx, dy);
                        self->field_2d6 = (short)(d << 4);
                        self->field_2d8 = 0x40;
                    }
                }
            }
        }
    }

    if (fn_430160(self, other, a3, a4, off) != 0)
        return;

    f248 = self->field_248;
    if ((f248 & 0x780000) == 0 || ((f248 & 0x100000) != 0 && (self->field_294 & 0x8000) != 0)) {
        int r;
        vals[0] = (short)(-((other->field_200) >> 8));
        vals[1] = (short)(other->field_204 >> 4);
        vals[2] = (short)(other->field_208 >> 8);
        r = fn_430790(self, other, 0, off, vals);
        if (srcp) {
            if (!(self->field_2e8 & 0x80))
                fn_4301e0(self, srcp, 0, r);
        }
        if (other) {
            if (other->field_2f2 == 0x17) {
                unsigned char v = other->field_309;
                if (v == 0x2d || v == 0x31) {
                    fn_424b60(self, 0x20, 0x808080, (int)arg0->field_46 - 1);
                }
            }
        }
    }
}
