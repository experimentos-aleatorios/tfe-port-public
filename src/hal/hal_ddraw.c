/*
 * src/hal/hal_ddraw.c -- DirectDraw 2/5, DirectSound, and DirectInput COM shims (ILP32 __stdcall).
 * Implements exact DX5 vtable layouts backed by in-memory 16-bit RGB565 surfaces + hal_sdl2.c.
 */
#include "tfe_hal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STDCALL __attribute__((stdcall))
#define S_OK_V          0
#define E_NOINTERFACE_V ((int32_t)0x80004002u)
#define E_FAIL_V        ((int32_t)0x80004005u)

/* DX5 GUIDs (little-endian raw 16 bytes) */
static const uint8_t IID_IDirectDraw2_B[16] = {
    0xe0,0xf3,0xa6,0xb3, 0x43,0x2b, 0xcf,0x11, 0xa2,0xde, 0x00,0xaa,0x00,0xb9,0x33,0x56
};
static const uint8_t IID_IDirectDrawSurface2_B[16] = {
    0x75,0x25,0x80,0x57, 0x3b,0x24, 0xcf,0x11, 0xb1,0x53, 0x00,0xaa,0x00,0xa7,0x97,0x6e
};
static const uint8_t IID_IDirectDrawSurface3_B[16] = {
    0x61,0x4e,0x04,0xda, 0x70,0x83, 0xd0,0x11, 0xb9,0x64, 0x00,0xaa,0x00,0x6d,0x15,0xd2
};
static const uint8_t IID_IDirect3D2_B[16] = {
    0x1a,0x1d,0xae,0x6b, 0x5c,0x12, 0xd0,0x11, 0x9b,0x05, 0x00,0xaa,0x00,0x6b,0x1d,0x36
};

typedef struct __attribute__((packed)) {
    uint32_t dwSize;          /* +0x00 = 0x20 */
    uint32_t dwFlags;         /* +0x04 */
    uint32_t dwFourCC;        /* +0x08 */
    uint32_t dwRGBBitCount;   /* +0x0c */
    uint32_t dwRBitMask;      /* +0x10 */
    uint32_t dwGBitMask;      /* +0x14 */
    uint32_t dwBBitMask;      /* +0x18 */
    uint32_t dwRGBAlphaBitMask;/* +0x1c */
} TfeDDPF;

typedef struct __attribute__((packed)) {
    uint32_t dwColorSpaceLowValue;
    uint32_t dwColorSpaceHighValue;
} TfeDDCK;

typedef struct __attribute__((packed)) {
    uint32_t dwSize;          /* +0x00 = 0x6c */
    uint32_t dwFlags;         /* +0x04 */
    uint32_t dwHeight;        /* +0x08 */
    uint32_t dwWidth;         /* +0x0c */
    int32_t  lPitch;          /* +0x10 */
    uint32_t dwBackBufferCount;/* +0x14 */
    uint32_t dwRefreshRate;   /* +0x18 */
    uint32_t dwAlphaBitDepth; /* +0x1c */
    uint32_t dwReserved;      /* +0x20 */
    uint32_t lpSurface;       /* +0x24 */
    TfeDDCK  ddckCKDestOverlay;/* +0x28 */
    TfeDDCK  ddckCKDestBlt;   /* +0x30 */
    TfeDDCK  ddckCKSrcOverlay;/* +0x38 */
    TfeDDCK  ddckCKSrcBlt;    /* +0x40 */
    TfeDDPF  ddpfPixelFormat; /* +0x48 */
    uint32_t ddsCaps;         /* +0x68 */
} TfeDDSD;

typedef struct {
    int32_t left, top, right, bottom;
} TfeRect;

static void fill_pf_565(TfeDDPF *pf)
{
    memset(pf, 0, sizeof(*pf));
    pf->dwSize = 0x20;
    pf->dwFlags = 0x40; /* DDPF_RGB */
    pf->dwRGBBitCount = 16;
    pf->dwRBitMask = 0xF800u;
    pf->dwGBitMask = 0x07E0u;
    pf->dwBBitMask = 0x001Fu;
}

static void fill_pf_from_bpp(TfeDDPF *pf, uint32_t bpp)
{
    if (bpp == 8) {
        memset(pf, 0, sizeof(*pf));
        pf->dwSize = 0x20;
        pf->dwFlags = 0x20 | 0x40; /* DDPF_PALETTEINDEXED8 | DDPF_RGB */
        pf->dwRGBBitCount = 8;
    } else if (bpp == 32) {
        memset(pf, 0, sizeof(*pf));
        pf->dwSize = 0x20;
        pf->dwFlags = 0x40;
        pf->dwRGBBitCount = 32;
        pf->dwRBitMask = 0x00FF0000u;
        pf->dwGBitMask = 0x0000FF00u;
        pf->dwBBitMask = 0x000000FFu;
    } else {
        fill_pf_565(pf);
    }
}

/* ==================== IDirectDrawClipper ==================== */
typedef struct { void **vt; int ref; } DDClipper;
static int32_t STDCALL clip_qi(void *s, const void *g, void **o) { (void)g; if (o) *o = s; return S_OK_V; }
static uint32_t STDCALL clip_add(void *s) { return (uint32_t)++((DDClipper *)s)->ref; }
static uint32_t STDCALL clip_rel(void *s) { DDClipper *c = (DDClipper *)s; if (--c->ref <= 0) { free(c); return 0; } return (uint32_t)c->ref; }
static int32_t STDCALL clip_s3(void *s, void *a, void *b, void *c) { (void)s;(void)a;(void)b;(void)c; return S_OK_V; }
static int32_t STDCALL clip_s1(void *s, void *a) { (void)s;(void)a; return S_OK_V; }
static int32_t STDCALL clip_s2(void *s, uint32_t a, void *b) { (void)s;(void)a;(void)b; return S_OK_V; }
static void *g_vt_clip[] = {
    (void *)clip_qi, (void *)clip_add, (void *)clip_rel,
    (void *)clip_s3, (void *)clip_s1, (void *)clip_s2,
    (void *)clip_s1, (void *)clip_s2, (void *)clip_s2,
};

