/*
 * m32/semantic/s_sw_rast.c -- Clean semantic C for the Kalisto software rasterizer
 *
 * Covers the TU083/TU084/TU088..TU099 functions needed on the native software (-PC) path:
 *   - t_486cd0 (0x00486cd0, TU083 INLINE_ASM_FISTP): scanline X-span builder
 *   - t_486da0 (0x00486da0, TU084 HAND_WRITTEN_ASM): flat-fill 16-bit span drawer
 *   - t_48dbd0 / t_48de10 (TU098/TU099 HAND_WRITTEN_ASM): affine opaque/colorkey textured spans
 *   - t_488e60 / t_489470 / t_489af0 / t_48a380 / t_48ac40 / t_48b32d /
 *     t_48bb60 / t_48c3f0 / t_48ccb0 / t_48d39d (TU088..TU097 HAND_WRITTEN_ASM):
 *     perspective opaque/colorkey/semi-transparent RGB565 & RGB555 textured spans
 *   - t_481c60 (0x00481c60, TU083 INLINE_ASM_FISTP): flat untextured poly submitter
 *   - t_482bf0 (0x00482bf0, TU083 INLINE_ASM_FISTP): textured flat-lit poly/sprite submitter
 */

#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef struct SwVert {
    float x;
    float y;
    float z;
    int iy;
    float u;
    float v;
    float c;
} SwVert;

typedef struct SwEdge {
    SwVert *v0;
    SwVert *v1;
    int dy_i;
    float prestep;
    float inv_dy;
} SwEdge;

typedef struct PoolVert {
    float x;      /* +0x00 */
    float y;      /* +0x04 */
    float z;      /* +0x08 */
    float f0c;    /* +0x0c */
    float f10;    /* +0x10 */
    float f14;    /* +0x14 */
    float u;      /* +0x18 */
    float v;      /* +0x1c */
    int clip;     /* +0x20 */
    int f24;      /* +0x24 */
} PoolVert;

typedef struct TpageSlot {
    void *tex_obj;
    int f04;
    int f08;
} TpageSlot;

typedef struct ClutSlot {
    uint8_t *base;
    int f04;
} ClutSlot;

/* Rasterizer shared globals (match src/g82/t_480790.c) */
extern float g_008d0f18;
extern float g_008d0f1c;
extern int g_008d0f20;
extern int g_008d0f24;
extern int g_008d0f28;
extern int g_008d0f30;
extern void *g_008d0f34;
extern int g_008d0f3c;
extern int g_008d0f40;
extern int g_008d0f44;
extern float g_008d0f4c;
extern float g_008d0f50;
extern int g_008d0f58;
extern SwEdge *g_008d0f5c;
extern int g_008d0f60;
extern float g_008d0f64;
extern float g_008d0f68;
extern float g_008d0f70;
extern float g_008d0f74;
extern int g_008d2f88;
extern int g_008d2f8c;
extern int g_008d2fa8;
extern float g_008d2fac;

/* Screen / texture / state globals */
extern int g_004b5c70;
extern int g_004b5c74;
extern int g_004b5c80;
extern int g_004b5c84;
extern TpageSlot *g_004c6584;
extern ClutSlot g_004c6920[];
extern int g_004d0560[];
extern int g_00510560;
extern int g_00510570;
extern int g_0051057c;
extern int g_00510580;
extern int g_007a0950;
extern void *g_007a09bc;
extern void *g_007bce50;
extern void *g_00a86160;
extern float g_004b5c8c;
extern float g_004b5c90;
extern const char g_004b5cf8[];
extern float g_00534a60;
extern float g_00534a64;
extern float g_00534a68;
extern PoolVert *g_005d9410;

/* Upstream clippers & edge walkers */
extern void *__fastcall fn_479eb0(void *a, void *b, float param);
extern void *__fastcall fn_47a100(void *a, void *b, float param);
extern int __fastcall fn_47a310(void *merge, PoolVert **arr, int n, float thr);
extern int __fastcall fn_47a450(void *out, void *from, void *to, int edge, int w, int h);
extern int __fastcall fn_47a6d0(void *out, void *from, void *to, int edge, int w, int h);
extern int __fastcall fn_47b010(void *out, void *from, void *to, int edge, int w, int h);
extern int __fastcall fn_47b1d0(int maxx, int maxy, PoolVert **arr, int count, void *outBuf);
extern void __fastcall fn_480790(void (__cdecl *draw_fn)(void), int uv_mask, SwVert **verts,
                                 void *tex_pixels, void *clut_ptr, void *surf);
extern void __fastcall fn_480ba0(void (__cdecl *draw_fn)(void), int uv_mask, SwVert **verts,
                                 void *tex_pixels, void *clut_ptr, void *surf);
extern void __fastcall fn_480f30(void (__cdecl *draw_fn)(void), int uv_mask, SwVert *verts,
                                 int count, void *tex_pixels, void *clut_ptr, void *surf);
extern void __fastcall fn_481440(SwVert *verts, int count, unsigned int color, void *surf);
extern unsigned int __fastcall fn_4819d0(unsigned char r, unsigned char g, unsigned char b);
extern int __fastcall fn_481bc0(PoolVert **pts, int count);
extern void __cdecl fn_45b2b0(int level, const char *fmt, ...);

static int g_tfe_no_jiggly = 0;

void tfe_no_jiggly_set_enabled(int enabled)
{
    g_tfe_no_jiggly = enabled ? 1 : 0;
}

int tfe_no_jiggly_is_enabled(void)
{
    return g_tfe_no_jiggly;
}

/* ==================== Per-pixel 3D Z-buffer (1/cam_z; larger = closer) ==================== */
int g_tfe_sw_prim_is_3d = 0;

static float *g_sw_zbuf = NULL;
static int g_sw_zbuf_w = 0;
static int g_sw_zbuf_h = 0;
static int g_sw_zbuf_cap = 0;
static int g_sw_zbuf_active = 0;
static int g_sw_ztest = 0; /* 0 = off (2D), 1 = 3D opaque/colorkey, 2 = 3D semi-transparent */
static float g_sw_aff_dz_dx = 0.0f;
static float g_sw_aff_dz_subx = 0.0f;

void tfe_sw_zbuf_begin(int w, int h)
{
    int need;
    if (w <= 0 || h <= 0) {
        g_sw_zbuf_active = 0;
        return;
    }
    need = w * h;
    if (need > g_sw_zbuf_cap) {
        float *nb = (float *)realloc(g_sw_zbuf, (size_t)need * sizeof(float));
        if (!nb) {
            g_sw_zbuf_active = 0;
            return;
        }
        g_sw_zbuf = nb;
        g_sw_zbuf_cap = need;
    }
    g_sw_zbuf_w = w;
    g_sw_zbuf_h = h;
    memset(g_sw_zbuf, 0, (size_t)need * sizeof(float));
    g_sw_zbuf_active = 1;
}

void tfe_sw_zbuf_clear(void)
{
    if (g_sw_zbuf_active && g_sw_zbuf != NULL && g_sw_zbuf_w > 0 && g_sw_zbuf_h > 0) {
        memset(g_sw_zbuf, 0, (size_t)g_sw_zbuf_w * (size_t)g_sw_zbuf_h * sizeof(float));
    }
}

void tfe_sw_zbuf_end(void)
{
    g_sw_zbuf_active = 0;
    g_sw_ztest = 0;
}

/* Distinguish genuine 3D primitives from 2D overlays (including --smooth replayed 2D prims
 * whose pool vertices already carry the raw-2D sentinel f14==1, f0c==x, f10==y). */
