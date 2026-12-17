/* m32/overrides/g00/t_411290.c -- Anchor top-left HUD status icon to left edge in --aspect 16:9. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
extern int tfe_hal_aspect_width(int height);
extern unsigned short g_00a68fc4;
extern int g_004c63cc;
extern int g_004c6538;
extern int g_00a2d7e4;
extern void *g_00a2d7d4;
extern int g_00a2d7cc;
extern int g_00a365e0;
extern u16 g_00a3660c;
extern u8  g_00a366d7;
typedef struct G6560 { u8 pad[0x2f2]; u8 b2f2; } G6560;
extern G6560 *g_004c6560;
extern void __fastcall fn_4111d0(int ecx, u8 dl,
    u8 a04,u8 a08,u8 a0c, short a10,short a14,short a18,short a1c,
    u8 a20,u8 a24,u8 a28,u8 a2c,u8 a30,u8 a34,u8 a38,u8 a3c,
    short a40,short a44, void *a48);
void __fastcall t_411290(void)
{
    u32 flags;
    int v;
    short mask18;
    int hud_pad = (tfe_hal_aspect_width(240) - 320) / 2;
    flags = *(u32 *)&g_00a68fc4;
    mask18 = (short)(flags & 0x4018);
    if (mask18 == 0) { return; }
    if (g_00a68fc4 & 0x18) {
        v = g_004c63cc;
        if (v == 0) goto check_4000;
        goto do_work;
    }
    v = g_004c63cc;
check_4000:
    {
        short mask40 = (short)(flags & 0x4000);
        if (mask40 == 0 || (g_004c6538 - v) >= 1000) {
            g_00a68fc4 &= 0x3FFF;
            return;
        }
    }
do_work:
    if (g_00a2d7e4 == 0x310) { return; }
    if (flags & 0x8000u) {
        fn_4111d0(g_00a2d7cc, 1, 0x80,0x80,0x80,(short)(0x10 - hud_pad),0x10,(short)(0x2f - hud_pad),0x2f,
            0x20,0,0x3f,0,0x20,0x1f,0x3f,0x1f,
            g_00a365e0 + 0x1f, g_00a3660c, g_00a2d7d4);
    } else {
        int cval;
        if ((!g_00a366d7 && g_004c6560->b2f2 < 2) || (g_00a366d7 && g_004c6560->b2f2 >= 2))
            cval = 0xe0;
        else
            cval = 0xc0;
        fn_4111d0(g_00a2d7cc, 1, 0x80,0x80,0x80,(short)(0x10 - hud_pad),0x10,(short)(0x2f - hud_pad),0x2f,
            cval,0xe0,(u8)(cval+0x1f),0xe0,cval,0xff,(u8)(cval+0x1f),0xff,
            g_00a365e0 + 0x1f, g_00a3660c, g_00a2d7d4);
    }
    g_00a2d7cc += 0x28;
    g_00a2d7e4++;
}