/* ==================== IDirectDrawPalette ==================== */
typedef struct { void **vt; int ref; uint32_t entries[256]; } DDPalette;
static int32_t STDCALL pal_qi(void *s, const void *g, void **o) { (void)g; if (o) *o = s; return S_OK_V; }
static uint32_t STDCALL pal_add(void *s) { return (uint32_t)++((DDPalette *)s)->ref; }
static uint32_t STDCALL pal_rel(void *s) { DDPalette *p = (DDPalette *)s; if (--p->ref <= 0) { free(p); return 0; } return (uint32_t)p->ref; }
static int32_t STDCALL pal_getcaps(void *s, uint32_t *c) { (void)s; if (c) *c = 4; return S_OK_V; }
static int32_t STDCALL pal_get(void *s, uint32_t f, uint32_t st, uint32_t cnt, uint32_t *e) {
    DDPalette *p = (DDPalette *)s; (void)f;
    if (e && st < 256) { if (st + cnt > 256) cnt = 256 - st; memcpy(e, &p->entries[st], cnt * 4); }
    return S_OK_V;
}
static int32_t STDCALL pal_init(void *s, void *a, uint32_t b, void *c) { (void)s;(void)a;(void)b;(void)c; return S_OK_V; }
static int32_t STDCALL pal_set(void *s, uint32_t f, uint32_t st, uint32_t cnt, const uint32_t *e) {
    DDPalette *p = (DDPalette *)s; (void)f;
    if (e && st < 256) { if (st + cnt > 256) cnt = 256 - st; memcpy(&p->entries[st], e, cnt * 4); }
    return S_OK_V;
}
static void *g_vt_pal[] = {
    (void *)pal_qi, (void *)pal_add, (void *)pal_rel,
    (void *)pal_getcaps, (void *)pal_get, (void *)pal_init, (void *)pal_set,
};

/* ==================== IDirectDrawSurface ==================== */
typedef struct DDSurf {
    void **vt;
    int ref;
    int w, h, bpp, pitch;
    uint32_t caps;
    TfeDDPF pf;
    uint8_t *pixels;
    struct DDSurf *back;
    int is_primary;
    uint32_t src_ck;
    int has_src_ck;
} DDSurf;

static int g_disp_w = 640;
static int g_disp_h = 480;
static int g_disp_bpp = 16;

static DDSurf *alloc_surf(int w, int h, int bpp, uint32_t caps, int is_primary)
{
    DDSurf *s = (DDSurf *)calloc(1, sizeof(DDSurf));
    extern void *g_vt_surf[];
    if (!s) return NULL;
    s->vt = g_vt_surf;
    s->ref = 1;
    s->w = w > 0 ? w : g_disp_w;
    s->h = h > 0 ? h : g_disp_h;
    s->bpp = bpp > 0 ? bpp : g_disp_bpp;
    s->pitch = ((s->w * (s->bpp / 8)) + 3) & ~3;
    s->caps = caps;
    s->is_primary = is_primary;
    fill_pf_from_bpp(&s->pf, (uint32_t)s->bpp);
    s->pixels = (uint8_t *)calloc((size_t)s->h, (size_t)s->pitch);
    return s;
}

static void fill_ddsd_from_surf(TfeDDSD *d, const DDSurf *s, int with_ptr)
{
    uint32_t sz = (d->dwSize >= 0x6c) ? 0x6c : (d->dwSize ? d->dwSize : 0x6c);
    if (sz >= sizeof(TfeDDSD)) {
        memset(d, 0, sizeof(TfeDDSD));
        d->dwSize = 0x6c;
        d->dwFlags = 0x1 | 0x2 | 0x4 | 0x8 | 0x1000 | (with_ptr ? 0x800u : 0u);
        d->dwHeight = (uint32_t)s->h;
        d->dwWidth = (uint32_t)s->w;
        d->lPitch = s->pitch;
        d->dwBackBufferCount = s->back ? 1u : 0u;
        d->lpSurface = with_ptr ? (uint32_t)(uintptr_t)s->pixels : 0u;
        d->ddpfPixelFormat = s->pf;
        d->ddsCaps = s->caps;
    }
}