static inline int sw_zbuf_setup_prim(PoolVert *const *vlist, int nverts, int is_semi)
{
    int i, all_2d = 1;
    if (!g_sw_zbuf_active || !g_tfe_sw_prim_is_3d || nverts < 3) {
        return 0;
    }
    for (i = 0; i < nverts; i++) {
        const PoolVert *v = vlist[i];
        if (!(v->f14 == 1.0f && v->f0c == v->x && v->f10 == v->y)) {
            all_2d = 0;
            break;
        }
    }
    if (all_2d) {
        return 0;
    }
    return is_semi ? 2 : 1;
}

static inline void sw_aff_setup_z_dx(SwVert *const tri[3])
{
    int top_idx = 0, i, next, prev;
    float min_y = tri[0]->y;
    SwVert *v0, *v1, *v2;
    float dx1, dx2, dy1, dy2, dz1, dz2, area;
    if (g_sw_ztest == 0) {
        g_sw_aff_dz_dx = 0.0f;
        g_sw_aff_dz_subx = 0.0f;
        return;
    }
    for (i = 1; i < 3; i++) {
        if (tri[i]->y < min_y) {
            min_y = tri[i]->y;
            top_idx = i;
        }
    }
    next = (top_idx + 1 >= 3) ? 0 : (top_idx + 1);
    prev = (top_idx - 1 < 0) ? 2 : (top_idx - 1);
    v0 = tri[top_idx];
    v1 = tri[next];
    v2 = tri[prev];
    dy1 = v1->y - v0->y;
    dy2 = v2->y - v0->y;
    dx1 = v1->x - v0->x;
    dx2 = v2->x - v0->x;
    area = dx2 * dy1 - dx1 * dy2;
    if (fabsf(area) > 1e-6f) {
        dz1 = v1->z - v0->z;
        dz2 = v2->z - v0->z;
        g_sw_aff_dz_dx = -((dy1 * dz2 - dz1 * dy2) / area);
        g_sw_aff_dz_subx = g_sw_aff_dz_dx * (1.0f / 65536.0f);
    } else {
        g_sw_aff_dz_dx = 0.0f;
        g_sw_aff_dz_subx = 0.0f;
    }
}

static inline int round_nearest(float f)
{
    return (int)lrintf(f);
}

/* ==================== 0x00486cd0: Edge X-span builder ==================== */
void __cdecl t_486cd0(SwEdge *left, SwEdge *right)
{
    int *p = (int *)g_008d0f34;
    SwEdge *e;

    for (e = left; e->v0 != NULL; e++) {
        float x0 = e->v0->x * 65536.0f;
        float x1 = e->v1->x * 65536.0f;
        float dx_f = (x1 - x0) * e->inv_dy;
        int dx = round_nearest(dx_f);
        int x = round_nearest(x0 + dx_f * e->prestep);
        int n = e->dy_i;
        while (n-- > 0) {
            *p = x >> 16;
            x += dx;
            p += 2;
        }
    }

    p = (int *)g_008d0f34 + 1;
    for (e = right; e->v0 != NULL; e++) {
        float x0 = e->v0->x * 65536.0f;
        float x1 = e->v1->x * 65536.0f;
        float dx_f = (x1 - x0) * e->inv_dy;
        int dx = round_nearest(dx_f);
        int x = round_nearest(x0 + dx_f * e->prestep);
        int n = e->dy_i;
        while (n-- > 0) {
            *p = x;
            x += dx;
            p += 2;
        }
    }
}

/* ==================== 0x00486da0: Flat-fill 16-bit span drawer ==================== */
void __cdecl t_486da0(void)
{
    uint16_t col = (uint16_t)g_008d2f8c;
    int pitch = g_008d0f58;
    uint8_t *row = (uint8_t *)(uintptr_t)g_008d2f88 + (g_008d0f3c - 1) * pitch;
    int count = g_008d0f40;
    int *span = (int *)g_008d0f34;

    while (count-- > 0) {
        int x_left = span[0];
        int x_right = (int)((uint32_t)span[1] >> 16);
        span += 2;
        row += pitch;
        if (x_right > x_left) {
            uint16_t *dst = (uint16_t *)row;
            int x;
            for (x = x_left; x < x_right; x++) {
                dst[x] = col;
            }
        }
    }
    g_008d0f34 = span;
    g_008d2f88 = (int)(uintptr_t)row;
}

