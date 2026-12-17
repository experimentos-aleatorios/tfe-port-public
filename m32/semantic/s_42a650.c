/*
 * Clean semantic C reconstruction of PC.EXE VA 0x0042a650 (TU 13, GAME, 2448 B).
 * Verified instruction-by-instruction against tfe-decomp/probes/r_42a650/disasm_intel.txt.
 *
 * Semantics: Updates and renders a shock/lightning arc VFX record (opcode 0x2d / 45),
 * spawned by t_42b070 (opcode 0x2e / 46) when firing Weapon 3 (shock weapon):
 *   - Traces a jagged 3D bolt (up to 23 segments) from the muzzle bone to either a
 *     locked-on actor (field_06 != 0) or a world hit point (field_24..28).
 *   - Emits 4 additive-blended POLY_FT4 quads per segment via fn_425880 forming two
 *     crossed ribbons (vertical bot/top + horizontal left/right).
 *   - When the bolt reaches the target, emits a camera-facing impact spark quad.
 *   - On lifetime expiry (field_3c == 0) for the primary bolt (field_40 != 0),
 *     applies shock damage (0x25) via fn_430790 or decrements the parent beam counter.
 *
 * Fixes severe graphical glitches from the earlier unverified BEST_DRAFT import:
 *   1. Corrected all 4 segment fn_425880 calls (BEST_DRAFT miscomputed [esp+off]
 *      without accounting for pushed arguments, passing stack scalars as 3D SVector*
 *      vertices and distances/pointers as UV/CLUT/TPAGE words).
 *   2. Corrected cross-section vertex construction (prev_top/bot/left/right and
 *      next_top/bot/left/right), uninitialized prev_bot.x, and the roll angle shift
 *      (`<< 4` instead of `(roll << 4) >> 4`) plus swapped perp X/Z components.
 *   3. Corrected `(g_00a365de - 1) << 16` / `(g_00a365e2 - 1) << 16` TPAGE subtraction
 *      (BEST_DRAFT wrote `+(int)(short)0xffff0000` which evaluated to +0, selecting
 *      the wrong texture page) and signed `short g_00a5c664` for impact billboard yaw.
 */
#include <stddef.h>

typedef struct SVector {
    short x;
    short y;
    short z;
    short pad;
} SVector;

typedef struct TableEntry {
    unsigned char pad0[0x200];
    int f200;
    int f204;
    int f208;
    unsigned char pad20c[0x38];
    int f244;
    unsigned char pad248[8];
    unsigned int flags;
    unsigned char pad254[0x62];
    short f2b6;
    unsigned char pad2b8[0xa];
    short f2c2;
} TableEntry;

typedef struct ValueOwner {
    char pad00[0x20];
    int field20;
    char pad24[0x0c];
    void *slots[0x0c];
    void *field60;
    char pad64[0x19c];
    int field200;
    char pad204[4];
    int field208;
} ValueOwner;

typedef struct Obj42a650 {
    short field_00;
    short pad02;
    short field_04;
    short field_06;
    ValueOwner *ctx;
    char pad0c[8];
    short x;
    short y;
    short z;
    short pad1a;
    short field_1c;
    short field_1e;
    short field_20;
    char pad22[2];
    short field_24;
    short field_26;
    short field_28;
    char pad2a[0x0e];
    short field_38;
    char pad3a[2];
    short field_3c;
    short field_3e;
    int field_40;
    int field_44;
} Obj42a650;

extern int g_00a2d814;
extern TableEntry *g_00a30b58[];
extern unsigned short g_00a365de;
extern unsigned short g_00a365e2;
extern unsigned short g_00a365fa;
extern unsigned short g_00a3660e;
extern unsigned short g_00a3661a;
extern void *g_00a366ac;
extern short g_00a5c660;
extern short g_00a5c664;
extern short g_00a5c66a;
extern char g_00a5c680[];

