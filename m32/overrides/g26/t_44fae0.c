/* m32/overrides/g26/t_44fae0.c -- Pitch- and aspect-aware horizontal frustum plane update.
 *
 * The original game computed fixed XZ frustum plane vectors once at level init
 * (30 deg / 35 deg for 4:3). Under --aspect 16:9 (41.7 deg horizon half-FOV) and
 * downward gameplay camera pitch (22..35 deg -> 50..58 deg corner azimuth), those
 * static planes cull visible room tiles and fences at the left/right screen edges.
 * Updating in3..in6 from the current camera pitch and viewport aspect before
 * t_44fae0 builds out1..out4 keeps culling exact at all angles without wasting
 * visibility budget when looking level.
 */
#include <math.h>

#define t_44fae0 tfe_orig_44fae0
#include "g26/t_44fae0.c"
#undef t_44fae0

extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_width(int height);
extern short __fastcall fn_40cff0(int angle);
extern short __fastcall fn_40d010(int angle);

static void tfe_update_frustum_planes(Xform *self)
{
    const double kTwoPi = 6.28318530717958647692;
    double half_w = tfe_hal_aspect_is_wide() ? (0.5 * (double)tfe_hal_aspect_width(240)) : 160.0;
    double half_h = 120.0;
    double focal = 240.0;
    int pitch = (((int)self->ang.x + 2048) & 4095) - 2048;
    double theta, z_min, alpha_rad;
    int a_vis, a1, a2, s1, c1, s2, c2;

    if (pitch < 0) pitch = -pitch;
    theta = (double)pitch * (kTwoPi / 4096.0);
    z_min = focal * cos(theta) - half_h * sin(theta);
    if (z_min > 8.0) {
        alpha_rad = atan(half_w / z_min);
    } else {
        alpha_rad = 1.43117; /* ~82 deg */
    }
    a_vis = (int)(alpha_rad * (65536.0 / kTwoPi) + 0.5);
    a1 = a_vis + 546; /* +3 deg margin for object bounds */
    a2 = a_vis + 910; /* +5 deg margin for tile bounds */
    if (*g_004b5c58 & 0x20000) {
        if (a1 < 0x2aaa) a1 = 0x2aaa;
        if (a2 < 0x2e38) a2 = 0x2e38;
    }
    if (a1 > 0x3a00) a1 = 0x3a00;
    if (a2 > 0x3b00) a2 = 0x3b00;

    s1 = (short)fn_40cff0(a1) >> 6;
    c1 = (short)fn_40d010(a1) >> 6;
    s2 = (short)fn_40cff0(a2) >> 6;
    c2 = (short)fn_40d010(a2) >> 6;

    self->in3.x = (short)-c1;
    self->in3.z = (short)-s1;
    self->in4.x = (short)c1;
    self->in4.z = (short)-s1;
    self->in5.x = (short)-c2;
    self->in5.z = (short)-s2;
    self->in6.x = (short)c2;
    self->in6.z = (short)-s2;
}

void __fastcall t_44fae0(Xform *self)
{
    if (self) {
        tfe_update_frustum_planes(self);
    }
    tfe_orig_44fae0(self);
}