/* ==================== Blend helpers for 16-bit RGB565 / RGB555 ==================== */
static inline uint16_t blend_50_565(uint16_t bg, uint16_t fg)
{
    return (uint16_t)(((bg & 0xf7deu) >> 1) + ((fg & 0xf7deu) >> 1));
}
static inline uint16_t blend_add_565(uint16_t bg, uint16_t fg)
{
    uint32_t r = ((bg >> 11) & 31u) + ((fg >> 11) & 31u);
    uint32_t g = ((bg >> 5) & 63u) + ((fg >> 5) & 63u);
    uint32_t b = (bg & 31u) + (fg & 31u);
    if (r > 31u) r = 31u;
    if (g > 63u) g = 63u;
    if (b > 31u) b = 31u;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static inline uint16_t blend_sub_565(uint16_t bg, uint16_t fg)
{
    int r = (int)((bg >> 11) & 31u) - (int)((fg >> 11) & 31u);
    int g = (int)((bg >> 5) & 63u) - (int)((fg >> 5) & 63u);
    int b = (int)(bg & 31u) - (int)(fg & 31u);
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static inline uint16_t blend_50_555(uint16_t bg, uint16_t fg)
{
    return (uint16_t)(((bg & 0x7bdefu) >> 1) + ((fg & 0x7bdefu) >> 1));
}
static inline uint16_t blend_add_555(uint16_t bg, uint16_t fg)
{
    uint32_t r = ((bg >> 10) & 31u) + ((fg >> 10) & 31u);
    uint32_t g = ((bg >> 5) & 31u) + ((fg >> 5) & 31u);
    uint32_t b = (bg & 31u) + (fg & 31u);
    if (r > 31u) r = 31u;
    if (g > 31u) g = 31u;
    if (b > 31u) b = 31u;
    return (uint16_t)((r << 10) | (g << 5) | b);
}
static inline uint16_t blend_sub_555(uint16_t bg, uint16_t fg)
{
    int r = (int)((bg >> 10) & 31u) - (int)((fg >> 10) & 31u);
    int g = (int)((bg >> 5) & 31u) - (int)((fg >> 5) & 31u);
    int b = (int)(bg & 31u) - (int)(fg & 31u);
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    return (uint16_t)((r << 10) | (g << 5) | b);
}

/* ==================== Affine textured span drawers (0x48dbd0 / 0x48de10) ==================== */
static void sw_draw_affine_tex(int transparent)
{
    uint32_t uv_step = (((uint32_t)g_008d0f44 & 0xffffu) << 16) | ((uint32_t)g_008d0f30 & 0xffffu);
    uint32_t uv_mask = (uint32_t)g_008d0f60;
    const uint8_t *tex = (const uint8_t *)(uintptr_t)g_008d0f28;
    const uint32_t *clut = (const uint32_t *)(uintptr_t)g_008d0f20;
    int pitch = g_008d0f58;
    int y = g_008d0f3c - 1;
    uint8_t *row = (uint8_t *)(uintptr_t)g_008d2f88 + y * pitch;
    int *span = (int *)g_008d0f34;
    SwEdge *e = g_008d0f5c;
    int ztest = g_sw_ztest;

    g_008d2fa8 = (int)uv_step;

    for (; e->v0 != NULL; e++) {
        float u_dy = (e->v1->u - e->v0->u) * e->inv_dy;
        float v_dy = (e->v1->v - e->v0->v) * e->inv_dy;
        float z_dy = ztest ? ((e->v1->z - e->v0->z) * e->inv_dy) : 0.0f;
        float u = e->v0->u + u_dy * e->prestep;
        float v = e->v0->v + v_dy * e->prestep;
        float z = ztest ? (e->v0->z + z_dy * e->prestep) : 0.0f;
        int n = e->dy_i;

        while (n-- > 0) {
            int x_left = span[0];
            int x_right_fp = span[1];
            uint32_t sub_x = (uint32_t)(x_right_fp & 0xffff);
            int u0 = round_nearest(u + (float)sub_x * g_008d0f18);
            int v0 = round_nearest(v + (float)sub_x * g_008d0f1c);
            float cz = ztest ? (z + (float)sub_x * g_sw_aff_dz_subx) : 0.0f;
            int x_right = x_right_fp >> 16;
            int len = x_right - x_left;

            span += 2;
            row += pitch;
            y++;
            u += u_dy;
            v += v_dy;
            z += z_dy;

            if (len > 0) {
                uint32_t uv = (((uint32_t)v0 & 0xffffu) << 16) | ((uint32_t)u0 & 0xffffu);
                uint16_t *dst = (uint16_t *)row + x_right;
                float *zdst = (ztest && g_sw_zbuf != NULL &&
                               (unsigned)y < (unsigned)g_sw_zbuf_h &&
                               x_left >= 0 && x_right <= g_sw_zbuf_w)
                              ? (g_sw_zbuf + y * g_sw_zbuf_w + x_right) : NULL;
                while (len-- > 0) {
                    uint32_t idx, col;
                    dst--;
                    if (zdst != NULL) {
                        zdst--;
                        if (!(cz >= *zdst * 0.999f)) {
                            uv += uv_step;
                            cz += g_sw_aff_dz_dx;
                            continue;
                        }
                    }
                    idx = (((uv >> 16) & 0xff00u) | ((uv >> 8) & 0x00ffu)) & uv_mask;
                    col = clut[tex[idx]];
                    if (!transparent || col != 0u) {
                        *dst = (uint16_t)col;
                        if (zdst != NULL && cz > *zdst) *zdst = cz;
                    }
                    uv += uv_step;
                    cz += g_sw_aff_dz_dx;
                }
            }
        }
    }
    g_008d0f5c = e + 1;
    g_008d0f34 = span;
    g_008d2f88 = (int)(uintptr_t)row;
}

void __cdecl t_48dbd0(void) { sw_draw_affine_tex(0); }
void __cdecl t_48de10(void) { sw_draw_affine_tex(1); }

/* ==================== Perspective textured span drawers (TU088..TU097) ==================== */
enum {
    PERSP_OPAQUE = 0,
    PERSP_TRANS  = 1,
    PERSP_B50_OP = 2,
    PERSP_B50_TR = 3,
    PERSP_ADD    = 4,
    PERSP_SUB    = 5
};

static void sw_draw_persp_tex(int mode, int is555)
{
    uint32_t uv_mask = (uint32_t)g_008d0f60;
    const uint8_t *tex = (const uint8_t *)(uintptr_t)g_008d0f28;
    const uint32_t *clut = (const uint32_t *)(uintptr_t)g_008d0f20;
    int pitch = g_008d0f58;
    int *span = (int *)g_008d0f34;
    SwEdge *e = g_008d0f5c;
    int start_y = (g_tfe_no_jiggly && e != NULL && e->v0 != NULL) ? e->v0->iy : g_008d0f3c;
    int y = start_y - 1;
    uint8_t *row = (uint8_t *)(uintptr_t)g_008d2f88 + y * pitch;
    int ztest = g_sw_ztest;
    float ztol = (ztest == 1) ? 0.999f : 0.985f;

    for (; e->v0 != NULL; e++) {
        float u_dy = (e->v1->u - e->v0->u) * e->inv_dy;
        float v_dy = (e->v1->v - e->v0->v) * e->inv_dy;
        float z_dy = (e->v1->z - e->v0->z) * e->inv_dy;
        float u = e->v0->u + u_dy * e->prestep;
        float v = e->v0->v + v_dy * e->prestep;
        float z = e->v0->z + z_dy * e->prestep;
        int n = e->dy_i;

        while (n-- > 0) {
            int x_left = span[0];
            int x_right_fp = span[1];
            uint32_t sub_x = (uint32_t)(x_right_fp & 0xffff);
            float cu = u + (float)sub_x * g_008d0f64;
            float cv = v + (float)sub_x * g_008d0f70;
            float cz = z + (float)sub_x * g_008d0f4c;
            int x_right = x_right_fp >> 16;
            int len = x_right - x_left;

            span += 2;
            row += pitch;
            y++;
            u += u_dy;
            v += v_dy;
            z += z_dy;

            if (len > 0) {
                uint16_t *dst = (uint16_t *)row + x_right;
                float *zdst = (ztest && g_sw_zbuf != NULL &&
                               (unsigned)y < (unsigned)g_sw_zbuf_h &&
                               x_left >= 0 && x_right <= g_sw_zbuf_w)
                              ? (g_sw_zbuf + y * g_sw_zbuf_w + x_right) : NULL;
                while (len-- > 0) {
                    float inv_z;
                    uint32_t iu, iv, idx, col;
                    uint16_t fg;
                    int wrote = 0;
                    dst--;
                    if (zdst != NULL) {
                        zdst--;
                        if (!(cz >= *zdst * ztol)) {
                            cu += g_008d0f68;
                            cv += g_008d0f74;
                            cz += g_008d0f50;
                            continue;
                        }
                    }
                    inv_z = (cz != 0.0f) ? (1.0f / cz) : 0.0f;
                    iu = ((uint32_t)round_nearest(cu * inv_z) >> 16) & 0xffu;
                    iv = ((uint32_t)round_nearest(cv * inv_z) >> 16) & 0xffu;
                    idx = ((iv << 8) | iu) & uv_mask;
                    col = clut[tex[idx]];
                    fg = (uint16_t)col;
                    switch (mode) {
                    case PERSP_OPAQUE:
                        *dst = fg; wrote = 1;
                        break;
                    case PERSP_TRANS:
                        if (col != 0u) { *dst = fg; wrote = 1; }
                        break;
                    case PERSP_B50_OP:
                        *dst = is555 ? blend_50_555(*dst, fg) : blend_50_565(*dst, fg); wrote = 1;
                        break;
                    case PERSP_B50_TR:
                        if (col != 0u) { *dst = is555 ? blend_50_555(*dst, fg) : blend_50_565(*dst, fg); wrote = 1; }
                        break;
                    case PERSP_ADD:
                        if (col != 0u) { *dst = is555 ? blend_add_555(*dst, fg) : blend_add_565(*dst, fg); wrote = 1; }
                        break;
                    case PERSP_SUB:
                        if (col != 0u) { *dst = is555 ? blend_sub_555(*dst, fg) : blend_sub_565(*dst, fg); wrote = 1; }
                        break;
                    }
                    if (wrote && zdst != NULL && ztest == 1 && cz > *zdst) {
                        *zdst = cz;
                    }
                    cu += g_008d0f68;
                    cv += g_008d0f74;
                    cz += g_008d0f50;
                }
            }
        }
    }
    g_008d0f5c = e + 1;
    g_008d0f34 = span;
    g_008d2f88 = (int)(uintptr_t)row;
}

void __cdecl t_488e60(void) { sw_draw_persp_tex(PERSP_OPAQUE, 0); }
void __cdecl t_489470(void) { sw_draw_persp_tex(PERSP_TRANS, 0); }
void __cdecl t_48bb60(void) { sw_draw_persp_tex(PERSP_ADD, 0); }
void __cdecl t_48c3f0(void) { sw_draw_persp_tex(PERSP_SUB, 0); }
void __cdecl t_48ccb0(void) { sw_draw_persp_tex(PERSP_B50_OP, 0); }
void __cdecl t_48d39d(void) { sw_draw_persp_tex(PERSP_B50_TR, 0); }
void __cdecl t_489af0(void) { sw_draw_persp_tex(PERSP_ADD, 1); }
void __cdecl t_48a380(void) { sw_draw_persp_tex(PERSP_SUB, 1); }
void __cdecl t_48ac40(void) { sw_draw_persp_tex(PERSP_B50_OP, 1); }
void __cdecl t_48b32d(void) { sw_draw_persp_tex(PERSP_B50_TR, 1); }

/* ==================== 0x00481c60: Flat untextured poly submitter ==================== */
int __fastcall t_481c60(uint8_t *prim, int nverts, int unused_arg)
{
    PoolVert *vlist[24];
    PoolVert clip_buf[24];
    SwVert out[24];
    int i, near_cnt = 0;
    int and_clip = -1, or_clip = 0;
    unsigned int col;
    (void)unused_arg;

    vlist[0] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x08) ^ 0xa5a5a5a5u);
    vlist[1] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x0c) ^ 0xa5a5a5a5u);
    if (nverts == 3) {
        vlist[2] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x10) ^ 0xa5a5a5a5u);
    } else {
        vlist[2] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x14) ^ 0xa5a5a5a5u);
        vlist[3] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x10) ^ 0xa5a5a5a5u);
    }

    for (i = 0; i < nverts; i++) {
        if (vlist[i]->f14 <= 0.5f) near_cnt++;
    }
    if (near_cnt == nverts) return 0;
    if (near_cnt != 0) {
        nverts = fn_47a310((void *)&fn_47a100, vlist, nverts, 0.5f);
    }

    for (i = 0; i < nverts; i++) {
        and_clip &= vlist[i]->clip;
        or_clip |= vlist[i]->clip;
    }
    if (and_clip != 0) return 0;
    if (or_clip != 0) {
        g_007bce50 = (void *)&fn_47b010;
        nverts = fn_47b1d0(g_004b5c70, g_004b5c74, vlist, nverts, clip_buf);
        if (nverts < 3) return 0;
    }

    if (g_00510560 != 0) {
        fn_481bc0(vlist, nverts);
        return 0;
    }

    for (i = 0; i < nverts; i++) {
        out[i].x = vlist[i]->x;
        out[i].y = vlist[i]->y;
        out[i].iy = round_nearest(vlist[i]->y - 0.5f);
    }

    col = fn_4819d0(prim[4], prim[5], prim[6]);
    fn_481440(out, nverts, col, g_007a09bc);
    g_00510570++;
    return 1;
}

