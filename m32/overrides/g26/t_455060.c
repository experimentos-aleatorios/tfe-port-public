/* m32/overrides/g26/t_455060.c -- Center raw 2D OT primitives by +pad_x; expand fullscreen semi-transparent fade/dim/flash quads across full width. Compiled as C++ (-x c++). */
typedef struct Prim {
    float f00;
    float f04;
    float f08;
    float f0c;
    float f10;
    float f14;
    char  pad18[8];
    int   f20;
    char  pad24[4];
} Prim;

typedef struct Coord {
    short x;
    short y;
} Coord;

typedef union Ref {
    unsigned int handle;
    Coord pos;
} Ref;

typedef struct Desc {
    char          pad00[7];
    unsigned char type07;
    Ref           r08;
    Ref           r0c;
    Ref           r10;
    Ref           r14;
    Ref           r18;
    Ref           r1c;
    Ref           r20;
    Ref           r24;
    Ref           r28;
    Ref           r2c;
    char          pad30[0xd0];
} Desc;

typedef struct GfxObj {
    char pad00[0x138];
    void (__fastcall *fn138)(Desc *self);
    void (__fastcall *fn13c)(Desc *self, int count, int arg);
    void (__fastcall *fn140)(Desc *self, int count, int arg);
    void (__fastcall *fn144)(Desc *self, int count, int arg);
    void (__fastcall *fn148)(Desc *self, int count, int arg);
    void (__fastcall *fn14c)(Desc *self, int mode, int x, int y);
} GfxObj;

typedef struct R4578C0Obj {
    unsigned char pad0[0x927c0];
    unsigned int  end; int fn_4578c0(unsigned int value);
} R4578C0Obj;

typedef struct PointBuf {
    unsigned char pad0[0x927c0];
    void         *cursor;
} PointBuf;

typedef struct Obj457840 {
    float f0;
    float f4;
    char pad8[0x18];
    int flags20;
} Obj457840;

extern "C" {
extern int tfe_hal_aspect_pad_x(int width, int height);
extern int g_tfe_sw_prim_is_3d;

extern Prim     g_00546c50[];
extern Prim    *g_005d9410;

extern float        g_004b5c64;
extern int          g_004b5c68;
extern int          g_004b5c6c;
extern int          g_004b5c70;
extern int          g_004b5c74;
extern unsigned int g_004b5c80;
extern unsigned int g_004b5c84;
extern float        g_004b5c8c;
extern float        g_004b5c90;
extern const char   g_004b5ce4[];
extern const char   g_004b5cf8[];
extern unsigned short g_004c68cc;
extern unsigned int g_0051057c;
extern unsigned int g_00510580;
extern GfxObj      *g_005ea754;

extern int __cdecl fn_45b2b0(int a1, const char *a2);
extern int __stdcall fn_4575f0(float x, float y, float w, float h);
extern void __fastcall fn_457840(Obj457840 *self, int unused, int arg1, int arg2);
extern int __fastcall fn_4578c0(R4578C0Obj *obj, void *unused, unsigned int value);
extern int __fastcall fn_4578e0(PointBuf *self, float x, float y, float z);
}

#define HANDLE_MASK 0xa5a5a5a5u
#define POOL_END    ((Prim *)&g_005d9410)

static inline int tfe_is_raw2d(const Ref &r)
{
    unsigned int hv = (unsigned int)r.handle ^ HANDLE_MASK;
    return (hv < (unsigned int)g_00546c50 || hv > (unsigned int)g_005d9410);
}

