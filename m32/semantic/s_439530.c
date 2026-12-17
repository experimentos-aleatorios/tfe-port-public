/*
 * Clean semantic C reconstruction of PC.EXE VA 0x00439530 (TU 19, GAME, 6608 B).
 * Verified instruction-by-instruction against tfe-decomp/probes/r_439530/disasm_intel.txt.
 *
 * Semantics: Two-pass animated water/liquid surface renderer over g_00a2f0c8 tiles
 * (each tile subdivided into a 2x2 grid of 0x100 x 0x100 POLY_GT4 quads):
 *   - Configures 4 DR_TWIN texture windows via fn_454c30/fn_454d20 for the two
 *     64x64 scrolling water texture layers ([0x40..0x7f,0x80..0xbf] and
 *     [0x80..0xbf,0x80..0xbf]).
 *   - Pass 1: Opaque POLY_GT4 (code 0x3c) base wave layer into OT g_00a2d7c0,
 *     with checkerboard wave displacement, cached shared vertices, depth fog,
 *     and camera-relative scrolling UVs.
 *   - Pass 2: Semi-transparent POLY_GT4 (code 0x3e) upper shimmer wave layer
 *     into OT g_00a2d80c, with per-vertex shimmering brightness, cached shared
 *     vertices, depth fog, and counter-scrolling UVs.
 *
 * Fixes SIGSEGV crash in t_454d20 (`cull_quad`, si_addr=0xa5a58698) and severe
 * bugs from the earlier unverified BEST_DRAFT import:
 *   1. Copied full 32-bit XOR-encoded PoolVert* (`*(uint32_t *)&g_546b96[0]`)
 *      into `prim->xy1` and the column vertex cache instead of truncating to
 *      16-bit `g_546b96[0].vx` (which zeroed the upper 16 bits of the pointer).
 *   2. Fixed Pass 2 writing `0x3e` into `prim->code` (+0x07) instead of
 *      clobbering `prim->xy0` (+0x08), and restored missing `prim++` (+0x34)
 *      advancement in Pass 2 (preventing OT linked-list self-cycles).
 *   3. Restored exact 4-corner checkerboard wave displacements, initialized
 *      all 4 vertices cleanly, restored Pass 1 camera-relative UV offset
 *      (`neg_cam_x`, previously uninitialized `cy`), and restored Pass 2
 *      per-vertex shimmering brightness and clean vertex projection sequence.
 */
#include <stddef.h>
#include <stdint.h>

typedef struct V4S16 {
    short v0, v1, v2, v3;
} V4S16;

typedef struct SVector {
    short vx, vy, vz, pad;
} SVector;

typedef struct Mat3x3s {
    short m00, m01, m02;
    short m10, m11, m12;
    short m20, m21, m22;
} Mat3x3s;

typedef struct Vec3s {
    short x, p0, y, p1, z, p2;
} Vec3s;

typedef struct Vec3i {
    int x, y, z;
} Vec3i;

typedef struct Color4 {
    unsigned char r, g, b, a;
} Color4;

typedef struct PolyGT4 {
    uint32_t tag;        /* +0x00 (esi - 0x2e) */
    uint32_t rgb0;       /* +0x04 (esi - 0x2a), byte +0x07 = code */
    uint32_t xy0;        /* +0x08 (esi - 0x26) */
    uint32_t uv0_clut;   /* +0x0c (esi - 0x22) */
    uint32_t rgb1;       /* +0x10 (esi - 0x1e) */
    uint32_t xy1;        /* +0x14 (esi - 0x1a) */
    uint32_t uv1_tpage;  /* +0x18 (esi - 0x16) */
    uint32_t rgb2;       /* +0x1c (esi - 0x12) */
    uint32_t xy2;        /* +0x20 (esi - 0x0e) */
    uint16_t uv2;        /* +0x24 (esi - 0x0a) */
    uint16_t pad26;      /* +0x26 (esi - 0x08) */
    uint32_t rgb3;       /* +0x28 (esi - 0x06) */
    uint32_t xy3;        /* +0x2c (esi - 0x02) */
    uint16_t uv3;        /* +0x30 (esi + 0x02) */
    uint16_t pad32;      /* +0x32 (esi + 0x04) */
} PolyGT4;

typedef char check_polygt4_size[(sizeof(PolyGT4) == 0x34) ? 1 : -1];