/* ==================== 0x00482bf0: Textured flat-lit poly/sprite submitter ==================== */
/* PC.EXE's original SW rasterizer collapses prim[4..6] (PS1 R,G,B where 0x80 = 1.0x)
 * to a single grayscale shade index, dropping vertex/font hue that D3D preserves.
 * Keep exact grayscale slice lookup for raw or neutral quads, and modulate slice 0x10
 * per channel when R/G/B differ so fonts and colored tinted quads keep their hue. */
static uint8_t *sw_select_clut(uint32_t tinted[16], uint8_t *clut_base,
                               const uint8_t *prim, int shade, int is565, int half_tint)
{
    const uint32_t *src;
    unsigned int mr, mg, mb;
    int i;

    if ((prim[7] & 1u) != 0u || (prim[4] == prim[5] && prim[5] == prim[6])) {
        return clut_base + (shade << 6);
    }

    mr = prim[4];
    mg = prim[5];
    mb = prim[6];
    if (half_tint) {
        mr >>= 1;
        mg >>= 1;
        mb >>= 1;
    }

    src = (const uint32_t *)(clut_base + (0x10 << 6));
    for (i = 0; i < 16; i++) {
        uint32_t v = src[i];
        unsigned int px, r, g, b;
        if (v == 0u) {
            tinted[i] = 0u;
            continue;
        }
        px = v & 0xffffu;
        if (is565) {
            r = ((px >> 11) & 0x1fu) * mr >> 7;
            g = ((px >> 5) & 0x3fu) * mg >> 7;
            b = (px & 0x1fu) * mb >> 7;
            if (r > 0x1fu) r = 0x1fu;
            if (g > 0x3fu) g = 0x3fu;
            if (b > 0x1fu) b = 0x1fu;
            if (g < 1u) g = 1u; /* match t_481a50 colorkey avoidance */
            px = (r << 11) | (g << 5) | b;
        } else {
            r = ((px >> 10) & 0x1fu) * mr >> 7;
            g = ((px >> 5) & 0x1fu) * mg >> 7;
            b = (px & 0x1fu) * mb >> 7;
            if (r > 0x1fu) r = 0x1fu;
            if (g > 0x1fu) g = 0x1fu;
            if (b > 0x1fu) b = 0x1fu;
            if (g < 1u) g = 1u;
            px = (r << 10) | (g << 5) | b;
        }
        tinted[i] = px * 0x10001u;
    }
    return (uint8_t *)tinted;
}

