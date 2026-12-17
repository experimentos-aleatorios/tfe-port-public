/*
 * m32/overrides/g00/t_405270.c -- Testing cheat-flag hook for Main Menu cheat init (0x00405270).
 *
 * When no testing cheat flags are passed (tfe_cheats_get_mask() == 0), this is
 * identical to ../tfe-decomp-2/src/g00/t_405270.c.
 */
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

extern unsigned int tfe_cheats_get_mask(void);
extern int tfe_cheats_get_start_stage(void);

typedef struct Obj48 {
    unsigned char *p0;
    unsigned char pad[0x40];
    unsigned char f44;
    unsigned char f45;
} Obj48;

typedef struct Ctrl {
    unsigned char pad[0x16];
    unsigned char m16;
    unsigned char m17;
} Ctrl;

typedef struct Slot28 {
    unsigned int f00;
    unsigned int flags;
    unsigned int pad[5];
} Slot28;

extern Ctrl *g_004b5c58;
extern Slot28 *g_004ae430;
extern unsigned char g_004c634c;
extern Obj48 g_004ad100[8];

void __fastcall t_405270(void)
{
    int i;
    unsigned int cheat_mask = tfe_cheats_get_mask();

    if (cheat_mask != 0) {
        if (cheat_mask & (1u << 1)) /* TFE_CHEAT_STAGE_SELECT: unlock all 7 native cheats (JOEL) */
            g_004b5c58->m16 |= 0x7fu;
        if (cheat_mask & (1u << 4)) /* TFE_CHEAT_UNLIM_AMMO: Unlimited (DAVID) */
            g_004b5c58->m17 |= 0x02u;
        if (cheat_mask & (1u << 0)) /* TFE_CHEAT_INVINCIBLE: Shield (JEROME) */
            g_004b5c58->m17 |= 0x08u;
        if (cheat_mask & (1u << 2)) /* TFE_CHEAT_WEAPONS: All weapons (OLIVIER) */
            g_004b5c58->m17 |= 0x10u;
        if (cheat_mask & (1u << 3)) /* TFE_CHEAT_ITEMS: All objects (FANETTE) */
            g_004b5c58->m17 |= 0x20u;
    }

    for (i = 0; i < 8; i++) {
        int v = i;
        if (i > 6) v = 6;
        g_004ad100[i].f45 = (unsigned char)v;
        g_004ad100[i].f44 = 0;
        if (g_004ad100[i].p0) *g_004ad100[i].p0 = 0;
        if (i < 8) {
            int bit = 1 << i;
            if (g_004b5c58->m16 & (unsigned char)bit) {
                g_004c634c = 1;
                g_004ae430[v].flags &= ~0x400u;
                g_004ae430[v].flags |= 3u;
            }
            if (g_004b5c58->m17 & (unsigned char)bit) {
                if (g_004ad100[i].p0) *g_004ad100[i].p0 = 1;
            }
        }
    }

    if ((cheat_mask & (1u << 1)) && tfe_cheats_get_start_stage() >= 0) {
        if (g_004ad100[0].p0)
            *g_004ad100[0].p0 = (unsigned char)tfe_cheats_get_start_stage();
    }
}
