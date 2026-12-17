/* m32/overrides/g11/t_413f70.c -- Anchor 3D inventory wheel to right edge in --aspect 16:9. */
extern int tfe_hal_aspect_width(int height);

extern short g_00a68fce;
extern short g_00a68fe8;
extern short g_00a68fea;
extern short g_00a68fec;
extern short g_00a68fee;
extern short g_00a68ff0;
extern short g_00a68ff2;
extern short g_00a68ff4;
extern short g_00a68ff6;

extern short __fastcall fn_40cff0(int angle);
extern short __fastcall fn_40d010(int angle);

void __fastcall t_413f70(void)
{
    int v;
    int rx = 0x13B + (tfe_hal_aspect_width(240) - 320) / 2;

    v = (int)fn_40cff0((int)g_00a68fce << 4);
    g_00a68fe8 = (short)(rx - ((v * 60) >> 14));

    v = (int)fn_40d010((int)g_00a68fce << 4);
    g_00a68fea = (short)(0x120 - ((v * 60) >> 14));

    v = (int)fn_40cff0(((int)g_00a68fce + 0x200) << 4);
    g_00a68fec = (short)(rx - ((v * 60) >> 14));

    v = (int)fn_40d010(((int)g_00a68fce + 0x200) << 4);
    g_00a68fee = (short)(0x120 - ((v * 60) >> 14));

    v = (int)fn_40cff0(((int)g_00a68fce + 0x400) << 4);
    g_00a68ff0 = (short)(rx - ((v * 60) >> 14));

    v = (int)fn_40d010(((int)g_00a68fce + 0x400) << 4);
    g_00a68ff2 = (short)(0x120 - ((v * 60) >> 14));

    v = (int)fn_40cff0(0x2000);
    g_00a68ff4 = (short)(rx - ((v * 60) >> 14));

    v = (int)fn_40d010(0x2000);
    g_00a68ff6 = (short)(0x120 - ((v * 60) >> 14));
}