int __fastcall t_482bf0(uint8_t *prim, int nverts, int unused_arg)
{
    PoolVert *vlist[24];
    PoolVert clip_buf[24];
    SwVert out[24];
    int i, near_cnt = 0;
    int use_affine, ztest_mode;
    (void)unused_arg;

    vlist[0] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x08) ^ 0xa5a5a5a5u);
    vlist[1] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x10) ^ 0xa5a5a5a5u);
    if (nverts == 3) {
        vlist[2] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x18) ^ 0xa5a5a5a5u);
    } else {
        vlist[2] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x20) ^ 0xa5a5a5a5u);
        vlist[3] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x18) ^ 0xa5a5a5a5u);
    }
    ztest_mode = sw_zbuf_setup_prim(vlist, nverts, (prim[7] & 2u) != 0u);

    vlist[0]->u = (float)prim[0x0c] + 0.5f - (float)g_0051057c;
    vlist[0]->v = (float)prim[0x0d] + 0.5f - (float)g_00510580;
    vlist[1]->u = (float)prim[0x14] + 0.5f - (float)g_0051057c;
    vlist[1]->v = (float)prim[0x15] + 0.5f - (float)g_00510580;
    if (nverts == 3) {
        vlist[2]->u = (float)prim[0x1c] + 0.5f - (float)g_0051057c;
        vlist[2]->v = (float)prim[0x1d] + 0.5f - (float)g_00510580;
    } else {
        vlist[2]->u = (float)prim[0x24] + 0.5f - (float)g_0051057c;
        vlist[2]->v = (float)prim[0x25] + 0.5f - (float)g_00510580;
        vlist[3]->u = (float)prim[0x1c] + 0.5f - (float)g_0051057c;
        vlist[3]->v = (float)prim[0x1d] + 0.5f - (float)g_00510580;
    }

    for (i = 0; i < nverts; i++) {
        if (vlist[i]->f14 <= 0.5f) near_cnt++;
    }
    if (near_cnt == nverts) return 0;
    if (near_cnt != 0) {
        nverts = fn_47a310((void *)&fn_479eb0, vlist, nverts, 0.5f);
    }

    use_affine = (g_007a0950 != 2);
    if (!use_affine && g_tfe_no_jiggly && (prim[7] & 2u) == 0u && nverts > 0) {
        int flat_z = 1;
        float z0 = vlist[0]->z;
        for (i = 1; i < nverts; i++) {
            if (vlist[i]->z != z0) {
                flat_z = 0;
                break;
            }
        }
        if (flat_z) use_affine = 1;
    }
    if (use_affine && (prim[7] & 2u) == 0u) {
        /* Affine path */
        int and_clip = -1, or_clip = 0;
        void *tex_obj;
        uint8_t *tex_pixels;
        int clut_idx;
        uint8_t *clut_base;
        int uv_mask, shade;
        void (__cdecl *draw_fn)(void);

        for (i = 0; i < nverts; i++) {
            and_clip &= vlist[i]->clip;
            or_clip |= vlist[i]->clip;
        }
        if (and_clip != 0) return 0;
        if (or_clip != 0) {
            g_007bce50 = (void *)&fn_47a450;
            nverts = fn_47b1d0(g_004b5c70, g_004b5c74, vlist, nverts, clip_buf);
            if (nverts < 3) return 0;
        }
        if (g_00510560 != 0) {
            fn_481bc0(vlist, nverts);
            return 0;
        }

        tex_obj = g_004c6584[prim[0x16] & 0x1fu].tex_obj;
        if (!tex_obj) return 0;
        tex_pixels = *(uint8_t **)((uint8_t *)tex_obj + 0x0c) + (g_00510580 << 8) + g_0051057c;

        clut_idx = g_004d0560[*(uint16_t *)(prim + 0x0e)];
        if (clut_idx == -1) return 0;
        clut_base = g_004c6920[clut_idx].base;
        if (!clut_base) return 0;

        for (i = 0; i < nverts; i++) {
            out[i].x = vlist[i]->x;
            out[i].y = vlist[i]->y;
            out[i].z = vlist[i]->z;
            out[i].iy = round_nearest(vlist[i]->y - 0.5f);
            out[i].u = vlist[i]->u * 256.0f;
            out[i].v = vlist[i]->v * 256.0f;
        }

        uv_mask = (g_004b5c84 << 8) + g_004b5c80 - 0x101;
        g_00510570++;

        if (prim[7] & 1u) {
            shade = 0x10;
        } else {
            shade = (int)(((float)prim[4] + (float)prim[5] + (float)prim[6]) * (1.0f / 24.0f)) & 0xff;
        }
        {
            uint32_t tinted[16];
            int is565 = (g_00a86160 != NULL && *(int *)((uint8_t *)g_00a86160 + 0x2c) != 4);
            uint8_t *clut_ptr = sw_select_clut(tinted, clut_base, prim, shade, is565, 0);
            draw_fn = (*(int *)(clut_base + 0xa04) != 0) ? t_48de10 : t_48dbd0;
            g_sw_ztest = ztest_mode;
            for (i = 1; i <= nverts - 2; i++) {
                SwVert *tri[3];
                tri[0] = &out[0];
                tri[1] = &out[i];
                tri[2] = &out[i + 1];
                sw_aff_setup_z_dx(tri);
                fn_480ba0(draw_fn, uv_mask, tri, tex_pixels, clut_ptr, g_007a09bc);
            }
            g_sw_ztest = 0;
        }
        return 1;
    } else {
        /* Perspective / semi-transparent path */
        int and_clip = -1, or_clip = 0;
        void *tex_obj;
        uint8_t *tex_pixels;
        int clut_idx;
        uint8_t *clut_base;
        int uv_mask, shade;
        void (__cdecl *draw_fn)(void) = t_488e60;

        for (i = 0; i < nverts; i++) {
            vlist[i]->u *= vlist[i]->z;
            vlist[i]->v *= vlist[i]->z;
            and_clip &= vlist[i]->clip;
            or_clip |= vlist[i]->clip;
        }
        if (and_clip != 0) return 0;
        if (or_clip != 0) {
            g_007bce50 = (void *)&fn_47a6d0;
            nverts = fn_47b1d0(g_004b5c70, g_004b5c74, vlist, nverts, clip_buf);
            if (nverts < 3) return 0;
        }
        if (g_00510560 != 0) {
            fn_481bc0(vlist, nverts);
            return 0;
        }

        tex_obj = g_004c6584[prim[0x16] & 0x1fu].tex_obj;
        if (!tex_obj) return 0;
        tex_pixels = *(uint8_t **)((uint8_t *)tex_obj + 0x0c) + (g_00510580 << 8) + g_0051057c;

        clut_idx = g_004d0560[*(uint16_t *)(prim + 0x0e)];
        if (clut_idx == -1) return 0;
        clut_base = g_004c6920[clut_idx].base;
        if (!clut_base) return 0;

        if (prim[7] & 1u) {
            shade = 0x10;
        } else {
            shade = (int)(((float)prim[4] + (float)prim[5] + (float)prim[6]) * (1.0f / 24.0f)) & 0xff;
        }

        for (i = 0; i < nverts; i++) {
            out[i].x = vlist[i]->x;
            out[i].y = vlist[i]->y;
            out[i].z = vlist[i]->z;
            out[i].iy = round_nearest(vlist[i]->y - 0.5f);
            out[i].u = vlist[i]->u * 65536.0f;
            out[i].v = vlist[i]->v * 65536.0f;
        }

        uv_mask = (g_004b5c84 << 8) + g_004b5c80 - 0x101;
        g_00510570++;

        {
            uint32_t tinted[16];
            int is565 = (g_00a86160 != NULL && *(int *)((uint8_t *)g_00a86160 + 0x2c) != 4);
            int half_tint = 0;
            uint8_t *clut_ptr;

            if (prim[7] & 2u) {
                int abr = (prim[0x16] >> 5) & 3;
                int has_tr = (*(int *)(clut_base + 0xa04) != 0);
                if (abr == 3) half_tint = 1;
                if (is565) {
                    switch (abr) {
                    case 0: draw_fn = has_tr ? t_48d39d : t_48ccb0; break;
                    case 1: draw_fn = t_48bb60; break;
                    case 2: draw_fn = t_48c3f0; break;
                    case 3: shade >>= 1; draw_fn = t_48bb60; break;
                    }
                } else {
                    switch (abr) {
                    case 0: draw_fn = has_tr ? t_48b32d : t_48ac40; break;
                    case 1: draw_fn = t_489af0; break;
                    case 2: draw_fn = t_48a380; break;
                    case 3: shade >>= 1; draw_fn = t_489af0; break;
                    }
                }
            } else {
                draw_fn = (*(int *)(clut_base + 0xa04) != 0) ? t_489470 : t_488e60;
            }

            clut_ptr = sw_select_clut(tinted, clut_base, prim, shade, is565, half_tint);
            g_sw_ztest = ztest_mode;
            for (i = 1; i <= nverts - 2; i++) {
                SwVert tri[3];
                tri[0] = out[0];
                tri[1] = out[i];
                tri[2] = out[i + 1];
                fn_480f30(draw_fn, uv_mask, tri, 3, tex_pixels, clut_ptr, g_007a09bc);
            }
            g_sw_ztest = 0;
        }
        return 1;
    }
}

/* ==================== TU032 RGB-interpolating 3D/2D clippers ==================== */
static inline uint8_t clamp_u8_f(float v)
{
    int i = round_nearest(v);
    if (i < 0) return 0;
    if (i > 255) return 255;
    return (uint8_t)i;
}

static inline void interp_rgb_t(PoolVert *out, const PoolVert *a, const PoolVert *b, float t)
{
    const uint8_t *ca = (const uint8_t *)&a->f24;
    const uint8_t *cb = (const uint8_t *)&b->f24;
    uint8_t *co = (uint8_t *)&out->f24;
    co[0] = clamp_u8_f((float)ca[0] + ((float)cb[0] - (float)ca[0]) * t);
    co[1] = clamp_u8_f((float)ca[1] + ((float)cb[1] - (float)ca[1]) * t);
    co[2] = clamp_u8_f((float)ca[2] + ((float)cb[2] - (float)ca[2]) * t);
    co[3] = ca[3];
}

