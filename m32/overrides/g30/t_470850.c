/* m32/overrides/g30/t_470850.c -- Widen SW framebuffer width when --aspect 16:9 is active (Hor+). */
extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_width(int height);

extern int g_004b5c68; /* width         */
extern int g_004b5c6c; /* height        */
extern int g_004b5c70; /* width  - 1    */
extern int g_004b5c74; /* height - 1    */
extern int g_004b5c78; /* width  (copy) */
extern int g_004b5c7c; /* height (copy) */
extern int g_004b5c88; /* mode          */
extern int g_00510584; /* display-initialized flag */
extern int g_00546ac8; /* video/fullscreen flag read at entry */

extern char g_007a0884;
extern char g_007a0885;
extern char g_007a0886;
extern int g_007a09bc; /* backbuffer surface handle */
extern int g_008d0f80;
extern int g_008d2fa4;

extern int g_00a86160[];

extern void __fastcall fn_45c950(int *self, int width, int height, int mode, int flag);
extern int __fastcall fn_45d6d0(int *self, int width, int height, int mode, int bpp);
extern void __fastcall fn_462dd0(int surface);
extern int __fastcall fn_4817d0(void);
extern int __fastcall fn_4818b0(void);

int __fastcall t_470850(int width, int height, int mode)
{
    int vidflag = g_00546ac8;

    if (tfe_hal_aspect_is_wide() && height > 0) {
        int aw = tfe_hal_aspect_width(height);
        if (aw > width) width = aw;
    }

    g_004b5c70 = width - 1;
    g_004b5c74 = height - 1;
    g_004b5c68 = width;
    g_004b5c6c = height;
    g_004b5c78 = width;
    g_004b5c7c = height;
    g_004b5c88 = mode;
    g_00510584 = 0;

    if (vidflag != 0) {
        fn_45c950(g_00a86160, width, height, mode, 0x101);
        g_00510584 = 1;
    } else {
        fn_45c950(g_00a86160, width, height, mode, 1);
        g_00510584 = 0;
    }

    g_007a09bc = fn_45d6d0(g_00a86160, g_004b5c68, g_004b5c6c, g_004b5c88, 8);
    fn_462dd0(g_007a09bc);
    g_008d2fa4 = fn_4817d0();
    g_008d0f80 = fn_4818b0();
    g_007a0884 = 0;
    g_007a0885 = 0;
    g_007a0886 = 0;
    return 1;
}