static int32_t STDCALL surf_qi(void *self, const void *riid, void **out) {
    if (!out) return E_FAIL_V;
    if (riid && (memcmp(riid, IID_IDirectDrawSurface2_B, 16) == 0 ||
                 memcmp(riid, IID_IDirectDrawSurface3_B, 16) == 0)) {
        ((DDSurf *)self)->ref++;
        *out = self;
        return S_OK_V;
    }
    ((DDSurf *)self)->ref++;
    *out = self;
    return S_OK_V;
}
static uint32_t STDCALL surf_add(void *s) { return (uint32_t)++((DDSurf *)s)->ref; }
static uint32_t STDCALL surf_rel(void *s) {
    DDSurf *sf = (DDSurf *)s;
    if (--sf->ref <= 0) {
        if (sf->back) surf_rel(sf->back);
        free(sf->pixels);
        free(sf);
        return 0;
    }
    return (uint32_t)sf->ref;
}
static int32_t STDCALL surf_blt(void *self, const TfeRect *dr, void *src_v, const TfeRect *sr, uint32_t flags, const void *fx) {
    DDSurf *dst = (DDSurf *)self;
    int dx0 = dr ? dr->left : 0, dy0 = dr ? dr->top : 0;
    int dx1 = dr ? dr->right : dst->w, dy1 = dr ? dr->bottom : dst->h;
    int bpp_b = dst->bpp / 8;
    int y;
    if (dx0 < 0) dx0 = 0;
    if (dy0 < 0) dy0 = 0;
    if (dx1 > dst->w) dx1 = dst->w;
    if (dy1 > dst->h) dy1 = dst->h;
    if (dx1 <= dx0 || dy1 <= dy0 || !dst->pixels) return S_OK_V;

    if ((flags & 0x400u) && fx) { /* DDBLT_COLORFILL */
        uint32_t col = *(const uint32_t *)((const uint8_t *)fx + 0x50);
        for (y = dy0; y < dy1; y++) {
            uint8_t *row = dst->pixels + (size_t)y * (size_t)dst->pitch + (size_t)dx0 * (size_t)bpp_b;
            int x;
            for (x = 0; x < dx1 - dx0; x++) {
                if (bpp_b == 2) ((uint16_t *)row)[x] = (uint16_t)col;
                else if (bpp_b == 4) ((uint32_t *)row)[x] = col;
                else row[x] = (uint8_t)col;
            }
        }
    } else if (src_v) {
        DDSurf *src = (DDSurf *)src_v;
        int sx0 = sr ? sr->left : 0, sy0 = sr ? sr->top : 0;
        int sx1 = sr ? sr->right : src->w, sy1 = sr ? sr->bottom : src->h;
        int cw = dx1 - dx0, ch = dy1 - dy0;
        int sw = sx1 - sx0, sh = sy1 - sy0;
        if (src->pixels && cw > 0 && ch > 0 && sw > 0 && sh > 0 && src->bpp == dst->bpp) {
            if (cw == sw && ch == sh) {
                for (y = 0; y < ch; y++) {
                    if (sy0 + y < 0 || sy0 + y >= src->h) continue;
                    memcpy(dst->pixels + (size_t)(dy0 + y) * (size_t)dst->pitch + (size_t)dx0 * (size_t)bpp_b,
                           src->pixels + (size_t)(sy0 + y) * (size_t)src->pitch + (size_t)sx0 * (size_t)bpp_b,
                           (size_t)cw * (size_t)bpp_b);
                }
            } else {
                for (y = 0; y < ch; y++) {
                    int sy = sy0 + (y * sh) / ch;
                    int x;
                    uint8_t *drow;
                    const uint8_t *srow;
                    if (sy < 0 || sy >= src->h) continue;
                    drow = dst->pixels + (size_t)(dy0 + y) * (size_t)dst->pitch + (size_t)dx0 * (size_t)bpp_b;
                    srow = src->pixels + (size_t)sy * (size_t)src->pitch;
                    for (x = 0; x < cw; x++) {
                        int sx = sx0 + (x * sw) / cw;
                        if (sx < 0 || sx >= src->w) continue;
                        if (bpp_b == 2) ((uint16_t *)drow)[x] = ((const uint16_t *)srow)[sx];
                        else if (bpp_b == 4) ((uint32_t *)drow)[x] = ((const uint32_t *)srow)[sx];
                        else drow[x] = srow[sx];
                    }
                }
            }
        }
    }
    if (dst->is_primary && dst->bpp == 16 && !(flags & 0x400u)) {
        tfe_hal_present_rgb565((const uint16_t *)dst->pixels, dst->w, dst->h, dst->pitch);
    }
    return S_OK_V;
}
static int32_t STDCALL surf_bltfast(void *self, uint32_t x, uint32_t y, void *src_v, const TfeRect *sr, uint32_t trans) {
    TfeRect dr;
    DDSurf *src = (DDSurf *)src_v;
    int sw = sr ? (sr->right - sr->left) : (src ? src->w : 0);
    int sh = sr ? (sr->bottom - sr->top) : (src ? src->h : 0);
    (void)trans;
    dr.left = (int32_t)x; dr.top = (int32_t)y; dr.right = (int32_t)x + sw; dr.bottom = (int32_t)y + sh;
    return surf_blt(self, &dr, src_v, sr, 0, NULL);
}
static int32_t STDCALL surf_flip(void *self, void *tgt, uint32_t flags) {
    DDSurf *sf = (DDSurf *)self;
    (void)tgt; (void)flags;
    if (sf->back && sf->back->pixels && sf->pixels) {
        uint8_t *tmp = sf->pixels;
        sf->pixels = sf->back->pixels;
        sf->back->pixels = tmp;
    }
    if (sf->bpp == 16) {
        tfe_hal_present_rgb565((const uint16_t *)sf->pixels, sf->w, sf->h, sf->pitch);
    }
    return S_OK_V;
}
static int32_t STDCALL surf_getatt(void *self, const uint32_t *caps, void **out) {
    DDSurf *sf = (DDSurf *)self;
    (void)caps;
    if (!out) return E_FAIL_V;
    if (!sf->back) {
        sf->back = alloc_surf(sf->w, sf->h, sf->bpp, 0x4 /* DDSCAPS_BACKBUFFER */, 0);
    }
    sf->back->ref++;
    *out = sf->back;
    return S_OK_V;
}
static int32_t STDCALL surf_getcaps(void *s, uint32_t *c) { if (c) *c = ((DDSurf *)s)->caps; return S_OK_V; }
static int32_t STDCALL surf_getpf(void *s, TfeDDPF *pf) { if (pf) *pf = ((DDSurf *)s)->pf; return S_OK_V; }
static int32_t STDCALL surf_getdesc(void *s, TfeDDSD *d) { if (d) fill_ddsd_from_surf(d, (const DDSurf *)s, 0); return S_OK_V; }
static int32_t STDCALL surf_islost(void *s) { (void)s; return S_OK_V; }
static int32_t STDCALL surf_restore(void *s) { (void)s; return S_OK_V; }
static int32_t STDCALL surf_lock(void *self, const TfeRect *r, TfeDDSD *d, uint32_t f, void *ev) {
    DDSurf *sf = (DDSurf *)self;
    (void)r; (void)f; (void)ev;
    if (d) fill_ddsd_from_surf(d, sf, 1);
    return S_OK_V;
}
static int32_t STDCALL surf_unlock(void *self, void *ptr) {
    (void)self; (void)ptr;
    return S_OK_V;
}
static int32_t STDCALL surf_getdc(void *s, void **hdc) { (void)s; if (hdc) *hdc = (void *)(uintptr_t)0x1002u; return S_OK_V; }
static int32_t STDCALL surf_reldc(void *s, void *hdc) { (void)s;(void)hdc; return S_OK_V; }
static int32_t STDCALL surf_setck(void *s, uint32_t f, const TfeDDCK *ck) {
    DDSurf *sf = (DDSurf *)s;
    if ((f & 8u) && ck) { sf->src_ck = ck->dwColorSpaceLowValue; sf->has_src_ck = 1; }
    return S_OK_V;
}
static int32_t STDCALL surf_n1(void *s, void *a) { (void)s;(void)a; return S_OK_V; }
static int32_t STDCALL surf_n2(void *s, void *a, void *b) { (void)s;(void)a;(void)b; return S_OK_V; }
static int32_t STDCALL surf_n3(void *s, void *a, void *b, void *c) { (void)s;(void)a;(void)b;(void)c; return S_OK_V; }
static int32_t STDCALL surf_n5(void *s, void *a, void *b, void *c, void *d, void *e) { (void)s;(void)a;(void)b;(void)c;(void)d;(void)e; return S_OK_V; }

