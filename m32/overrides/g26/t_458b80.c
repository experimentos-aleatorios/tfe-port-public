/* m32/overrides/g26/t_458b80.c -- Hor+ height-based projection scale and +pad_x origin centering on mode change. */
extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_pad_x(int width, int height);

extern unsigned int *g_004b5c58;
extern unsigned int g_004b5c68;
extern unsigned int g_004b5c6c;
extern int g_00535854;
extern int g_00535850;
extern int g_00534a70;
extern int g_00534a74;
extern float g_00534a64;
extern float g_00534a68;
extern float g_004b5c90;
extern float g_004b5c8c;
extern const float g_004aa2c8;
extern const float g_004aa2cc;
extern const float g_004aa2d0;

void __fastcall t_458b80(void)
{
    float scale;
    int pad_x = 0;
    int r;

    if (tfe_hal_aspect_is_wide() && g_004b5c6c > 0) {
        scale = (float)g_004b5c6c * (1.0f / 240.0f);
        pad_x = tfe_hal_aspect_pad_x((int)g_004b5c68, (int)g_004b5c6c);
    } else {
        scale = (float)g_004b5c68 * g_004aa2c8;
    }

    r = (int)(g_00535854 * scale) + pad_x;
    g_00534a70 = r;
    g_00534a64 = (float)r;

    r = (int)(g_00535850 * scale);
    g_004b5c90 = scale;
    g_00534a74 = r;
    g_00534a68 = (float)r;

    if (g_00535854 == 0x140 && (!tfe_hal_aspect_is_wide() || (g_004b5c58 && (*g_004b5c58 & 0x20000u)))) {
        r = (int)(scale * g_004aa2cc) + pad_x;
        g_00534a70 = r;
        g_004b5c8c = scale * g_004aa2d0;
        g_00534a64 = (float)r;
    } else {
        g_004b5c8c = scale;
    }
}
