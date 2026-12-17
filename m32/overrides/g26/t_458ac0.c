/* m32/overrides/g26/t_458ac0.c -- Hor+ height-based projection scale and +pad_x origin centering for --aspect 16:9. */
extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_pad_x(int width, int height);

extern unsigned int *g_004b5c58;
extern unsigned int g_004b5c68;
extern unsigned int g_004b5c6c;
extern float g_004aa2c8;
extern float g_004aa2cc;
extern float g_004aa2d0;

extern int g_00535854;
extern int g_00535850;
extern int g_00534a70;
extern float g_00534a64;
extern int g_00534a74;
extern float g_00534a68;
extern float g_004b5c90;
extern float g_004b5c8c;

void __fastcall t_458ac0(int width, int height)
{
    int w = width;
    int h = height;
    float scale;
    int pad_x = 0;
    int sw;
    int sh;
    int sw2;

    if (tfe_hal_aspect_is_wide() && g_004b5c6c > 0) {
        scale = (float)g_004b5c6c * (1.0f / 240.0f);
        pad_x = tfe_hal_aspect_pad_x((int)g_004b5c68, (int)g_004b5c6c);
    } else {
        scale = (float)g_004b5c68 * (float)g_004aa2c8;
    }

    g_00535854 = w;
    g_00535850 = h;

    sw = (int)(w * scale) + pad_x;
    g_00534a70 = sw;
    g_00534a64 = (float)sw;

    sh = (int)(h * scale);
    g_00534a74 = sh;
    g_00534a68 = (float)sh;
    g_004b5c90 = (float)scale;

    if (w == 320 && (!tfe_hal_aspect_is_wide() || (g_004b5c58 && (*g_004b5c58 & 0x20000u)))) {
        sw2 = (int)(scale * (float)g_004aa2cc) + pad_x;
        g_004b5c8c = scale * (float)g_004aa2d0;
        g_00534a70 = sw2;
        g_00534a64 = (float)sw2;
    } else {
        g_004b5c8c = scale;
    }
}
