/* m32/overrides/g30/t_470bf0.c -- Center direct 16-bit 2D image blits (loading/tutorial/cardwarn TIMs) with black pillarboxes in --aspect 16:9. */
#include <stddef.h>

extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_pad_x(int width, int height);

typedef struct Surface {
    int field_00;
    int width;
    int height;
    int field_0c;
    unsigned int field_10;
    int field_14;
    int field_18;
    int field_1c;
    int field_20;
    int field_24;
    int field_28;
    int field_2c;
    int field_30;
    int field_34;
} Surface;

typedef struct Rect {
    int left;
    int top;
    int right;
    int bottom;
    int size;
} Rect;

extern int g_004b5c68;
extern int g_004b5c6c;
extern int g_007a09bc;
extern Surface *g_00a86160;
extern const float g_004aa520;
extern const float g_004aa524;

extern void __fastcall fn_46b070(Surface *dst, Surface *src, Rect *dstRect, Rect *srcRect, int mode);
extern void __fastcall fn_45e470(Surface *s, int x1, int y1, int x2, int y2, unsigned int color);

int __fastcall t_470bf0(Surface *dst, Rect *dstRect, Rect *srcRect)
{
    double scaleX;
    float scaleY = (float)((float)(unsigned int)g_004b5c6c * g_004aa524);
    int pad_x = 0;
    int bottom;

    if (tfe_hal_aspect_is_wide()) {
        scaleX = (double)scaleY;
        pad_x = tfe_hal_aspect_pad_x(g_004b5c68, g_004b5c6c);
    } else {
        scaleX = (float)(unsigned int)g_004b5c68 * g_004aa520;
    }

    srcRect->left   = (int)(srcRect->left   * scaleX) + pad_x;
    srcRect->top    = (int)(srcRect->top    * scaleY);
    srcRect->right  = (int)(srcRect->right  * scaleX) + pad_x;
    bottom          = (int)(srcRect->bottom * scaleY);
    if (pad_x > 0) {
        int max_r = g_004b5c68 - pad_x - 1;
        if (srcRect->right > max_r) srcRect->right = max_r;
    }
    srcRect->bottom = bottom;

    if (pad_x > 0) {
        int w = g_004b5c68;
        int h = g_004b5c6c;
        if (g_00a86160) {
            fn_45e470(g_00a86160, 0, 0, pad_x - 1, h - 1, 0);
            fn_45e470(g_00a86160, w - pad_x, 0, w - 1, h - 1, 0);
        }
        if (g_007a09bc) {
            fn_45e470((Surface *)g_007a09bc, 0, 0, pad_x - 1, h - 1, 0);
            fn_45e470((Surface *)g_007a09bc, w - pad_x, 0, w - 1, h - 1, 0);
        }
    }

    fn_46b070(dst, (Surface *)g_00a86160, dstRect, srcRect, 0);
    fn_46b070(dst, (Surface *)g_007a09bc, dstRect, srcRect, 0);
    return 1;
}