/* 0x00479c50: Near-plane 3D edge clipper with U/V + RGB interpolation */
PoolVert *__fastcall t_479c50(PoolVert *a, PoolVert *b, float param)
{
    float d = b->f14 - a->f14;
    float t = (d != 0.0f) ? ((param - a->f14) / d) : 0.0f;
    float wx = a->f0c + (b->f0c - a->f0c) * t;
    float wy = a->f10 + (b->f10 - a->f10) * t;
    float u = a->u + (b->u - a->u) * t;
    float v = a->v + (b->v - a->v) * t;
    float q = g_00534a60 / param;
    float sx = q * wx * g_004b5c8c + g_00534a64;
    float sy = q * wy * g_004b5c90 + g_00534a68;
    float c0 = (a->f14 != 0.0f && g_00534a60 != 0.0f) ? (a->z / (g_00534a60 / a->f14)) : 1.0f;
    float clip_z = c0 * q;
    int cx, cy;
    PoolVert *dst;

    if (g_005d9410 >= (PoolVert *)&g_005d9410) {
        fn_45b2b0(0, g_004b5cf8);
    }
    dst = g_005d9410++;
    dst->x = sx;
    dst->y = sy;
    dst->f0c = wx;
    dst->f10 = wy;
    dst->f14 = param;
    dst->z = (clip_z == 0.0f) ? 1.0f : clip_z;
    dst->u = u;
    dst->v = v;
    cx = (sx < 0.0f) ? 1 : ((sx > (float)g_004b5c70) ? 2 : 0);
    cy = (sy < 0.0f) ? 4 : ((sy > (float)g_004b5c74) ? 8 : 0);
    dst->clip = cx | cy;
    interp_rgb_t(dst, a, b, t);
    return dst;
}

static float clip2d_edge_t(PoolVert *out, const PoolVert *from, const PoolVert *to,
                           int edge, int width, int height)
{
    float t = 0.0f;
    switch (edge) {
    case 1:
        t = (to->x != from->x) ? ((from->x - 0.0f) / (to->x - from->x)) : 0.0f;
        out->x = 0.0f;
        out->y = from->y - (to->y - from->y) * t;
        break;
    case 2:
        t = (to->x != from->x) ? ((from->x - (float)width) / (to->x - from->x)) : 0.0f;
        out->x = (float)width;
        out->y = from->y - (to->y - from->y) * t;
        break;
    case 4:
        t = (to->y != from->y) ? ((from->y - 0.0f) / (to->y - from->y)) : 0.0f;
        out->x = from->x - (to->x - from->x) * t;
        out->y = 0.0f;
        break;
    case 8:
        t = (to->y != from->y) ? ((from->y - (float)height) / (to->y - from->y)) : 0.0f;
        out->x = from->x - (to->x - from->x) * t;
        out->y = (float)height;
        break;
    }
    return t;
}

static int clip2d_finish_flags(PoolVert *out, int width, int height)
{
    int fx = (out->x < 0.0f) ? 1 : ((out->x > (float)width) ? 2 : 0);
    int fy = (out->y < 0.0f) ? 4 : ((out->y > (float)height) ? 8 : 0);
    out->clip = fx | fy;
    return fy;
}

/* 0x0047a8e0: 2D viewport clipper (perspective-correct U/V + RGB; for affine PolyGT) */
int __fastcall t_47a8e0(PoolVert *out, PoolVert *from, PoolVert *to, int edge, int width, int height)
{
    float t = clip2d_edge_t(out, from, to, edge, width, height);
    float oz = from->z - (to->z - from->z) * t;
    out->z = oz;
    if (oz != 0.0f) {
        out->u = (from->u * from->z - (to->u * to->z - from->u * from->z) * t) / oz;
        out->v = (from->v * from->z - (to->v * to->z - from->v * from->z) * t) / oz;
    } else {
        out->u = from->u - (to->u - from->u) * t;
        out->v = from->v - (to->v - from->v) * t;
    }
    interp_rgb_t(out, from, to, -t);
    return clip2d_finish_flags(out, width, height);
}

/* 0x0047ab70: 2D viewport clipper (linear U/V + RGB; for perspective-premultiplied PolyGT) */
int __fastcall t_47ab70(PoolVert *out, PoolVert *from, PoolVert *to, int edge, int width, int height)
{
    float t = clip2d_edge_t(out, from, to, edge, width, height);
    out->z = from->z - (to->z - from->z) * t;
    out->u = from->u - (to->u - from->u) * t;
    out->v = from->v - (to->v - from->v) * t;
    interp_rgb_t(out, from, to, -t);
    return clip2d_finish_flags(out, width, height);
}

/* 0x0047ade0: 2D viewport clipper (Z + RGB only; for Gouraud untextured PolyG) */
int __fastcall t_47ade0(PoolVert *out, PoolVert *from, PoolVert *to, int edge, int width, int height)
{
    float t = clip2d_edge_t(out, from, to, edge, width, height);
    out->z = from->z - (to->z - from->z) * t;
    interp_rgb_t(out, from, to, -t);
    return clip2d_finish_flags(out, width, height);
}

/* ==================== Gouraud textured span drawers (0x487750..0x488560) ==================== */
static void sw_draw_affine_gouraud_tex(int transparent)
{
    uint32_t uv_step = (((uint32_t)g_008d0f44 & 0xffffu) << 16) | ((uint32_t)g_008d0f30 & 0xffffu);
    int c_step = g_008d0f24;
    uint32_t uv_mask = (uint32_t)g_008d0f60;
    const uint8_t *tex = (const uint8_t *)(uintptr_t)g_008d0f28;
    const uint32_t *clut = (const uint32_t *)(uintptr_t)g_008d0f20;
    int pitch = g_008d0f58;
    int y = g_008d0f3c - 1;
    uint8_t *row = (uint8_t *)(uintptr_t)g_008d2f88 + y * pitch;
    int *span = (int *)g_008d0f34;
    SwEdge *e = g_008d0f5c;
    int ztest = g_sw_ztest;

    g_008d2fa8 = (int)uv_step;

    for (; e->v0 != NULL; e++) {
        float u_dy = (e->v1->u - e->v0->u) * e->inv_dy;
        float v_dy = (e->v1->v - e->v0->v) * e->inv_dy;
        float c_dy = (e->v1->c - e->v0->c) * e->inv_dy;
        float z_dy = ztest ? ((e->v1->z - e->v0->z) * e->inv_dy) : 0.0f;
        float u = e->v0->u + u_dy * e->prestep;
        float v = e->v0->v + v_dy * e->prestep;
        float c = e->v0->c + c_dy * e->prestep;
        float z = ztest ? (e->v0->z + z_dy * e->prestep) : 0.0f;
        int n = e->dy_i;

        while (n-- > 0) {
            int x_left = span[0];
            int x_right_fp = span[1];
            uint32_t sub_x = (uint32_t)(x_right_fp & 0xffff);
            int u0 = round_nearest(u + (float)sub_x * g_008d0f18);
            int v0 = round_nearest(v + (float)sub_x * g_008d0f1c);
            int c0 = round_nearest(c + (float)sub_x * g_008d2fac);
            float cz = ztest ? (z + (float)sub_x * g_sw_aff_dz_subx) : 0.0f;
            int x_right = x_right_fp >> 16;
            int len = x_right - x_left;

            span += 2;
            row += pitch;
            y++;
            u += u_dy;
            v += v_dy;
            c += c_dy;
            z += z_dy;

            if (len > 0) {
                uint32_t uv = (((uint32_t)v0 & 0xffffu) << 16) | ((uint32_t)u0 & 0xffffu);
                int cf = c0;
                uint16_t *dst = (uint16_t *)row + x_right;
                float *zdst = (ztest && g_sw_zbuf != NULL &&
                               (unsigned)y < (unsigned)g_sw_zbuf_h &&
                               x_left >= 0 && x_right <= g_sw_zbuf_w)
                              ? (g_sw_zbuf + y * g_sw_zbuf_w + x_right) : NULL;
                while (len-- > 0) {
                    uint32_t idx, col;
                    int sh;
                    dst--;
                    if (zdst != NULL) {
                        zdst--;
                        if (!(cz >= *zdst * 0.999f)) {
                            uv += uv_step;
                            cf += c_step;
                            cz += g_sw_aff_dz_dx;
                            continue;
                        }
                    }
                    idx = (((uv >> 16) & 0xff00u) | ((uv >> 8) & 0x00ffu)) & uv_mask;
                    sh = cf >> 11;
                    if (sh < 0) sh = 0;
                    else if (sh > 31) sh = 31;
                    col = clut[((uint32_t)sh << 4) | tex[idx]];
                    if (!transparent || col != 0u) {
                        *dst = (uint16_t)col;
                        if (zdst != NULL && cz > *zdst) *zdst = cz;
                    }
                    uv += uv_step;
                    cf += c_step;
                    cz += g_sw_aff_dz_dx;
                }
            }
        }
    }
    g_008d0f5c = e + 1;
    g_008d0f34 = span;
    g_008d2f88 = (int)(uintptr_t)row;
}

