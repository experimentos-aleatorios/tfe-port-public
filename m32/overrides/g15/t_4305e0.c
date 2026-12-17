/*
 * m32/overrides/g15/t_4305e0.c -- Testing cheat-flag hook for player infinite health (0x004305e0).
 *
 * When TFE_CHEAT_INVINCIBLE is off, this is identical to ../tfe-decomp-2/src/g15/t_4305e0.c.
 */
extern unsigned int tfe_cheats_get_mask(void);

typedef struct HudFlags {
    short flags;
    short pad_02;
} HudFlags;

extern HudFlags g_00a68fc4;
extern short g_00a68fe4;
extern short g_00a68fe6;

typedef struct Obj {
    unsigned char pad0[0x248];
    unsigned char flags;
    unsigned char pad1[0x2c2 - 0x249];
    short f2c2;
} Obj;

void __fastcall t_4305e0(Obj *p, int d)
{
    if ((tfe_cheats_get_mask() & 1u) && (p->flags & 1) && d > 0) {
        return;
    }

    p->f2c2 -= (short)d;
    if (d <= 0) return;
    if (!(p->flags & 1)) return;
    if (g_00a68fc4.flags & 0x200) return;

    g_00a68fe6 = 0x7a;
    g_00a68fe4 = 0;
    g_00a68fc4.flags &= ~0x0c00;
    g_00a68fc4.flags |= 0x0200;
}