static inline int tfe_quad_is_fullscreen_fade(const Desc *self, const Ref &a, const Ref &b,
                                              const Ref &c, const Ref &d,
                                              float pad_x, float base_w, float base_h)
{
    if (pad_x <= 0.0f) return 0;
    /* Semi-transparent overlays only (bit 0x02: fades, flashes, pause dim). */
    if ((self->type07 & 2u) == 0u) return 0;
    if (!tfe_is_raw2d(a) || !tfe_is_raw2d(b) || !tfe_is_raw2d(c) || !tfe_is_raw2d(d)) return 0;
    float ax = (float)a.pos.x * g_004b5c8c, ay = (float)a.pos.y * g_004b5c90;
    float bx = (float)b.pos.x * g_004b5c8c, by = (float)b.pos.y * g_004b5c90;
    float cx = (float)c.pos.x * g_004b5c8c, cy = (float)c.pos.y * g_004b5c90;
    float dx = (float)d.pos.x * g_004b5c8c, dy = (float)d.pos.y * g_004b5c90;
    float minx = ax, maxx = ax, miny = ay, maxy = ay;
    if (bx < minx) minx = bx;
    if (bx > maxx) maxx = bx;
    if (cx < minx) minx = cx;
    if (cx > maxx) maxx = cx;
    if (dx < minx) minx = dx;
    if (dx > maxx) maxx = dx;
    if (by < miny) miny = by;
    if (by > maxy) maxy = by;
    if (cy < miny) miny = cy;
    if (cy > maxy) maxy = cy;
    if (dy < miny) miny = dy;
    if (dy > maxy) maxy = dy;
    return (minx <= 0.5f && maxx >= base_w - 0.5f && miny <= 0.5f && maxy >= base_h - 0.5f);
}

static inline float tfe_2d_map_x(short raw_x, float pad_x, float base_w, float full_w, int expand)
{
    float sx = (float)raw_x * g_004b5c8c;
    if (pad_x <= 0.0f) return sx;
    if (expand) {
        if (sx <= 0.5f) return 0.0f;
        if (sx >= base_w - 0.5f) return full_w;
    }
    return sx + pad_x;
}

#define RECT4575(R) do {                                                    \
    Prim *v; float gval, x, y; unsigned int hv;                             \
    hv = (unsigned int)(R).handle ^ HANDLE_MASK;                             \
    if (hv < (unsigned int)g_00546c50 || hv > (unsigned int)g_005d9410) {    \
        any_raw2d = 1;                                                      \
        gval = g_004b5c64;                                                  \
        y = (float)(R).pos.y * g_004b5c90;                                   \
        x = tfe_2d_map_x((R).pos.x, pad_x, base_w, full_w, expand);          \
        if (g_005d9410 >= POOL_END)                                          \
            fn_45b2b0(0, g_004b5cf8);                                        \
        v = g_005d9410; v->f00 = x;                                          \
        v = g_005d9410; v->f04 = y;                                          \
        v = g_005d9410; v->f0c = x;                                          \
        v = g_005d9410; v->f10 = y;                                          \
        v = g_005d9410; v->f14 = 1.0f;                                       \
        if (gval == 0.0f) gval = 1.0f;                                       \
        v = g_005d9410; v->f08 = gval;                                       \
        {                                                                   \
            int h = g_004b5c74;                                             \
            int w = g_004b5c70;                                             \
            v = g_005d9410;                                                 \
            v->f20 = fn_4575f0(v->f00, v->f04, (float)w, (float)h);          \
        }                                                                   \
        hv = (unsigned int)g_005d9410 ^ HANDLE_MASK;                         \
        g_005d9410++; (R).handle = hv;                                       \
    }                                                                       \
} while (0)

#define RECT457840(R) do {                                                  \
    Prim *v; float gval, x, y; unsigned int hv;                             \
    hv = (unsigned int)(R).handle ^ HANDLE_MASK;                             \
    if (hv < (unsigned int)g_00546c50 || hv > (unsigned int)g_005d9410) {    \
        any_raw2d = 1;                                                      \
        gval = g_004b5c64;                                                  \
        y = (float)(R).pos.y * g_004b5c90;                                   \
        x = tfe_2d_map_x((R).pos.x, pad_x, base_w, full_w, expand);          \
        if (g_005d9410 >= POOL_END)                                          \
            fn_45b2b0(0, g_004b5cf8);                                        \
        v = g_005d9410; v->f00 = x;                                          \
        v = g_005d9410; v->f04 = y;                                          \
        v = g_005d9410; v->f0c = x;                                          \
        v = g_005d9410; v->f10 = y;                                          \
        v = g_005d9410; v->f14 = 1.0f;                                       \
        if (gval == 0.0f) gval = 1.0f;                                       \
        v = g_005d9410; v->f08 = gval;                                       \
        fn_457840((Obj457840 *)g_005d9410, g_004b5c74, g_004b5c70,          \
                  g_004b5c74);                                              \
        hv = (unsigned int)g_005d9410 ^ HANDLE_MASK;                         \
        g_005d9410++; (R).handle = hv;                                       \
    }                                                                       \
} while (0)