extern void __fastcall fn_40c460(void *p, SVector *out);
extern short __fastcall fn_40cff0(int x);
extern short __fastcall fn_40d010(int x);
extern int __fastcall fn_418dd0(void);
extern short __fastcall fn_41ad00(ValueOwner *owner);
extern int __fastcall fn_41ae40(int x);
extern int __fastcall fn_41ae90(int dx, int dy);
extern int __fastcall fn_4201c0(int x);
extern void __fastcall fn_422d50(void *self);
extern void __fastcall fn_425880(SVector *a1, SVector *a2, SVector *a3, SVector *a4,
                                 int color, unsigned int uv0_clut, unsigned int uv1_tpage,
                                 short uv2, short uv3, int ot);
extern int __fastcall fn_430790(TableEntry *target, int a, int b, int dmgType, void *pos);
extern void __fastcall fn_4585e0(void *p);
extern void __fastcall fn_458630(void *p);

void __fastcall t_42a650(Obj42a650 *self)
{
    SVector src = {0, 0, 0, 0};
    SVector cur = {0, 0, 0, 0};
    SVector dst = {0, 0, 0, 0};
    SVector prev_top = {0, 0, 0, 0};
    SVector prev_bot = {0, 0, 0, 0};
    SVector prev_left = {0, 0, 0, 0};
    SVector prev_right = {0, 0, 0, 0};
    SVector next_top = {0, 0, 0, 0};
    SVector next_bot = {0, 0, 0, 0};
    SVector next_left = {0, 0, 0, 0};
    SVector next_right = {0, 0, 0, 0};

    TableEntry *target_te = NULL;
    int near_flag = 0;
    int impact_ot;
    int dst_x, dst_y, dst_z;
    int init_horiz_dist;
    int yaw;
    int reached = 0;
    int seg_idx = 0;

    int half_h, half_w;
    int yaw_jitter, pitch_jitter;
    int color;
    unsigned int uv0_clut_top, uv1_tpage_top;
    unsigned int uv0_clut_bot, uv1_tpage_bot;
    short uv2_top, uv3_top;
    short uv2_bot, uv3_bot;

    if (self->field_3e != 0) {
        self->field_3e = (short)(self->field_3e - 1);
        return;
    }

    fn_40c460(self->ctx->slots[self->field_04], &src);
    fn_4585e0(g_00a5c680);
    fn_458630(g_00a5c680);

    if (self->field_06 != 0) {
        TableEntry *te = g_00a30b58[(short)self->field_06];
        target_te = te;
        dst.x = (short)(-(te->f200 >> 8));
        dst.y = (short)((te->f204 >> 4) - 0x32);
        dst.z = (short)(te->f208 >> 8);
        impact_ot = te->f244;
    } else {
        dst.x = self->field_24;
        dst.y = self->field_26;
        dst.z = self->field_28;
        impact_ot = g_00a2d814;
    }

    dst_x = (int)dst.x;
    dst_y = (int)dst.y;
    dst_z = (int)dst.z;
    {
        int dx = (int)src.x - dst_x;
        int sum_y = (int)src.y + dst_y;
        int dz = (int)src.z - dst_z;
        int hsq = dx * dx + dz * dz;
        (void)fn_41ae40(sum_y * sum_y + hsq);
        init_horiz_dist = fn_41ae40(hsq);
    }

    yaw = (0x400 - ((int)fn_41ad00(self->ctx) >> 4)) & 0xfff;

    if (self->field_40 != 0) {
        unsigned int tpage_hi = ((unsigned int)g_00a365de - 1u) << 16;
        unsigned int clut_hi = (unsigned int)g_00a365fa << 16;
        half_h = 16;
        half_w = 16;
        yaw_jitter = 0x11c;
        pitch_jitter = 0x71;
        color = 0xb4b4b4;
        uv0_clut_top  = clut_hi | 0x1f00u;
        uv1_tpage_top = tpage_hi | 0x201f3fu;
        uv2_top       = 0x0000;
        uv3_top       = 0x003f;
        uv0_clut_bot  = clut_hi;
        uv1_tpage_bot = tpage_hi | 0x20003fu;
        uv2_bot       = 0x1f00;
        uv3_bot       = 0x1f3f;
    } else {
        unsigned int tpage_hi = ((unsigned int)g_00a365e2 - 1u) << 16;
        unsigned int clut_hi = (unsigned int)g_00a3661a << 16;
        half_h = 8;
        half_w = 8;
        yaw_jitter = 0x238;
        pitch_jitter = 0xe3;
        color = 0x808080;
        uv0_clut_top  = clut_hi | 0xc0c0u;
        uv1_tpage_top = tpage_hi | 0x20c0ffu;
        uv2_top       = (short)0xc7c0;
        uv3_top       = (short)0xc7ff;
        uv0_clut_bot  = clut_hi | 0xc8c0u;
        uv1_tpage_bot = tpage_hi | 0x20c8ffu;
        uv2_bot       = (short)0xd0c0;
        uv3_bot       = (short)0xd0ff;
    }

    for (;;) {
        int ldx = (int)src.x - dst_x;
        int ldz = (int)src.z - dst_z;
        int ldy = (int)src.y - dst_y;
        int target = (fn_41ae90(ldx, ldz) - 0x400) & 0xfff;
        int scale = fn_41ae40(ldx * ldx + ldz * ldz);
        int corr, turn, ang2, step, base, roll, dx_perp, dz_perp;

        if (scale < 0x100) {
            corr = ((int)(short)yaw_jitter * scale) / 512 + 1;
            if ((short)near_flag == 0) {
                near_flag = 1;
                init_horiz_dist = scale << 4;
            }
        } else {
            corr = yaw_jitter;
        }

        turn = (target + fn_4201c0((short)corr) - yaw) & 0xfff;
        if (turn <= -0x800) {
            turn += 0x1000;
        } else if (turn >= 0x7ff) {
            turn -= 0x1000;
        }
        if (init_horiz_dist != 0) {
            yaw += (init_horiz_dist - scale) * turn / init_horiz_dist;
        }

        ang2 = fn_41ae90(scale, ldy) - 0x400;
        if (scale < 0x100) {
            corr = ((int)(short)pitch_jitter * scale) / 512 + 1;
        } else {
            corr = pitch_jitter;
        }
        ang2 += fn_4201c0((short)corr);

        step = fn_41ae40(scale * scale + ldy * ldy);
        if (step > 0x40) {
            step = 0x40;
        } else {
            reached = 1;
        }

        base = yaw << 4;
        cur.x = (short)((int)src.x - (((int)fn_40cff0(base) * step) >> 14));
        cur.y = (short)((int)src.y + (((int)fn_40d010(ang2 << 4) * step) >> 14));
        cur.z = (short)((int)src.z + (((int)fn_40d010(base) * step) >> 14));

        roll = (fn_41ae90((int)cur.x - (int)src.x, (int)src.z - (int)cur.z) + 0x400) << 4;
        dz_perp = ((int)fn_40cff0(roll) * half_w) >> 14;
        dx_perp = ((int)fn_40d010(roll) * half_w) >> 14;

        if ((short)seg_idx == 0) {
            if (self->field_40 != 0) {
                int hh = (int)(short)half_h >> 1;
                int px = dx_perp >> 1;
                int pz = dz_perp >> 1;
                prev_top.x   = src.x;
                prev_top.y   = (short)((int)src.y + hh);
                prev_top.z   = src.z;
                prev_bot.x   = src.x;
                prev_bot.y   = (short)((int)src.y - hh);
                prev_bot.z   = src.z;
                prev_left.x  = (short)((int)src.x - px);
                prev_left.y  = src.y;
                prev_left.z  = (short)((int)src.z + pz);
                prev_right.x = (short)((int)src.x + px);
                prev_right.y = src.y;
                prev_right.z = (short)((int)src.z - pz);
            } else {
                prev_top.x   = src.x;
                prev_top.y   = (short)((int)src.y + half_h);
                prev_top.z   = src.z;
                prev_bot.x   = src.x;
                prev_bot.y   = (short)((int)src.y - half_h);
                prev_bot.z   = src.z;
                prev_left.x  = (short)((int)src.x - dx_perp);
                prev_left.y  = src.y;
                prev_left.z  = (short)((int)src.z + dz_perp);
                prev_right.x = (short)((int)src.x + dx_perp);
                prev_right.y = src.y;
                prev_right.z = (short)((int)src.z - dz_perp);
            }
        }

        seg_idx++;
        if ((short)seg_idx == 0x18) {
            break;
        }

        next_top.x   = cur.x;
        next_top.y   = (short)((int)cur.y + half_h);
        next_top.z   = cur.z;
        next_bot.x   = cur.x;
        next_bot.y   = (short)((int)cur.y - half_h);
        next_bot.z   = cur.z;
        next_left.x  = (short)((int)cur.x - dx_perp);
        next_left.y  = cur.y;
        next_left.z  = (short)((int)cur.z + dz_perp);
        next_right.x = (short)((int)cur.x + dx_perp);
        next_right.y = cur.y;
        next_right.z = (short)((int)cur.z - dz_perp);

        fn_425880(&next_bot,  &prev_bot,  &cur,       &src,
                  color, uv0_clut_top, uv1_tpage_top, uv2_top, uv3_top, g_00a2d814);
        fn_425880(&cur,       &src,       &next_top,  &prev_top,
                  color, uv0_clut_bot, uv1_tpage_bot, uv2_bot, uv3_bot, g_00a2d814);
        fn_425880(&next_left, &prev_left, &cur,       &src,
                  color, uv0_clut_top, uv1_tpage_top, uv2_top, uv3_top, g_00a2d814);
        fn_425880(&cur,       &src,       &next_right,&prev_right,
                  color, uv0_clut_bot, uv1_tpage_bot, uv2_bot, uv3_bot, g_00a2d814);

        src        = cur;
        prev_bot   = next_bot;
        prev_left  = next_left;
        prev_top   = next_top;
        prev_right = next_right;

        if ((short)reached != 0) {
            break;
        }
    }

    if ((short)reached != 0 && impact_ot != 0) {
        int d = (int)g_00a5c664 + dst_z;
        int a = (fn_41ae90((int)g_00a5c660 + dst_x, -d) + 0x400) << 4;
        int r;
        SVector v0 = {0, 0, 0, 0};
        SVector v1 = {0, 0, 0, 0};
        SVector v2 = {0, 0, 0, 0};
        SVector v3 = {0, 0, 0, 0};

        a &= 0xffff;
        self->x = (short)((((int)fn_40cff0(a) * 20) >> 14) + (int)dst.x);
        self->y = dst.y;
        self->z = (short)((((int)fn_40d010(a) * 20) >> 14) + (int)dst.z);

        r = fn_418dd0() & 0x3f;
        v0.x = (short)(r - 0x10); v0.y = (short)(r - 0x40); v0.z = 0;
        v1.x = (short)(r + 0x10); v1.y = (short)(r - 0x40); v1.z = 0;
        v2.x = (short)(r - 0x10); v2.y = 0;                 v2.z = 0;
        v3.x = (short)(r + 0x10); v3.y = 0;                 v3.z = 0;

        self->field_1c = 0;
        self->field_1e = (short)(-g_00a5c66a);
        self->field_20 = (short)(fn_418dd0() & 0xfff);
        (void)fn_418dd0();
        fn_422d50(self);

        fn_425880(&v0, &v1, &v2, &v3, color,
                  ((unsigned int)g_00a3660e << 16) | 0x5f00u,
                  (((unsigned int)g_00a365e2 - 1u) << 16) | 0x204000u,
                  0x5f5f, 0x405f, impact_ot);
    }

    if (self->field_3c != 0) {
        self->field_3c = (short)(self->field_3c - 1);
    } else {
        if (self->field_40 != 0) {
            if (target_te != NULL) {
                fn_430790(target_te, 0, 0, 0x25, &self->x);
                if (target_te->f2c2 <= 0) {
                    target_te->flags &= 0xfeffffffu;
                }
            } else {
                int idx = (int)self->field_38;
                int *p = (int *)((char *)g_00a366ac + idx * 0x48 + 0x40);
                *p = *p - 1;
            }
        }
        self->field_00 = 0;
    }
}