extern int g_00a36620, g_00a36624, g_00a36628;
extern unsigned short g_00a365de, g_00a365fc, g_00a365f6;
extern int g_00a3719c, g_00a371c0;
extern int g_00a2d7c0, g_00a2d7d8, g_00a2d7f0, g_00a2d80c;
extern int g_00a5c660, g_00a5c664;
extern int g_00a2f0c8;
extern int g_00a2f0e4[];

extern SVector g_546b60[5];       /* 0x546b60..0x546b7c */
extern SVector g_546b96[4];       /* 0x546b96..0x546bb6 */
extern Mat3x3s g_546bd8;
extern Vec3i g_5d9418;
extern Color4 g_00546b78;
extern short g_00546b7c, g_00546b7e, g_00546b80;
extern int g_00546b84, g_00546b88, g_00546b8c;
extern short g_00546b94;
extern Color4 g_00546bcc;
extern unsigned char g_00546bcd, g_00546bce;
extern short g_00546bae, g_00546bb0, g_00546bb2;
extern int g_546bb8;
extern int g_00546c38, g_00546c3c, g_00546c40;

extern short __fastcall fn_40cff0(int x);
extern short __fastcall fn_40d010(int x);
extern void __fastcall fn_40bd90(Mat3x3s *m, Vec3s *v, int *out);
extern void __fastcall fn_425b80(Vec3i *p);
extern void __fastcall fn_425bb0(SVector *a, SVector *b, short *out);
extern void __fastcall fn_45ef80(Vec3i *p, SVector *v, float one);
extern void __fastcall fn_454c30(void *self, int b17, int b16, int base, V4S16 *p);
extern void __fastcall fn_454d20(void *dst, void *src);

static inline uint32_t svec_as_u32(const SVector *v)
{
    return *(const uint32_t *)v;
}

static uint32_t water_fog_shade(uint32_t col, int z)
{
    int t, inv_t, r, g, b;

    if (z <= 0xbea) {
        return col;
    }

    t = (int)(short)(z * 4 - 0x2fa8);
    g_00546b94 = (short)t;
    *(uint32_t *)&g_00546b78 = col;
    inv_t = 0x1000 - t;

    r = ((int)(col & 0xffu) * inv_t + (int)g_00546bcc.r * t) >> 12;
    g = ((int)((col >> 8) & 0xffu) * inv_t + (int)g_00546bcd * t) >> 12;
    b = ((int)((col >> 16) & 0xffu) * inv_t + (int)g_00546bce * t) >> 12;

    if (r > 0xff) r = 0xff; else if (r < 0) r = 0;
    if (g > 0xff) g = 0xff; else if (g < 0) g = 0;
    if (b > 0xff) b = 0xff; else if (b < 0) b = 0;

    g_00546b78.r = (unsigned char)r;
    g_00546b78.g = (unsigned char)g;
    g_00546b78.b = (unsigned char)b;
    g_00546b7c = (short)r;
    g_00546b84 = r;
    g_00546b7e = (short)g;
    g_00546b88 = g;
    g_00546b80 = (short)b;
    g_00546b8c = b;
    return *(uint32_t *)&g_00546b78;
}

static inline uint32_t pack_gray_rgb(int c)
{
    int g = (((c << 8) + c) << 8) + c;
    return (uint32_t)g;
}