void *g_vt_surf[40] = {
    (void *)surf_qi,      /* 0 */
    (void *)surf_add,     /* 1 */
    (void *)surf_rel,     /* 2 */
    (void *)surf_n1,      /* 3 AddAttachedSurface */
    (void *)surf_n1,      /* 4 AddOverlayDirtyRect */
    (void *)surf_blt,     /* 5 Blt */
    (void *)surf_n3,      /* 6 BltBatch */
    (void *)surf_bltfast, /* 7 BltFast */
    (void *)surf_n2,      /* 8 DeleteAttachedSurface */
    (void *)surf_n2,      /* 9 EnumAttachedSurfaces */
    (void *)surf_n3,      /* 10 EnumOverlayZOrders */
    (void *)surf_flip,    /* 11 Flip */
    (void *)surf_getatt,  /* 12 GetAttachedSurface */
    (void *)surf_n1,      /* 13 GetBltStatus */
    (void *)surf_getcaps, /* 14 GetCaps */
    (void *)surf_n1,      /* 15 GetClipper */
    (void *)surf_n2,      /* 16 GetColorKey */
    (void *)surf_getdc,   /* 17 GetDC */
    (void *)surf_n1,      /* 18 GetFlipStatus */
    (void *)surf_n2,      /* 19 GetOverlayPosition */
    (void *)surf_n1,      /* 20 GetPalette */
    (void *)surf_getpf,   /* 21 GetPixelFormat */
    (void *)surf_getdesc, /* 22 GetSurfaceDesc */
    (void *)surf_n2,      /* 23 Initialize */
    (void *)surf_islost,  /* 24 IsLost */
    (void *)surf_lock,    /* 25 Lock */
    (void *)surf_reldc,   /* 26 ReleaseDC */
    (void *)surf_restore, /* 27 Restore */
    (void *)surf_n1,      /* 28 SetClipper */
    (void *)surf_setck,   /* 29 SetColorKey */
    (void *)surf_n2,      /* 30 SetOverlayPosition */
    (void *)surf_n1,      /* 31 SetPalette */
    (void *)surf_unlock,  /* 32 Unlock */
    (void *)surf_n5,      /* 33 UpdateOverlay */
    (void *)surf_n1,      /* 34 UpdateOverlayDisplay */
    (void *)surf_n2,      /* 35 UpdateOverlayZOrder */
    (void *)surf_n1,      /* 36 GetDDInterface (IDirectDrawSurface2) */
    (void *)surf_n1,      /* 37 PageLock (IDirectDrawSurface2) */
    (void *)surf_n1,      /* 38 PageUnlock (IDirectDrawSurface2) */
    (void *)surf_n2,      /* 39 SetSurfaceDesc (IDirectDrawSurface3) */
};

/* ==================== IDirectDraw / IDirectDraw2 ==================== */
typedef struct DDObj {
    void **vt;
    int ref;
    int is_dd2;
} DDObj;

static void *g_vt_dd1[24];
static void *g_vt_dd2[24];

