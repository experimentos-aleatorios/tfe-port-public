/* m32/overrides/g30/t_470a00.c -- Keep widescreen pillarbox strips black on 2D screens with isbg=0 (e.g. main menu). */
extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_pad_x(int width, int height);
extern int tfe_no_jiggly_is_enabled(void);

typedef struct Node {
    int f0;
    int f4;
    int f8;
} Node;

typedef struct State {
    int f[11];
    int field_2c;
} State;

extern unsigned int *g_004b5c58;
extern char g_004c68d0;
extern int g_00510560;
extern char g_007a0884;
extern char g_007a0885;
extern char g_007a0886;
extern int g_007a09bc;
extern int g_007a0950;
extern int g_007a09b8;
extern void *g_00a86160;

extern int __fastcall fn_4582e0(void *this);
extern void __fastcall fn_45e1f0(void *a, void *b, int c, int d, int e, int f, int g, int h, int i);
extern void __fastcall fn_45e470(void *a, int b, int c, int d, int e, int f);
extern int __fastcall fn_4819d0(char a, char b, char c);
extern void __fastcall fn_4794d0(void);

int __fastcall t_470a00(void)
{
    int bw = ((Node *)g_007a09bc)->f4;
    int bh = ((Node *)g_007a09bc)->f8;

    fn_45e1f0((void *)g_007a09bc, g_00a86160, 0, 0,
              bw - 1,
              bh - 1,
              0, 0, 0);

    if (g_004c68d0 || g_00510560) {
        int v = fn_4819d0(g_007a0884, g_007a0885, g_007a0886);
        if (((State *)g_00a86160)->field_2c == 0x10)
            v &= 0xf7def7de;
        else
            v &= 0x7bde7bde;

        fn_45e470((void *)g_007a09bc, 0, 0, bw, bh, v);
    } else if (tfe_hal_aspect_is_wide()) {
        int paused = (g_004b5c58 != (unsigned int *)0) && ((*g_004b5c58 & 0x10u) != 0);
        int pad_x = tfe_hal_aspect_pad_x(bw, bh);
        if (!paused && pad_x > 0) {
            fn_45e470((void *)g_007a09bc, 0, 0, pad_x - 1, bh - 1, 0);
            fn_45e470((void *)g_007a09bc, bw - pad_x, 0, bw - 1, bh - 1, 0);
        }
    }

    fn_4794d0();

    if (fn_4582e0((void *)0x70))
        g_007a0950 = 0;
    else if (fn_4582e0((void *)0x71))
        g_007a0950 = 1;
    else if (fn_4582e0((void *)0x72))
        g_007a0950 = 2;

    if (tfe_no_jiggly_is_enabled())
        g_007a0950 = 2;

    g_007a09b8 = (g_007a0950 != 2);
    return 1;
}
