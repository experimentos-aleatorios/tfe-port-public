/*
 * m32/overrides/g15/t_430630.c -- Testing cheat-flag hook for infinite energy shield (0x00430630).
 *
 * When TFE_CHEAT_INVINCIBLE is off, this is identical to ../tfe-decomp-2/src/g15/t_430630.c.
 */
extern unsigned int tfe_cheats_get_mask(void);

typedef struct Guard430630 { unsigned char pad[0x56]; unsigned short f56; } Guard430630;
typedef struct ByteSrc430630 { unsigned char pad[0x2f3]; unsigned char b2f3; } ByteSrc430630;
extern Guard430630 *g_004b5c58;
extern ByteSrc430630 *g_004c6560;
extern short g_00a68fcc;
extern int __fastcall fn_424b60(void *obj, int type, int a, unsigned char b);

int __fastcall t_430630(void *obj, int amount)
{
    Guard430630 *gp = g_004b5c58;
    short timer;
    int byteVal;
    int q;
    if (gp->f56 != 0) {
        timer = g_00a68fcc;
        if (timer != 0) {
            if (tfe_cheats_get_mask() & 1u) {
                byteVal = g_004c6560->b2f3;
                fn_424b60(obj, 0xE, 0xC0, (unsigned char)byteVal);
                return 0;
            }
            q = amount / 4;
            if ((int)timer <= q) {
                g_00a68fcc = 0;
                byteVal = g_004c6560->b2f3;
                amount -= timer;
                if (fn_424b60(0, 0x10, 0, (unsigned char)byteVal) == 0) return amount;
                return amount;
            }
            byteVal = g_004c6560->b2f3;
            fn_424b60(obj, 0xE, 0xC0, (unsigned char)byteVal);
            g_00a68fcc -= (short)q;
            return 0;
        }
    }
    byteVal = g_004c6560->b2f3;
    fn_424b60(obj, 0xE, 0x100C0, (unsigned char)byteVal);
    return amount;
}