static int32_t STDCALL dd_qi(void *self, const void *riid, void **out) {
    DDObj *dd = (DDObj *)self;
    if (!out) return E_FAIL_V;
    if (riid && memcmp(riid, IID_IDirect3D2_B, 16) == 0) {
        *out = NULL;
        return E_NOINTERFACE_V; /* prefer software DirectDraw path first */
    }
    if (riid && memcmp(riid, IID_IDirectDraw2_B, 16) == 0) {
        DDObj *d2 = (DDObj *)calloc(1, sizeof(DDObj));
        d2->vt = g_vt_dd2;
        d2->ref = 1;
        d2->is_dd2 = 1;
        *out = d2;
        return S_OK_V;
    }
    dd->ref++;
    *out = dd;
    return S_OK_V;
}
static uint32_t STDCALL dd_add(void *s) { return (uint32_t)++((DDObj *)s)->ref; }
static uint32_t STDCALL dd_rel(void *s) { DDObj *d = (DDObj *)s; if (--d->ref <= 0) { free(d); return 0; } return (uint32_t)d->ref; }
static int32_t STDCALL dd_compact(void *s) { (void)s; return S_OK_V; }
static int32_t STDCALL dd_mkclip(void *s, uint32_t f, void **out, void *u) {
    DDClipper *c; (void)s;(void)f;(void)u;
    if (!out) return E_FAIL_V;
    c = (DDClipper *)calloc(1, sizeof(DDClipper));
    c->vt = g_vt_clip; c->ref = 1; *out = c; return S_OK_V;
}
static int32_t STDCALL dd_mkpal(void *s, uint32_t f, const uint32_t *e, void **out, void *u) {
    DDPalette *p; (void)s;(void)f;(void)u;
    if (!out) return E_FAIL_V;
    p = (DDPalette *)calloc(1, sizeof(DDPalette));
    p->vt = g_vt_pal; p->ref = 1;
    if (e) memcpy(p->entries, e, sizeof(p->entries));
    *out = p; return S_OK_V;
}
static int32_t STDCALL dd_mksurf(void *s, const TfeDDSD *d, void **out, void *u) {
    int w = g_disp_w, h = g_disp_h, bpp = g_disp_bpp;
    uint32_t caps = 0;
    int is_prim = 0;
    DDSurf *sf;
    (void)s; (void)u;
    if (!out) return E_FAIL_V;
    if (d && d->dwSize >= 0x6c) {
        if (d->dwFlags & 0x04u) w = (int)d->dwWidth;
        if (d->dwFlags & 0x02u) h = (int)d->dwHeight;
        if ((d->dwFlags & 0x1000u) && d->ddpfPixelFormat.dwRGBBitCount)
            bpp = (int)d->ddpfPixelFormat.dwRGBBitCount;
        if (d->dwFlags & 0x01u) caps = d->ddsCaps;
        is_prim = (caps & 0x200u) != 0;
    }
    sf = alloc_surf(w, h, bpp, caps, is_prim);
    if (sf && is_prim && ((caps & 0x10u) || (d && (d->dwFlags & 0x20u) && d->dwBackBufferCount > 0))) {
        sf->back = alloc_surf(w, h, bpp, 0x4u, 0);
    }
    *out = sf;
    return sf ? S_OK_V : E_FAIL_V;
}
static int32_t STDCALL dd_dup(void *s, void *src, void **out) { (void)s; if (out) *out = src; if (src) surf_add(src); return S_OK_V; }
static int32_t STDCALL dd_enum_modes(void *s, uint32_t flags, void *ddsd_filt, void *ctx,
                                     int32_t (STDCALL *cb)(TfeDDSD *, void *)) {
    static const int modes[][2] = { {320,240}, {640,480}, {800,600} };
    int i;
    (void)s; (void)flags; (void)ddsd_filt;
    if (!cb) return S_OK_V;
    for (i = 0; i < 3; i++) {
        TfeDDSD m;
        memset(&m, 0, sizeof(m));
        m.dwSize = 0x6c;
        m.dwFlags = 0x2 | 0x4 | 0x8 | 0x1000;
        m.dwWidth = (uint32_t)modes[i][0];
        m.dwHeight = (uint32_t)modes[i][1];
        m.lPitch = modes[i][0] * 2;
        fill_pf_565(&m.ddpfPixelFormat);
        if (cb(&m, ctx) == 0) break;
    }
    return S_OK_V;
}
static int32_t STDCALL dd_getcaps(void *s, void *hal, void *hel) {
    (void)s;
    if (hal) {
        uint32_t sz = *(uint32_t *)hal;
        if (sz >= 0x10) {
            *(uint32_t *)((uint8_t *)hal + 4) = 0x00800000u; /* DDCAPS_BLT */
            if (sz >= 0x2c) *(uint32_t *)((uint8_t *)hal + 0x24) = 16u * 1024u * 1024u;
            if (sz >= 0x30) *(uint32_t *)((uint8_t *)hal + 0x28) = 16u * 1024u * 1024u;
        }
    }
    (void)hel;
    return S_OK_V;
}
static int32_t STDCALL dd_getmode(void *s, TfeDDSD *m) {
    (void)s;
    if (m) {
        memset(m, 0, sizeof(*m));
        m->dwSize = 0x6c;
        m->dwFlags = 0x2 | 0x4 | 0x8 | 0x1000;
        m->dwWidth = (uint32_t)g_disp_w;
        m->dwHeight = (uint32_t)g_disp_h;
        m->lPitch = g_disp_w * 2;
        fill_pf_565(&m->ddpfPixelFormat);
    }
    return S_OK_V;
}
static int32_t STDCALL dd_n0(void *s) { (void)s; return S_OK_V; }
static int32_t STDCALL dd_n1(void *s, void *a) { (void)s;(void)a; return S_OK_V; }
static int32_t STDCALL dd_n2(void *s, void *a, void *b) { (void)s;(void)a;(void)b; return S_OK_V; }
static int32_t STDCALL dd_n4(void *s, void *a, void *b, void *c, void *d) { (void)s;(void)a;(void)b;(void)c;(void)d; return S_OK_V; }
static int32_t STDCALL dd_getvbl(void *s, int32_t *in_vb) { (void)s; if (in_vb) *in_vb = 1; return S_OK_V; }
static int32_t STDCALL dd_setmode1(void *s, uint32_t w, uint32_t h, uint32_t bpp) {
    (void)s; g_disp_w = (int)w; g_disp_h = (int)h; g_disp_bpp = (int)bpp;
    tfe_debug_set_mode_info((int)w, (int)h, (int)bpp);
    tfe_debug_log("DDRAW", "SetDisplayMode(%ux%ux%u)", w, h, bpp);
    fprintf(stderr, "TFE_DDRAW: SetDisplayMode(%ux%ux%u)\n", w, h, bpp);
    return S_OK_V;
}
static int32_t STDCALL dd_setmode2(void *s, uint32_t w, uint32_t h, uint32_t bpp, uint32_t hz, uint32_t fl) {
    (void)hz; (void)fl;
    return dd_setmode1(s, w, h, bpp);
}
static int32_t STDCALL dd_avail_vmem(void *s, void *caps, uint32_t *tot, uint32_t *fr) {
    (void)s; (void)caps;
    if (tot) *tot = 16u * 1024u * 1024u;
    if (fr) *fr = 16u * 1024u * 1024u;
    return S_OK_V;
}

