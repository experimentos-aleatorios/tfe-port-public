/* m32/overrides/g27/t_45f270.c -- Signed pad_x-aware screen->320x240 packing for lock-on reticles/sparks in --aspect 16:9. */
extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_pad_x(int width, int height);

extern int g_004b5c78;
extern int g_004b5c7c;

void __fastcall t_45f270(int *p)
{
    float *q;
    int a;
    int b;
    unsigned int r1;
    unsigned int r2;

    q = (float *)(*p ^ 0xa5a5a5a5);
    a = (int)q[0];
    b = (int)q[1];

    if (tfe_hal_aspect_is_wide() && g_004b5c7c > 0) {
        int pad_x = tfe_hal_aspect_pad_x(g_004b5c78, g_004b5c7c);
        int base_w = (g_004b5c7c * 4 + 1) / 3;
        int sx = ((a - pad_x) * 320) / base_w;
        int sy = (b * 240) / g_004b5c7c;
        *p = (int)((((unsigned int)(unsigned short)sy) << 16) |
                   ((unsigned int)(unsigned short)sx));
        return;
    }

    r1 = (unsigned int)(a * 320) / (unsigned int)g_004b5c78;
    r2 = (unsigned int)(b * 240) / (unsigned int)g_004b5c7c;

    *p = (int)(r2 << 16);
    *p |= (int)r1;
}