void __cdecl t_487750(void) { sw_draw_affine_gouraud_tex(0); }
void __cdecl t_487a40(void) { sw_draw_affine_gouraud_tex(1); }

static void sw_draw_persp_gouraud_tex(int transparent)
{
    uint32_t uv_mask = (uint32_t)g_008d0f60;
    int c_step = g_008d0f24;
    const uint8_t *tex = (const uint8_t *)(uintptr_t)g_008d0f28;
    const uint32_t *clut = (const uint32_t *)(uintptr_t)g_008d0f20;
    int pitch = g_008d0f58;
    int y = g_008d0f3c - 1;
    uint8_t *row = (uint8_t *)(uintptr_t)g_008d2f88 + y * pitch;
    int *span = (int *)g_008d0f34;
    SwEdge *e = g_008d0f5c;
    int ztest = g_sw_ztest;

    for (; e->v0 != NULL; e++) {
        float u_dy = (e->v1->u - e->v0->u) * e->inv_dy;
        float v_dy = (e->v1->v - e->v0->v) * e->inv_dy;
        float z_dy = (e->v1->z - e->v0->z) * e->inv_dy;
        float c_dy = (e->v1->c - e->v0->c) * e->inv_dy;
        float u = e->v0->u + u_dy * e->prestep;
        float v = e->v0->v + v_dy * e->prestep;
        float z = e->v0->z + z_dy * e->prestep;
        float c = e->v0->c + c_dy * e->prestep;
        int n = e->dy_i;

        while (n-- > 0) {
            int x_left = span[0];
            int x_right_fp = span[1];
            uint32_t sub_x = (uint32_t)(x_right_fp & 0xffff);
            float cu = u + (float)sub_x * g_008d0f64;
            float cv = v + (float)sub_x * g_008d0f70;
            float cz = z + (float)sub_x * g_008d0f4c;
            int cf = round_nearest(c);
            int x_right = x_right_fp >> 16;
            int len = x_right - x_left;

            span += 2;
            row += pitch;
            y++;
            u += u_dy;
            v += v_dy;
            z += z_dy;
            c += c_dy;

            if (len > 0) {
                uint16_t *dst = (uint16_t *)row + x_right;
                float *zdst = (ztest && g_sw_zbuf != NULL &&
                               (unsigned)y < (unsigned)g_sw_zbuf_h &&
                               x_left >= 0 && x_right <= g_sw_zbuf_w)
                              ? (g_sw_zbuf + y * g_sw_zbuf_w + x_right) : NULL;
                while (len-- > 0) {
                    float inv_z;
                    uint32_t iu, iv, idx, col;
                    int sh;
                    dst--;
                    if (zdst != NULL) {
                        zdst--;
                        if (!(cz >= *zdst * 0.999f)) {
                            cu += g_008d0f68;
                            cv += g_008d0f74;
                            cz += g_008d0f50;
                            cf += c_step;
                            continue;
                        }
                    }
                    inv_z = (cz != 0.0f) ? (1.0f / cz) : 0.0f;
                    iu = ((uint32_t)round_nearest(cu * inv_z) >> 16) & 0xffu;
                    iv = ((uint32_t)round_nearest(cv * inv_z) >> 16) & 0xffu;
                    idx = ((iv << 8) | iu) & uv_mask;
                    sh = cf >> 19;
                    if (sh < 0) sh = 0;
                    else if (sh > 31) sh = 31;
                    col = clut[((uint32_t)sh << 4) | tex[idx]];
                    if (!transparent || col != 0u) {
                        *dst = (uint16_t)col;
                        if (zdst != NULL && cz > *zdst) *zdst = cz;
                    }
                    cu += g_008d0f68;
                    cv += g_008d0f74;
                    cz += g_008d0f50;
                    cf += c_step;
                }
            }
        }
    }
    g_008d0f5c = e + 1;
    g_008d0f34 = span;
    g_008d2f88 = (int)(uintptr_t)row;
}

void __cdecl t_487ce0(void) { sw_draw_persp_gouraud_tex(0); }
void __cdecl t_488560(void) { sw_draw_persp_gouraud_tex(1); }