static void init_dd_vtables(void)
{
    static int inited = 0;
    if (inited) return;
    inited = 1;
    void *base[24] = {
        (void *)dd_qi,         /* 0 */
        (void *)dd_add,        /* 1 */
        (void *)dd_rel,        /* 2 */
        (void *)dd_compact,    /* 3 */
        (void *)dd_mkclip,     /* 4 */
        (void *)dd_mkpal,      /* 5 */
        (void *)dd_mksurf,     /* 6 */
        (void *)dd_dup,        /* 7 */
        (void *)dd_enum_modes, /* 8 */
        (void *)dd_n4,         /* 9 EnumSurfaces */
        (void *)dd_n0,         /* 10 FlipToGDISurface */
        (void *)dd_getcaps,    /* 11 */
        (void *)dd_getmode,    /* 12 */
        (void *)dd_n2,         /* 13 GetFourCCCodes */
        (void *)dd_n1,         /* 14 GetGDISurface */
        (void *)dd_n1,         /* 15 GetMonitorFrequency */
        (void *)dd_n1,         /* 16 GetScanLine */
        (void *)dd_getvbl,     /* 17 GetVerticalBlankStatus */
        (void *)dd_n1,         /* 18 Initialize */
        (void *)dd_n0,         /* 19 RestoreDisplayMode */
        (void *)dd_n2,         /* 20 SetCooperativeLevel */
        (void *)dd_setmode1,   /* 21 SetDisplayMode */
        (void *)dd_n2,         /* 22 WaitForVerticalBlank */
        (void *)dd_avail_vmem, /* 23 GetAvailableVidMem */
    };
    memcpy(g_vt_dd1, base, sizeof(base));
    memcpy(g_vt_dd2, base, sizeof(base));
    g_vt_dd2[21] = (void *)dd_setmode2;
}

int32_t STDCALL DirectDrawCreate(void *guid, void **out, void *unk)
{
    DDObj *d;
    (void)guid; (void)unk;
    init_dd_vtables();
    if (!out) return E_FAIL_V;
    d = (DDObj *)calloc(1, sizeof(DDObj));
    d->vt = g_vt_dd1; d->ref = 1;
    *out = d;
    tfe_debug_log("DDRAW", "DirectDrawCreate -> %p", (void *)d);
    fprintf(stderr, "TFE_DDRAW: DirectDrawCreate -> %p\n", (void *)d);
    return S_OK_V;
}

int32_t STDCALL DirectDrawEnumerateA(int32_t (STDCALL *cb)(void *, const char *, const char *, void *), void *ctx)
{
    if (cb) cb(NULL, "Primary Display Driver", "display", ctx);
    return S_OK_V;
}

/* ==================== IDirectSound / IDirectSoundBuffer ==================== */
typedef struct __attribute__((packed)) {
    uint16_t wFormatTag;
    uint16_t nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    uint16_t nBlockAlign;
    uint16_t wBitsPerSample;
    uint16_t cbSize;
} TfeWaveFmt;

typedef struct {
    void **vt;
    int ref;
    TfeDsVoice *voice;
    uint32_t size;
    int32_t vol;
    int32_t pan;
    uint32_t freq;
    TfeWaveFmt wfx;
} DSBuf;