void __fastcall t_439530(void)
{
    int neg_cam_x = -g_00a5c660;
    int neg_cam_z = -g_00a5c664;

    int wave1_dx  = ((int)fn_40cff0(g_00a36620 / 2) * 20) >> 14;
    int wave1_dz  = ((int)fn_40d010(g_00a36620 / 2) * 20) >> 14;
    int wave1_dy  = ((int)fn_40cff0(g_00a36620) * 20) >> 14;
    int wave2_dy  = ((int)fn_40cff0(g_00a36624) * 20) >> 14;
    int wave2_dx  = ((int)fn_40cff0(g_00a36624 / 2) * 20) >> 14;
    int wave2_dz  = ((int)fn_40d010(g_00a36624 / 2) * 20) >> 14;
    int uv1_u_off = ((int)fn_40cff0(g_00a36620 / 4) * 5) >> 14;
    int uv1_v_off = ((int)fn_40d010(g_00a36620 / 4) * 5) >> 14;
    int uv2_u_off = ((int)fn_40cff0(g_00a36624 / 4) * 5) >> 15;
    int uv2_v_off = ((int)fn_40d010(g_00a36624 / 4) * 5) >> 15;

    PolyGT4 *prim = (PolyGT4 *)(uintptr_t)g_00a2d7f0;
    int prim_cnt = g_00a2d7d8;
    unsigned short tpage_base;
    uint32_t tpage_hi;
    int water_y;
    uint32_t clut1_base, clut2_base;
    uint32_t base_col;
    V4S16 vec;
    int idx;

    g_00a36624 += 0x2d8;
    g_00a36620 += 0xaaa;

    tpage_base = (unsigned short)(g_00a365de - 1);
    tpage_hi = (uint32_t)tpage_base << 16;

    {
        uint8_t *lvl = (uint8_t *)(uintptr_t)g_00a3719c;
        vec.v0 = 0x40; vec.v1 = 0x80; vec.v2 = 0x40; vec.v3 = 0x40;
        fn_454c30(lvl + 0x11f68, lvl[0x17], lvl[0x16], (int)tpage_base, &vec);
        fn_454d20((void *)((uintptr_t)g_00a2d7c0 + 4), lvl + 0x11f68);

        vec.v0 = 0; vec.v1 = 0; vec.v2 = 0xff; vec.v3 = 0xff;
        fn_454c30(lvl + 0x11f8c, lvl[0x17], lvl[0x16], (int)tpage_base, &vec);
        fn_454d20((void *)(uintptr_t)g_00a2d7c0, lvl + 0x11f8c);

        vec.v0 = 0x80; vec.v1 = 0x80; vec.v2 = 0x40; vec.v3 = 0x40;
        fn_454c30(lvl + 0x11f74, lvl[0x17], lvl[0x16], (int)tpage_base, &vec);
        fn_454d20((void *)((uintptr_t)g_00a2d80c + 4), lvl + 0x11f74);

        vec.v0 = 0; vec.v1 = 0; vec.v2 = 0xff; vec.v3 = 0xff;
        fn_454c30(lvl + 0x11f80, lvl[0x17], lvl[0x16], (int)tpage_base, &vec);
        fn_454d20((void *)(uintptr_t)g_00a2d80c, lvl + 0x11f80);
    }

    water_y = g_00a36628;
    clut1_base = ((uint32_t)g_00a365fc << 16) + 0xab40u;
    {
        int t = g_00a371c0 + 0x80;
        if (t > 0xff) t = 0xff;
        base_col = (uint32_t)((((t << 8) + t) << 8) + t + 0x3c000000);
    }

    /* ==================== Pass 1: Opaque base water layer ==================== */
    if (g_00a2f0c8 > 0) {
        int *rec = g_00a2f0e4;
        uint32_t row_saved_xy0 = 0;
        int row_saved_z0 = 0;
        uint32_t col_saved_xy0 = 0;
        int col_saved_z0 = 0;

        for (idx = 0; idx < g_00a2f0c8; idx++, rec += 2) {
            int x_start = rec[-1];
            int z_start = rec[0];
            int x_end = x_start - 0x200;
            int z_end = z_start + 0x200;
            int first_row = 1;
            int cur_z;

            for (cur_z = z_start; cur_z < z_end; cur_z += 0x100) {
                int first_col = 1;
                int cur_x;

                for (cur_x = x_start; cur_x > x_end; cur_x -= 0x100) {
                    SVector p0, p1, p2, p3;
                    uint32_t xy1_proj;
                    int z0, z1, z2, z3;
                    int u_part, v_part, uv_off;

                    if (prim_cnt >= 0x3bf) {
                        goto done;
                    }

                    p0.vx = (short)cur_x;           p0.vy = (short)water_y; p0.vz = (short)cur_z;           p0.pad = 0;
                    p1.vx = (short)(cur_x - 0x100); p1.vy = (short)water_y; p1.vz = (short)cur_z;           p1.pad = 0;
                    p2.vx = (short)cur_x;           p2.vy = (short)water_y; p2.vz = (short)(cur_z + 0x100); p2.pad = 0;
                    p3.vx = (short)(cur_x - 0x100); p3.vy = (short)water_y; p3.vz = (short)(cur_z + 0x100); p3.pad = 0;

                    if ((short)(cur_x & 0x100) != 0) {
                        if ((short)(cur_z & 0x100) != 0) {
                            p3.vy = (short)(water_y - wave1_dy);
                            p0.vy = (short)(water_y + wave1_dy);
                            p0.vx = (short)(cur_x + wave1_dx);
                            p3.vx = (short)((cur_x - 0x100) - wave1_dx);
                            p0.vz = (short)(cur_z + wave1_dz);
                            p3.vz = (short)((cur_z + 0x100) - wave1_dz);
                        } else {
                            p1.vy = (short)(water_y - wave1_dy);
                            p2.vy = (short)(water_y + wave1_dy);
                            p2.vx = (short)(cur_x + wave1_dx);
                            p1.vx = (short)((cur_x - 0x100) - wave1_dx);
                            p2.vz = (short)((cur_z + 0x100) + wave1_dz);
                            p1.vz = (short)(cur_z - wave1_dz);
                        }
                    } else {
                        if ((short)(cur_z & 0x100) != 0) {
                            p2.vy = (short)(water_y - wave1_dy);
                            p1.vy = (short)(water_y + wave1_dy);
                            p2.vx = (short)(cur_x - wave1_dx);
                            p1.vx = (short)((cur_x - 0x100) + wave1_dx);
                            p2.vz = (short)((cur_z + 0x100) - wave1_dz);
                            p1.vz = (short)(cur_z + wave1_dz);
                        } else {
                            p0.vy = (short)(water_y - wave1_dy);
                            p3.vy = (short)(water_y + wave1_dy);
                            p0.vx = (short)(cur_x - wave1_dx);
                            p3.vx = (short)((cur_x - 0x100) + wave1_dx);
                            p0.vz = (short)(cur_z - wave1_dz);
                            p3.vz = (short)((cur_z + 0x100) + wave1_dz);
                        }
                    }

                    g_546b60[0] = p1;
                    g_546b60[1] = p2;
                    g_546b60[2] = p3;

                    fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60[0], &g_5d9418.x);
                    fn_425b80(&g_5d9418);
                    g_00546bae = (short)g_5d9418.z;
                    fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);

                    fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60[2], &g_5d9418.x);
                    fn_425b80(&g_5d9418);
                    g_00546bb2 = (short)g_5d9418.z;
                    fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);

                    fn_425bb0(&g_546b60[1], &g_546b96[1], &g_00546bb0);
                    g_546bb8 = g_5d9418.z / 4;

                    xy1_proj = svec_as_u32(&g_546b96[0]);
                    z1 = (int)g_00546bae;
                    z2 = (int)g_00546bb0;
                    z3 = (int)g_00546bb2;

                    prim->xy2 = svec_as_u32(&g_546b96[1]);
                    prim->xy3 = svec_as_u32(&g_546b96[2]);

                    if ((short)first_col != 0) {
                        if ((short)first_row != 0) {
                            g_546b60[0] = p0;
                            fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60[0], &g_5d9418.x);
                            g_5d9418.x += g_00546c38;
                            g_5d9418.y += g_00546c3c;
                            g_5d9418.z += g_00546c40;
                            g_00546bae = (short)g_5d9418.z;
                            fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
                            g_546bb8 = g_5d9418.z / 4;

                            prim->xy0 = svec_as_u32(&g_546b96[0]);
                            z0 = (int)g_00546bae;
                            row_saved_xy0 = prim->xy2;
                            row_saved_z0 = z2;
                        } else {
                            prim->xy0 = row_saved_xy0;
                            z0 = row_saved_z0;
                            row_saved_xy0 = prim->xy2;
                            row_saved_z0 = z2;
                        }
                    } else {
                        prim->xy0 = col_saved_xy0;
                        z0 = col_saved_z0;
                    }

                    col_saved_xy0 = xy1_proj;
                    col_saved_z0 = z1;
                    first_row = 0;
                    first_col = 0;
                    prim->xy1 = xy1_proj;

                    prim->rgb0 = water_fog_shade(base_col, z0);
                    prim->rgb1 = water_fog_shade(base_col, z1);
                    prim->rgb2 = water_fog_shade(base_col, z2);
                    prim->rgb3 = water_fog_shade(base_col, z3);

                    u_part = ((cur_x - ((int)(short)neg_cam_x >> 1)) * 0x2b) / 256 + uv1_u_off;
                    v_part = ((cur_z - ((int)(short)neg_cam_z >> 1)) * 0x2b) / 256 + uv1_v_off;
                    uv_off = ((u_part << 8) & 0x3f00) + (v_part & 0x3f);

                    prim->uv0_clut  = clut1_base + (uint32_t)uv_off;
                    prim->uv1_tpage = tpage_hi + (uint32_t)uv_off + 0x8040u;
                    prim->uv2       = (uint16_t)(uv_off - 0x5495);
                    prim->uv3       = (uint16_t)(uv_off - 0x7f95);

                    fn_454d20((void *)(uintptr_t)g_00a2d7c0, prim);
                    prim++;
                    prim_cnt++;
                }
            }
        }
    }

    /* ==================== Pass 2: Semi-transparent upper water layer ==================== */
    clut2_base = ((uint32_t)g_00a365f6 << 16) + 0xa380u;
    {
        int sh_a = ((int)fn_40d010(g_00a36624) * 80) >> 14;
        int sh_b = ((int)fn_40d010(g_00a36624 + 0x4000) * 80) >> 14;
        int sh_c = ((int)fn_40d010(g_00a36624 + 0xc000) * 80) >> 14;
        int sh_d = ((int)fn_40d010(g_00a36624 + 0x8000) * 80) >> 14;

        if (g_00a2f0c8 > 0) {
            int *rec = g_00a2f0e4;
            uint32_t row_saved_xy0 = 0;
            int row_saved_z0 = 0;
            uint32_t col_saved_xy0 = 0;
            int col_saved_z0 = 0;

            for (idx = 0; idx < g_00a2f0c8; idx++, rec += 2) {
                int x_start = rec[-1];
                int z_start = rec[0];
                int x_end = x_start - 0x200;
                int z_end = z_start + 0x200;
                int first_row = 1;
                int cur_z;

                for (cur_z = z_start; cur_z < z_end; cur_z += 0x100) {
                    int first_col = 1;
                    int cur_x;

                    for (cur_x = x_start; cur_x > x_end; cur_x -= 0x100) {
                        SVector p0, p1, p2, p3;
                        uint32_t xy1_proj;
                        int z0, z1, z2, z3;
                        int c0, c1, c2, c3;
                        uint32_t col0, col1, col2, col3;
                        int u_part, v_part, uv_off;

                        if (prim_cnt >= 0x3bf) {
                            goto done;
                        }

                        p0.vx = (short)cur_x;           p0.vy = (short)water_y; p0.vz = (short)cur_z;           p0.pad = 0;
                        p1.vx = (short)(cur_x - 0x100); p1.vy = (short)water_y; p1.vz = (short)cur_z;           p1.pad = 0;
                        p2.vx = (short)cur_x;           p2.vy = (short)water_y; p2.vz = (short)(cur_z + 0x100); p2.pad = 0;
                        p3.vx = (short)(cur_x - 0x100); p3.vy = (short)water_y; p3.vz = (short)(cur_z + 0x100); p3.pad = 0;

                        if ((short)(cur_x & 0x100) != 0) {
                            if ((short)(cur_z & 0x100) != 0) {
                                p3.vy = (short)(water_y - wave2_dy);
                                p0.vy = (short)(water_y + wave2_dy);
                                p0.vx = (short)(cur_x + wave2_dx);
                                p3.vx = (short)((cur_x - 0x100) - wave2_dx);
                                p0.vz = (short)(cur_z + wave2_dz);
                                p3.vz = (short)((cur_z + 0x100) - wave2_dz);
                                c0 = sh_d + 0x80;
                                c1 = sh_c + 0x80;
                                c2 = sh_b + 0x80;
                                c3 = sh_a + 0x80;
                            } else {
                                p1.vy = (short)(water_y - wave2_dy);
                                p2.vy = (short)(water_y + wave2_dy);
                                p2.vx = (short)(cur_x + wave2_dx);
                                p1.vx = (short)((cur_x - 0x100) - wave2_dx);
                                p2.vz = (short)((cur_z + 0x100) + wave2_dz);
                                p1.vz = (short)(cur_z - wave2_dz);
                                c0 = sh_b + 0x80;
                                c1 = sh_a + 0x80;
                                c2 = sh_d + 0x80;
                                c3 = sh_c + 0x80;
                            }
                        } else {
                            if ((short)(cur_z & 0x100) != 0) {
                                p2.vy = (short)(water_y - wave2_dy);
                                p1.vy = (short)(water_y + wave2_dy);
                                p2.vx = (short)(cur_x - wave2_dx);
                                p1.vx = (short)((cur_x - 0x100) + wave2_dx);
                                p2.vz = (short)((cur_z + 0x100) - wave2_dz);
                                p1.vz = (short)(cur_z + wave2_dz);
                                c0 = sh_c + 0x80;
                                c1 = sh_d + 0x80;
                                c2 = sh_a + 0x80;
                                c3 = sh_b + 0x80;
                            } else {
                                p0.vy = (short)(water_y - wave2_dy);
                                p3.vy = (short)(water_y + wave2_dy);
                                p0.vx = (short)(cur_x - wave2_dx);
                                p3.vx = (short)((cur_x - 0x100) + wave2_dx);
                                p0.vz = (short)(cur_z - wave2_dz);
                                p3.vz = (short)((cur_z + 0x100) + wave2_dz);
                                c0 = sh_a + 0x80;
                                c1 = sh_b + 0x80;
                                c2 = sh_c + 0x80;
                                c3 = sh_d + 0x80;
                            }
                        }

                        g_546b60[0] = p1;
                        g_546b60[1] = p2;
                        g_546b60[2] = p3;

                        fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60[0], &g_5d9418.x);
                        g_5d9418.x += g_00546c38;
                        g_5d9418.y += g_00546c3c;
                        g_5d9418.z += g_00546c40;
                        g_00546bae = (short)g_5d9418.z;
                        fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);

                        fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60[2], &g_5d9418.x);
                        fn_425b80(&g_5d9418);
                        g_00546bb2 = (short)g_5d9418.z;
                        fn_45ef80(&g_5d9418, &g_546b96[2], 1.0f);

                        fn_425bb0(&g_546b60[1], &g_546b96[1], &g_00546bb0);
                        g_546bb8 = g_5d9418.z / 4;

                        z1 = (int)g_00546bae;
                        z2 = (int)g_00546bb0;
                        z3 = (int)g_00546bb2;
                        xy1_proj = svec_as_u32(&g_546b96[0]);

                        prim->xy2 = svec_as_u32(&g_546b96[1]);
                        prim->xy3 = svec_as_u32(&g_546b96[2]);

                        if ((short)first_col != 0) {
                            if ((short)first_row != 0) {
                                g_546b60[0] = p0;
                                fn_40bd90(&g_546bd8, (Vec3s *)&g_546b60[0], &g_5d9418.x);
                                g_5d9418.x += g_00546c38;
                                g_5d9418.y += g_00546c3c;
                                g_5d9418.z += g_00546c40;
                                g_00546bae = (short)g_5d9418.z;
                                fn_45ef80(&g_5d9418, &g_546b96[0], 1.0f);
                                g_546bb8 = g_5d9418.z / 4;

                                prim->xy0 = svec_as_u32(&g_546b96[0]);
                                z0 = (int)g_00546bae;
                                row_saved_xy0 = prim->xy2;
                                row_saved_z0 = z2;
                            } else {
                                prim->xy0 = row_saved_xy0;
                                z0 = row_saved_z0;
                                row_saved_xy0 = prim->xy2;
                                row_saved_z0 = z2;
                            }
                        } else {
                            prim->xy0 = col_saved_xy0;
                            z0 = col_saved_z0;
                        }

                        first_row = 0;
                        first_col = 0;
                        col_saved_xy0 = xy1_proj;
                        col_saved_z0 = z1;
                        prim->xy1 = xy1_proj;

                        col0 = pack_gray_rgb(c0);
                        col1 = pack_gray_rgb(c1);
                        col2 = pack_gray_rgb(c2);
                        col3 = pack_gray_rgb(c3);

                        prim->rgb0 = water_fog_shade(col0, z0);
                        prim->rgb1 = water_fog_shade(col1, z1);
                        prim->rgb2 = water_fog_shade(col2, z2);
                        prim->rgb3 = water_fog_shade(col3, z3);
                        ((uint8_t *)prim)[7] = 0x3e;

                        u_part = uv2_u_off - (cur_x / 256) * 0x1d;
                        v_part = uv2_v_off - (cur_z / 256) * 0x1d;
                        uv_off = ((u_part << 8) & 0x3f00) + (v_part & 0x3f);

                        prim->uv0_clut  = clut2_base + (uint32_t)uv_off;
                        prim->uv1_tpage = tpage_hi + (uint32_t)uv_off + 0x8080u;
                        prim->uv2       = (uint16_t)(uv_off - 0x5c5d);
                        prim->uv3       = (uint16_t)(uv_off - 0x7f5d);

                        fn_454d20((void *)(uintptr_t)g_00a2d80c, prim);
                        prim++;
                        prim_cnt++;
                    }
                }
            }
        }
    }

done:
    g_00a2d7f0 = (int)(uintptr_t)prim;
    g_00a2d7d8 = prim_cnt;
}
