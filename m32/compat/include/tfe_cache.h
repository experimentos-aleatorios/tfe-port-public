#ifndef TFE_CACHE_H
#define TFE_CACHE_H

/*
 * Shared Libsys3D texture / cache / surface structs (TU 27: 0x460000..0x462a20).
 * Verified against game/PC.EXE:
 *   - SrcBmap::pixels is at +0x0c (0x4607f0)
 *   - g_005e96e8 is GfxMgr whose +0x00 field is `void *ctx`:
 *       * t_4607f0 @ 0x460d92 loads `mov ecx, [0x005e96e8]` (g_005e96e8.ctx)
 *       * t_461080/t_461300/t_4624b0 pass `mov ecx, 0x005e96e8` (&g_005e96e8)
 *   - g_005db3f8 is Cache (mode @ +0x10, entries[2000] @ +0x18 == 0x5db410,
 *     count @ +0xdad8 == 0x5e8ed0).
 */

typedef struct Surface {
    int pitch;              /* +0x00 */
    int width;              /* +0x04 */
    int height;             /* +0x08 */
    unsigned char *pixels;  /* +0x0c */
    int pad10[3];
    int bpp;                /* +0x1c */
    int pad20[3];
    int field2c;            /* +0x2c */
    int pad30[2];
} Surface;

typedef struct SrcBmap {
    int pitch;              /* +0x00 */
    int pad04[2];
    unsigned char *pixels;  /* +0x0c */
} SrcBmap;

typedef struct RectExt {
    int left;               /* +0x00 */
    int top;                /* +0x04 */
    int right;              /* +0x08 */
    int bottom;             /* +0x0c */
    int extent;             /* +0x10 */
} RectExt;

typedef struct GfxMgr {
    void *ctx;              /* +0x00: loaded as [0x005e96e8] by t_4607f0 */
    unsigned char rest[4];
} GfxMgr;

#endif /* TFE_CACHE_H */