static int32_t STDCALL dsb_qi(void *s, const void *g, void **o) { (void)g; if (o) *o = s; ((DSBuf *)s)->ref++; return S_OK_V; }
static uint32_t STDCALL dsb_add(void *s) { return (uint32_t)++((DSBuf *)s)->ref; }
static uint32_t STDCALL dsb_rel(void *s) {
    DSBuf *b = (DSBuf *)s;
    if (--b->ref <= 0) {
        tfe_audio_ds_destroy(b->voice);
        free(b);
        return 0;
    }
    return (uint32_t)b->ref;
}
static int32_t STDCALL dsb_getcaps(void *s, uint32_t *c) {
    DSBuf *b = (DSBuf *)s;
    if (c) { c[1] = 0; c[2] = b->size; }
    return S_OK_V;
}
static int32_t STDCALL dsb_getpos(void *s, uint32_t *p, uint32_t *w) {
    uint32_t pos = tfe_audio_ds_get_pos(((DSBuf *)s)->voice);
    if (p) *p = pos;
    if (w) *w = pos;
    return S_OK_V;
}
static int32_t STDCALL dsb_getfmt(void *s, void *wfx, uint32_t sz, uint32_t *written) {
    DSBuf *b = (DSBuf *)s;
    uint32_t cp = (sz < sizeof(b->wfx)) ? sz : (uint32_t)sizeof(b->wfx);
    if (wfx && cp > 0) memcpy(wfx, &b->wfx, cp);
    if (written) *written = (uint32_t)sizeof(b->wfx);
    return S_OK_V;
}
static int32_t STDCALL dsb_getvol(void *s, int32_t *v) { if (v) *v = ((DSBuf *)s)->vol; return S_OK_V; }
static int32_t STDCALL dsb_getpan(void *s, int32_t *p) { if (p) *p = ((DSBuf *)s)->pan; return S_OK_V; }
static int32_t STDCALL dsb_getfreq(void *s, uint32_t *f) { if (f) *f = ((DSBuf *)s)->freq; return S_OK_V; }
static int32_t STDCALL dsb_getst(void *s, uint32_t *st) {
    if (st) *st = tfe_audio_ds_get_status(((DSBuf *)s)->voice);
    return S_OK_V;
}
static int32_t STDCALL dsb_lock(void *s, uint32_t off, uint32_t bytes, void **p1, uint32_t *l1, void **p2, uint32_t *l2, uint32_t f) {
    DSBuf *b = (DSBuf *)s;
    uint32_t sz = 0;
    uint8_t *buf = tfe_audio_ds_get_buf(b->voice, &sz);
    if (f & 2u) { off = 0; bytes = sz; }
    if (!buf || sz == 0) {
        if (p1) *p1 = NULL;
        if (l1) *l1 = 0;
        if (p2) *p2 = NULL;
        if (l2) *l2 = 0;
        return S_OK_V;
    }
    off %= sz;
    if (bytes > sz) bytes = sz;
    if (off + bytes <= sz) {
        if (p1) *p1 = buf + off;
        if (l1) *l1 = bytes;
        if (p2) *p2 = NULL;
        if (l2) *l2 = 0;
    } else {
        uint32_t first = sz - off;
        if (p1) *p1 = buf + off;
        if (l1) *l1 = first;
        if (p2) *p2 = buf;
        if (l2) *l2 = bytes - first;
    }
    return S_OK_V;
}
static int32_t STDCALL dsb_play(void *s, uint32_t r1, uint32_t r2, uint32_t f) {
    (void)r1; (void)r2;
    tfe_audio_ds_play(((DSBuf *)s)->voice, (f & 1u) != 0);
    return S_OK_V;
}
static int32_t STDCALL dsb_setpos(void *s, uint32_t p) {
    tfe_audio_ds_set_pos(((DSBuf *)s)->voice, p);
    return S_OK_V;
}
static int32_t STDCALL dsb_setfmt(void *s, const TfeWaveFmt *wfx) {
    DSBuf *b = (DSBuf *)s;
    if (wfx) {
        b->wfx = *wfx;
        b->freq = wfx->nSamplesPerSec ? wfx->nSamplesPerSec : 22050u;
        tfe_audio_ds_set_format(b->voice, b->freq, wfx->nChannels, wfx->wBitsPerSample);
    }
    return S_OK_V;
}
static int32_t STDCALL dsb_setvol(void *s, int32_t vol) {
    DSBuf *b = (DSBuf *)s;
    b->vol = vol;
    tfe_audio_ds_set_volume(b->voice, vol);
    return S_OK_V;
}
static int32_t STDCALL dsb_setpan(void *s, int32_t pan) {
    DSBuf *b = (DSBuf *)s;
    b->pan = pan;
    tfe_audio_ds_set_pan(b->voice, pan);
    return S_OK_V;
}
static int32_t STDCALL dsb_setfreq(void *s, uint32_t freq) {
    DSBuf *b = (DSBuf *)s;
    b->freq = freq ? freq : b->wfx.nSamplesPerSec;
    tfe_audio_ds_set_freq(b->voice, freq);
    return S_OK_V;
}
static int32_t STDCALL dsb_stop(void *s) {
    tfe_audio_ds_stop(((DSBuf *)s)->voice);
    return S_OK_V;
}
static int32_t STDCALL dsb_n0(void *s) { (void)s; return S_OK_V; }
static int32_t STDCALL dsb_n1(void *s, void *a) { (void)s;(void)a; return S_OK_V; }
static int32_t STDCALL dsb_n2(void *s, void *a, void *b) { (void)s;(void)a;(void)b; return S_OK_V; }
static int32_t STDCALL dsb_n3(void *s, void *a, void *b, void *c) { (void)s;(void)a;(void)b;(void)c; return S_OK_V; }
static int32_t STDCALL dsb_n4(void *s, void *a, void *b, void *c, void *d) { (void)s;(void)a;(void)b;(void)c;(void)d; return S_OK_V; }
static void *g_vt_dsb[] = {
    (void *)dsb_qi,      /* 0 QueryInterface */
    (void *)dsb_add,     /* 1 AddRef */
    (void *)dsb_rel,     /* 2 Release */
    (void *)dsb_getcaps, /* 3 GetCaps */
    (void *)dsb_getpos,  /* 4 GetCurrentPosition */
    (void *)dsb_getfmt,  /* 5 GetFormat */
    (void *)dsb_getvol,  /* 6 GetVolume */
    (void *)dsb_getpan,  /* 7 GetPan */
    (void *)dsb_getfreq, /* 8 GetFrequency */
    (void *)dsb_getst,   /* 9 GetStatus */
    (void *)dsb_n2,      /* 10 Initialize */
    (void *)dsb_lock,    /* 11 Lock */
    (void *)dsb_play,    /* 12 Play */
    (void *)dsb_setpos,  /* 13 SetCurrentPosition */
    (void *)dsb_setfmt,  /* 14 SetFormat */
    (void *)dsb_setvol,  /* 15 SetVolume */
    (void *)dsb_setpan,  /* 16 SetPan */
    (void *)dsb_setfreq, /* 17 SetFrequency */
    (void *)dsb_stop,    /* 18 Stop */
    (void *)dsb_n4,      /* 19 Unlock */
    (void *)dsb_n0,      /* 20 Restore */
};

