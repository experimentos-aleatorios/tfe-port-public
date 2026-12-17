/* m32/overrides/g26/t_453120.c -- Hor+ scale lateral frustum origin offset when --aspect 16:9 is active. */
extern int tfe_hal_aspect_is_wide(void);
extern int tfe_hal_aspect_width(int height);

typedef struct Obj {
    short x;
    short pad02;
    short y;
    short pad06;
    short pad08;
    unsigned short ang;
    unsigned char pad0c[0xe4];
    short outF0;
    short padF2;
    short outF4;
    short padF6;
    short outF8;
    short padFA;
    short outFC;
} Obj;

extern int g_00a69360;
extern int g_00a69364;
extern short __fastcall fn_40d010(int x);
extern short __fastcall fn_40cff0(int x);

void __fastcall t_453120(Obj *obj)
{
    int idx;
    int sinv;
    int cosv;
    int scale;

    idx = (obj->ang & 0xfff) << 4;
    sinv = (short)fn_40d010(idx);
    cosv = (short)fn_40cff0(idx);
    if (g_00a69360 || g_00a69364)
        scale = 362;
    else
        scale = 315;
    if (tfe_hal_aspect_is_wide()) {
        scale = (scale * tfe_hal_aspect_width(240) + 160) / 320;
    }
    obj->outF0 = (short)(obj->x + ((scale * cosv) >> 14));
    obj->outF8 = (short)(obj->x - ((scale * cosv) >> 14));
    obj->outF4 = (short)(obj->y + ((scale * sinv) >> 14));
    obj->outFC = (short)(obj->y - ((scale * sinv) >> 14));
}
