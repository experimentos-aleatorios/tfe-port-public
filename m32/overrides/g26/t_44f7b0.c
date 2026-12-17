/* m32/overrides/g26/t_44f7b0.c -- Hor+ widen horizontal frustum cull angles (entities & tiles) when --aspect 16:9 is active. */
#include <math.h>

extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_width(int height);

extern unsigned int *g_004b5c58;
extern short __fastcall fn_40cff0(int angle);
extern short __fastcall fn_40d010(int angle);

struct Obj44f7b0 {
    char pad[0xb0];
    short f_b0; short f_b2; short f_b4; short f_b6;
    short f_b8; short f_ba; short f_bc;
    char pad_be[0xe0 - 0xbe];
    short f_e0; short f_e2; short f_e4; short f_e6;
    short f_e8; short f_ea; short f_ec;
};

static int widen_angle(int ang, double ratio, int max_ang)
{
    const double kRad = 6.28318530717958647692 / 65536.0;
    double widened = atan(tan((double)ang * kRad) * ratio) / kRad;
    int out = (int)(widened + 0.5);
    if (out > max_ang) out = max_ang;
    return out;
}

void __fastcall t_44f7b0(struct Obj44f7b0 *self)
{
    int a1, a2, s1, c1, s2, c2;
    a1 = 0x1555;
    a2 = 0x18e3;
    if (*g_004b5c58 & 0x20000) { a1 = 0x2aaa; a2 = 0x2e38; }
    if (tfe_hal_aspect_is_wide()) {
        double ratio = (double)tfe_hal_aspect_width(240) / 320.0;
        a1 = widen_angle(a1, ratio, 0x3555);
        a2 = widen_angle(a2, ratio, 0x38e3);
    }
    s1 = (short)fn_40cff0(a1) >> 6;
    c1 = (short)fn_40d010(a1) >> 6;
    s2 = (short)fn_40cff0(a2) >> 6;
    c2 = (short)fn_40d010(a2) >> 6;
    self->f_bc = (short)-s1;
    self->f_b4 = (short)-s1;
    self->f_b0 = (short)-c1;
    self->f_b8 = (short)c1;
    self->f_ec = (short)-s2;
    self->f_e4 = (short)-s2;
    self->f_e0 = (short)-c2;
    self->f_e8 = (short)c2;
}