typedef struct { void **vt; int ref; } DSObj;
static int32_t STDCALL ds_qi(void *s, const void *g, void **o) { (void)g; if (o) *o = s; ((DSObj *)s)->ref++; return S_OK_V; }
static uint32_t STDCALL ds_add(void *s) { return (uint32_t)++((DSObj *)s)->ref; }
static uint32_t STDCALL ds_rel(void *s) { DSObj *d = (DSObj *)s; if (--d->ref <= 0) { free(d); return 0; } return (uint32_t)d->ref; }
static int32_t STDCALL ds_mkbuf(void *s, const uint32_t *desc, void **out, void *u) {
    DSBuf *b;
    uint32_t sz = 0, flags = 0;
    uint32_t rate = 22050u;
    uint16_t ch = 1, bits = 16;
    const TfeWaveFmt *wfx = NULL;
    (void)s; (void)u;
    if (!out) return E_FAIL_V;
    if (desc && desc[0] >= 20) {
        flags = desc[1];
        sz = desc[2];
        wfx = (const TfeWaveFmt *)(uintptr_t)desc[4];
    }
    if (wfx) {
        if (wfx->nSamplesPerSec) rate = wfx->nSamplesPerSec;
        if (wfx->nChannels) ch = wfx->nChannels;
        if (wfx->wBitsPerSample) bits = wfx->wBitsPerSample;
    }
    if (sz == 0) sz = (flags & 1u) ? 4096u : 65536u; /* DSBCAPS_PRIMARYBUFFER */
    b = (DSBuf *)calloc(1, sizeof(DSBuf));
    if (!b) return E_FAIL_V;
    b->vt = g_vt_dsb;
    b->ref = 1;
    b->size = sz;
    b->freq = rate;
    b->wfx.wFormatTag = 1;
    b->wfx.nChannels = ch;
    b->wfx.nSamplesPerSec = rate;
    b->wfx.wBitsPerSample = bits;
    b->wfx.nBlockAlign = (uint16_t)(ch * (bits / 8u));
    b->wfx.nAvgBytesPerSec = rate * b->wfx.nBlockAlign;
    b->voice = (flags & 1u) ? NULL : tfe_audio_ds_create(sz, rate, ch, bits);
    *out = b;
    return S_OK_V;
}
static int32_t STDCALL ds_dup(void *s, void *orig_v, void **out) {
    DSBuf *orig = (DSBuf *)orig_v;
    DSBuf *dup;
    (void)s;
    if (!out || !orig) return E_FAIL_V;
    dup = (DSBuf *)calloc(1, sizeof(DSBuf));
    if (!dup) return E_FAIL_V;
    *dup = *orig;
    dup->ref = 1;
    dup->voice = orig->voice ? tfe_audio_ds_duplicate(orig->voice) : NULL;
    *out = dup;
    return S_OK_V;
}
static void *g_vt_ds[] = {
    (void *)ds_qi, (void *)ds_add, (void *)ds_rel,
    (void *)ds_mkbuf, (void *)dsb_n1, (void *)ds_dup, (void *)dsb_n2,
    (void *)dsb_n0, (void *)dsb_n1, (void *)dsb_n1, (void *)dsb_n1,
};

int32_t STDCALL DirectSoundCreate(void *guid, void **out, void *unk)
{
    DSObj *d; (void)guid; (void)unk;
    if (!out) return E_FAIL_V;
    tfe_audio_init(tfe_hal_is_headless());
    d = (DSObj *)calloc(1, sizeof(DSObj));
    d->vt = g_vt_ds; d->ref = 1; *out = d;
    fprintf(stderr, "TFE_DSOUND: DirectSoundCreate -> %p\n", (void *)d);
    tfe_debug_log("DSOUND", "DirectSoundCreate -> %p", (void *)d);
    return S_OK_V;
}

/* ==================== IDirectInputA / IDirectInputDeviceA ==================== */
typedef struct { void **vt; int ref; } DIObj;
static int32_t STDCALL di_qi(void *s, const void *g, void **o) { (void)g; if (o) *o = s; ((DIObj *)s)->ref++; return S_OK_V; }
static uint32_t STDCALL di_add(void *s) { return (uint32_t)++((DIObj *)s)->ref; }
static uint32_t STDCALL di_rel(void *s) { DIObj *d = (DIObj *)s; if (--d->ref <= 0) { free(d); return 0; } return (uint32_t)d->ref; }
static int32_t STDCALL did_getstate(void *s, uint32_t cb, void *data) {
    (void)s;
    if (data && cb > 0) {
        if (cb == 256) memcpy(data, tfe_hal_get_dik_state(), 256);
        else memset(data, 0, cb);
    }
    return S_OK_V;
}
static int32_t STDCALL did_getdata(void *s, uint32_t osz, void *data, uint32_t *cnt, uint32_t f) {
    (void)s;(void)osz;(void)data;(void)f;
    if (cnt) *cnt = 0;
    return S_OK_V;
}
static void *g_vt_did[] = {
    (void *)di_qi, (void *)di_add, (void *)di_rel,
    (void *)dsb_n1, (void *)dsb_n3, (void *)dsb_n2, (void *)dsb_n2,
    (void *)dsb_n0, (void *)dsb_n0, (void *)did_getstate, (void *)did_getdata,
    (void *)dsb_n1, (void *)dsb_n1, (void *)dsb_n2, (void *)dsb_n3,
    (void *)dsb_n1, (void *)dsb_n2, (void *)dsb_n3,
};
static int32_t STDCALL di_mkdev(void *s, const void *g, void **out, void *u) {
    DIObj *d; (void)s;(void)g;(void)u;
    if (!out) return E_FAIL_V;
    d = (DIObj *)calloc(1, sizeof(DIObj));
    d->vt = g_vt_did; d->ref = 1; *out = d; return S_OK_V;
}
static void *g_vt_di[] = {
    (void *)di_qi, (void *)di_add, (void *)di_rel,
    (void *)di_mkdev, (void *)dsb_n4, (void *)dsb_n1, (void *)dsb_n2, (void *)dsb_n2,
};

int32_t STDCALL DirectInputCreateA(void *hinst, uint32_t ver, void **out, void *unk)
{
    DIObj *d; (void)hinst;(void)ver;(void)unk;
    if (!out) return E_FAIL_V;
    d = (DIObj *)calloc(1, sizeof(DIObj));
    d->vt = g_vt_di; d->ref = 1; *out = d;
    return S_OK_V;
}