#define SPECIAL(R) do {                                                     \
    float x, y; unsigned int hv;                                            \
    hv = (unsigned int)(R).handle ^ HANDLE_MASK;                             \
    if (((R4578C0Obj *)g_00546c50)->fn_4578c0(hv) == 0) {                    \
        any_raw2d = 1;                                                      \
        x = tfe_2d_map_x((R).pos.x, pad_x, base_w, full_w, expand);          \
        y = (float)(R).pos.y * g_004b5c90;                                   \
        (R).handle = fn_4578e0((PointBuf *)g_00546c50, x, y, g_004b5c64);    \
    }                                                                       \
} while (0)

extern "C" void __fastcall t_455060(Desc *self, int arg)
{
    int pad_i = tfe_hal_aspect_pad_x(g_004b5c68, g_004b5c6c);
    float pad_x = (float)pad_i;
    float base_w = 320.0f * g_004b5c90;
    float base_h = 240.0f * g_004b5c90;
    float full_w = (float)g_004b5c68;
    int expand = 0;
    int any_raw2d = 0;

    switch (self->type07 & ~3) {
    case 0x20:
        RECT4575(self->r08);
        RECT4575(self->r0c);
        RECT4575(self->r10);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn13c(self, 3, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x28:
        expand = tfe_quad_is_fullscreen_fade(self, self->r08, self->r0c, self->r10, self->r14, pad_x, base_w, base_h);
        RECT4575(self->r08);
        RECT4575(self->r0c);
        RECT4575(self->r10);
        RECT4575(self->r14);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn13c(self, 4, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x30:
        RECT4575(self->r08);
        RECT4575(self->r10);
        RECT4575(self->r18);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn144(self, 3, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x38:
        expand = tfe_quad_is_fullscreen_fade(self, self->r08, self->r10, self->r18, self->r20, pad_x, base_w, base_h);
        RECT457840(self->r08);
        RECT457840(self->r10);
        RECT457840(self->r18);
        RECT457840(self->r20);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn144(self, 4, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x24:
        RECT457840(self->r08);
        RECT457840(self->r10);
        RECT457840(self->r18);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn140(self, 3, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x2c:
        expand = tfe_quad_is_fullscreen_fade(self, self->r08, self->r10, self->r18, self->r20, pad_x, base_w, base_h);
        RECT457840(self->r08);
        RECT457840(self->r10);
        RECT457840(self->r18);
        RECT457840(self->r20);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn140(self, 4, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x34:
        RECT457840(self->r08);
        SPECIAL(self->r14);
        SPECIAL(self->r20);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn148(self, 3, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x3c:
        expand = tfe_quad_is_fullscreen_fade(self, self->r08, self->r14, self->r20, self->r2c, pad_x, base_w, base_h);
        SPECIAL(self->r08);
        SPECIAL(self->r14);
        SPECIAL(self->r20);
        SPECIAL(self->r2c);
        g_tfe_sw_prim_is_3d = !any_raw2d;
        g_005ea754->fn148(self, 4, arg);
        g_tfe_sw_prim_is_3d = 0;
        return;
    case 0x40:
        SPECIAL(self->r08);
        SPECIAL(self->r0c);
        g_005ea754->fn138(self);
        return;
    case 0x48:
    case 0x4c:
    case 0x50:
    case 0x58:
    case 0x5c:
    case 0x60:
    case 0x68:
    case 0x70:
    case 0x78:
        break;
    case 0x64:
        g_005ea754->fn14c(self, 1, self->r10.pos.x, self->r10.pos.y);
        return;
    case 0x74:
        g_005ea754->fn14c(self, arg, 8, 8);
        return;
    case 0x7c:
        g_005ea754->fn14c(self, arg, 16, 16);
        return;
    case 0x80:
        g_004c68cc = (unsigned short)(self->r08.handle & 0x1f);
        g_0051057c = (self->r08.handle >> 12) & 0x1e0;
        g_00510580 = (self->r08.handle >> 8) & 0x1e0;
        g_004b5c80 = (self->r08.handle >> 4) & 0x1e0;
        g_004b5c84 = self->r08.handle & 0x1e0;
        break;
    default:
        fn_45b2b0(0, g_004b5ce4);
        break;
    }
}