/* ==================== 0x004820f0: Gouraud-lit textured poly submitter (PolyGT) ==================== */
int __fastcall t_4820f0(uint8_t *prim, int nverts, int arg)
{
    PoolVert *vlist[20];
    PoolVert clip_buf[20];
    SwVert out[20];
    int i, any_pos_z = 0, need_near_clip = 0, ztest_mode;

    /* Fallback to flat-lit textured (t_482bf0) when Gouraud disabled or semi-transparent */
    if (g_007a0950 == 0 || (prim[7] & 2u)) {
        uint8_t ft[0x34];
        int r, g, b;
        ft[7] = prim[7];
        *(uint16_t *)(ft + 0x0e) = *(uint16_t *)(prim + 0x0e); /* clut */
        *(uint16_t *)(ft + 0x16) = *(uint16_t *)(prim + 0x1a); /* tpage */
        *(uint32_t *)(ft + 0x08) = *(uint32_t *)(prim + 0x08);
        ft[0x0c] = prim[0x0c]; ft[0x0d] = prim[0x0d];
        *(uint32_t *)(ft + 0x10) = *(uint32_t *)(prim + 0x14);
        ft[0x14] = prim[0x18]; ft[0x15] = prim[0x19];
        *(uint32_t *)(ft + 0x18) = *(uint32_t *)(prim + 0x20);
        ft[0x1c] = prim[0x24]; ft[0x1d] = prim[0x25];
        r = (int)prim[0x04] + (int)prim[0x10] + (int)prim[0x1c];
        g = (int)prim[0x05] + (int)prim[0x11] + (int)prim[0x1d];
        b = (int)prim[0x06] + (int)prim[0x12] + (int)prim[0x1e];
        if (nverts == 4) {
            *(uint32_t *)(ft + 0x20) = *(uint32_t *)(prim + 0x2c);
            ft[0x24] = prim[0x30]; ft[0x25] = prim[0x31];
            r += (int)prim[0x28];
            g += (int)prim[0x29];
            b += (int)prim[0x2a];
        }
        ft[0x04] = (uint8_t)(r / nverts);
        ft[0x05] = (uint8_t)(g / nverts);
        ft[0x06] = (uint8_t)(b / nverts);
        return t_482bf0(ft, nverts, arg);
    }

    vlist[0] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x08) ^ 0xa5a5a5a5u);
    vlist[1] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x14) ^ 0xa5a5a5a5u);
    if (nverts == 3) {
        vlist[2] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x20) ^ 0xa5a5a5a5u);
    } else {
        /* PSX PolyGT4 is Z-order (0,1,2,3); convert to convex loop order (0,1,3,2) */
        vlist[2] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x2c) ^ 0xa5a5a5a5u);
        vlist[3] = (PoolVert *)(uintptr_t)(*(uint32_t *)(prim + 0x20) ^ 0xa5a5a5a5u);
    }
    ztest_mode = sw_zbuf_setup_prim(vlist, nverts, 0);

    {
        static const int uv_off3[3]  = { 0x0c, 0x18, 0x24 };
        static const int rgb_off3[3] = { 0x04, 0x10, 0x1c };
        static const int uv_off4[4]  = { 0x0c, 0x18, 0x30, 0x24 };
        static const int rgb_off4[4] = { 0x04, 0x10, 0x28, 0x1c };
        const int *uv_off  = (nverts == 4) ? uv_off4  : uv_off3;
        const int *rgb_off = (nverts == 4) ? rgb_off4 : rgb_off3;
        for (i = 0; i < nverts; i++) {
            uint8_t *vc = (uint8_t *)&vlist[i]->f24;
            vlist[i]->u = (float)((int)prim[uv_off[i] + 0] - g_0051057c) + 0.5f;
            vlist[i]->v = (float)((int)prim[uv_off[i] + 1] - g_00510580) + 0.5f;
            vc[0] = prim[rgb_off[i] + 0];
            vc[1] = prim[rgb_off[i] + 1];
            vc[2] = prim[rgb_off[i] + 2];
            vc[3] = 0;
        }
    }

    for (i = 0; i < nverts; i++) {
        if (vlist[i]->f14 > 0.5f) any_pos_z = 1;
        else need_near_clip = 1;
    }
    if (!any_pos_z) return 0;
    if (need_near_clip) {
        nverts = fn_47a310((void *)&t_479c50, vlist, nverts, 0.5f);
    }

    if (g_007a0950 == 2) {
        /* Perspective Gouraud textured path */
        int and_clip = -1, or_clip = 0;
        void *tex_obj;
        uint8_t *tex_pixels;
        int clut_idx;
        uint8_t *clut_base;
        int uv_mask;
        void (__cdecl *draw_fn)(void);

        for (i = 0; i < nverts; i++) {
            vlist[i]->u *= vlist[i]->z;
            vlist[i]->v *= vlist[i]->z;
            and_clip &= vlist[i]->clip;
            or_clip |= vlist[i]->clip;
        }
        if (and_clip != 0) return 0;
        if (or_clip != 0) {
            g_007bce50 = (void *)&t_47ab70;
            nverts = fn_47b1d0(g_004b5c70, g_004b5c74, vlist, nverts, clip_buf);
            if (nverts < 3) return 0;
        }
        if (g_00510560 != 0) {
            fn_481bc0(vlist, nverts);
            return 0;
        }

        tex_obj = g_004c6584[prim[0x1a] & 0x1fu].tex_obj;
        if (!tex_obj) return 0;
        tex_pixels = *(uint8_t **)((uint8_t *)tex_obj + 0x0c) + (g_00510580 << 8) + g_0051057c;

        clut_idx = g_004d0560[*(uint16_t *)(prim + 0x0e)];
        if (clut_idx == -1) return 0;
        clut_base = g_004c6920[clut_idx].base;
        if (!clut_base) return 0;

        for (i = 0; i < nverts; i++) {
            const uint8_t *vc = (const uint8_t *)&vlist[i]->f24;
            int sum = (int)vc[0] + (int)vc[1] + (int)vc[2];
            out[i].x = vlist[i]->x;
            out[i].y = vlist[i]->y;
            out[i].z = vlist[i]->z;
            out[i].iy = round_nearest(vlist[i]->y - 0.5f);
            out[i].u = vlist[i]->u * 65536.0f;
            out[i].v = vlist[i]->v * 65536.0f;
            out[i].c = (float)sum * (65536.0f / 3.0f);
        }

        uv_mask = (g_004b5c84 << 8) + g_004b5c80 - 0x101;
        g_00510570++;
        draw_fn = (*(int *)(clut_base + 0xa04) != 0) ? t_488560 : t_487ce0;
        g_sw_ztest = ztest_mode;
        for (i = 1; i <= nverts - 2; i++) {
            SwVert *tri[3];
            tri[0] = &out[0];
            tri[1] = &out[i];
            tri[2] = &out[i + 1];
            fn_480790(draw_fn, uv_mask, tri, tex_pixels, clut_base, g_007a09bc);
        }
        g_sw_ztest = 0;
        return 1;
    } else {
        /* Affine Gouraud textured path */
        int and_clip = -1, or_clip = 0;
        void *tex_obj;
        uint8_t *tex_pixels;
        int clut_idx;
        uint8_t *clut_base;
        int uv_mask;
        void (__cdecl *draw_fn)(void);

        for (i = 0; i < nverts; i++) {
            and_clip &= vlist[i]->clip;
            or_clip |= vlist[i]->clip;
        }
        if (and_clip != 0) return 0;
        if (or_clip != 0) {
            g_007bce50 = (void *)&t_47a8e0;
            nverts = fn_47b1d0(g_004b5c70, g_004b5c74, vlist, nverts, clip_buf);
            if (nverts < 3) return 0;
        }
        if (g_00510560 != 0) {
            fn_481bc0(vlist, nverts);
            return 0;
        }

        tex_obj = g_004c6584[prim[0x1a] & 0x1fu].tex_obj;
        if (!tex_obj) return 0;
        tex_pixels = *(uint8_t **)((uint8_t *)tex_obj + 0x0c) + (g_00510580 << 8) + g_0051057c;

        clut_idx = g_004d0560[*(uint16_t *)(prim + 0x0e)];
        if (clut_idx == -1) return 0;
        clut_base = g_004c6920[clut_idx].base;
        if (!clut_base) return 0;

        for (i = 0; i < nverts; i++) {
            const uint8_t *vc = (const uint8_t *)&vlist[i]->f24;
            int sum = (int)vc[0] + (int)vc[1] + (int)vc[2];
            out[i].x = vlist[i]->x;
            out[i].y = vlist[i]->y;
            out[i].z = vlist[i]->z;
            out[i].iy = round_nearest(vlist[i]->y - 0.5f);
            out[i].u = vlist[i]->u * 256.0f;
            out[i].v = vlist[i]->v * 256.0f;
            out[i].c = (float)sum * (256.0f / 3.0f);
        }

        uv_mask = (g_004b5c84 << 8) + g_004b5c80 - 0x101;
        g_00510570++;
        draw_fn = (*(int *)(clut_base + 0xa04) != 0) ? t_487a40 : t_487750;
        g_sw_ztest = ztest_mode;
        for (i = 1; i <= nverts - 2; i++) {
            SwVert *tri[3];
            tri[0] = &out[0];
            tri[1] = &out[i];
            tri[2] = &out[i + 1];
            sw_aff_setup_z_dx(tri);
            fn_480ba0(draw_fn, uv_mask, tri, tex_pixels, clut_base, g_007a09bc);
        }
        g_sw_ztest = 0;
        return 1;
    }
}
