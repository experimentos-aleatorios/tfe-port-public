/*
 * m32/compat/tfe_cheats.c -- Opt-in testing cheat mode for tfe-port.
 *
 * Disabled by default (mask == 0); enabled via CLI testing flags
 * (--cheats, --invincible, --stage-select, --stage <1..16>, --weapons, --items).
 *
 * Integrates cleanly with PC.EXE's native cheat system (g_004b5c58 +0x00/+0x14/+0x16/+0x17/
 * +0x1a..+0x56, native Page-12 Cheat & Stage Select menu) plus true infinite health/shield
 * and pre-loaded weapon magazines so every weapon fires immediately with unlimited ammo.
 */
#include "tfe_hal.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct TfeCheatSaveState {
    uint32_t flags00;      /* +0x00: 0x01000000 = native Unlimited (ammo + lives) */
    uint8_t  pad04[2];     /* +0x04 */
    uint8_t  lives;        /* +0x06 */
    uint8_t  pad07[0x0d];  /* +0x07 */
    uint8_t  weapons14;    /* +0x14: bitmask of extra weapons (7 = all 3 + pistol) */
    uint8_t  pad15;        /* +0x15 */
    uint8_t  unlock16;     /* +0x16: unlocked cheat menu rows (0x7f = all 7 / JOEL) */
    uint8_t  active17;     /* +0x17: active cheat flags (bit 0..6) */
    uint8_t  pad18[2];     /* +0x18 */
    int16_t  f1a;          /* +0x1a: item counter (99 under FANETTE) */
    int16_t  items1c[15];  /* +0x1c..+0x38: key/equipment item flags (1 under FANETTE) */
    int16_t  f3a;          /* +0x3a */
    int16_t  f3c;          /* +0x3c */
    int16_t  f3e;          /* +0x3e */
    int16_t  f40;          /* +0x40 */
    int16_t  f42;          /* +0x42: item counter (99 under FANETTE) */
    int16_t  ammo44;       /* +0x44: weapon 3 ammo (0x3de = 990) */
    int16_t  ammo46;       /* +0x46: weapon 2 reserve ammo (0x3de = 990) */
    int16_t  ammo48;       /* +0x48: weapon 1 reserve ammo (0x3de = 990) */
    int16_t  f4a;          /* +0x4a: consumable (99) */
    int16_t  f4c;          /* +0x4c: consumable (99) */
    int16_t  f4e;          /* +0x4e: consumable (99) */
    uint8_t  pad50[6];     /* +0x50 */
    int16_t  shield56;     /* +0x56: 1 = energy shield enabled (JEROME) */
} TfeCheatSaveState;

_Static_assert(offsetof(TfeCheatSaveState, lives)     == 0x06, "lives offset");
_Static_assert(offsetof(TfeCheatSaveState, weapons14) == 0x14, "weapons14 offset");
_Static_assert(offsetof(TfeCheatSaveState, unlock16)  == 0x16, "unlock16 offset");
_Static_assert(offsetof(TfeCheatSaveState, active17)  == 0x17, "active17 offset");
_Static_assert(offsetof(TfeCheatSaveState, f1a)       == 0x1a, "f1a offset");
_Static_assert(offsetof(TfeCheatSaveState, items1c)   == 0x1c, "items1c offset");
_Static_assert(offsetof(TfeCheatSaveState, f3a)       == 0x3a, "f3a offset");
_Static_assert(offsetof(TfeCheatSaveState, f42)       == 0x42, "f42 offset");
_Static_assert(offsetof(TfeCheatSaveState, ammo44)    == 0x44, "ammo44 offset");
_Static_assert(offsetof(TfeCheatSaveState, ammo48)    == 0x48, "ammo48 offset");
_Static_assert(offsetof(TfeCheatSaveState, f4a)       == 0x4a, "f4a offset");
_Static_assert(offsetof(TfeCheatSaveState, shield56)  == 0x56, "shield56 offset");

typedef struct TfeCheatPlayer {
    uint8_t  pad000[0x248];
    uint32_t flags248;     /* +0x248: bit 0 = player; 0x12180000 = dead/inactive/cutscene */
    uint8_t  pad24c[0x2c2 - 0x24c];
    int16_t  hp2c2;        /* +0x2c2: current health */
    uint8_t  pad2c4[0x2f2 - 0x2c4];
    uint8_t  type2f2;      /* +0x2f2: actor archetype index into g_00a362d4 */
} TfeCheatPlayer;

typedef struct TfeCheatHpEntry {
    uint16_t max_hp;
    uint8_t  pad[14];
} TfeCheatHpEntry; /* stride 0x10 */

extern TfeCheatSaveState *g_004b5c58;
extern TfeCheatPlayer    *g_004c6560;
extern TfeCheatHpEntry    g_00a362d4[];
extern uint16_t           g_00a68fcc;  /* energy shield meter */
extern uint8_t            g_00a69008;  /* weapon 0 magazine (max 10) */
extern uint8_t            g_00a69009;  /* weapon 3 magazine byte (checked by t_431b10) */
extern uint8_t            g_00a6900a;  /* weapon 2 magazine (max 30) */
extern uint8_t            g_00a6900b;  /* weapon 1 magazine (max 30) */

static uint32_t g_tfe_cheat_mask = 0;
static int      g_tfe_start_stage = -1; /* -1 = default (Stage 1 / Nucleolab), 0..15 = stage */

void tfe_cheats_enable(uint32_t mask)
{
    g_tfe_cheat_mask |= mask;
}

uint32_t tfe_cheats_get_mask(void)
{
    return g_tfe_cheat_mask;
}

void tfe_cheats_set_start_stage(int stage_zero_based)
{
    if (stage_zero_based < 0) {
        g_tfe_start_stage = -1;
    } else if (stage_zero_based > 15) {
        g_tfe_start_stage = 15;
    } else {
        g_tfe_start_stage = stage_zero_based;
    }
}

int tfe_cheats_get_start_stage(void)
{
    return g_tfe_start_stage;
}

static void top_up_weapons_and_ammo(TfeCheatSaveState *s, uint32_t mask)
{
    if (mask & TFE_CHEAT_WEAPONS) {
        s->weapons14 |= 7u;
        if (s->ammo44 < 0x3de) s->ammo44 = 0x3de;
        if (s->ammo46 < 0x3de) s->ammo46 = 0x3de;
        if (s->ammo48 < 0x3de) s->ammo48 = 0x3de;
        s->active17 |= 0x10u;
    }
    if (mask & (TFE_CHEAT_UNLIM_AMMO | TFE_CHEAT_WEAPONS)) {
        if (g_00a69008 == 0) g_00a69008 = 10;
        if (g_00a69009 == 0) g_00a69009 = 30;
        if (g_00a6900a == 0) g_00a6900a = 30;
        if (g_00a6900b == 0) g_00a6900b = 30;
    }
    if (mask & TFE_CHEAT_UNLIM_AMMO) {
        s->flags00 |= 0x01000000u; /* native DAVID Unlimited flag (ammo + lives) */
        if (s->lives < 10) s->lives = 10;
        s->active17 |= 0x02u;
    }
}

static void grant_all_items_once(TfeCheatSaveState *s)
{
    /* Matches native FANETTE cheat in t_403d70.c (lines 299-314), excluding the
     * five script-trigger slots f24/f3a/f3c/f3e/f40 so level progression never breaks. */
    if (!(s->active17 & 0x20u)) {
        int j;
        for (j = 0; j < 15; j++) {
            s->items1c[j] = 1;
        }
        /* Clear f24 (index 4 in items1c: 0x1c + 4*2 = 0x24) plus f3a..f40 just like PC.EXE */
        s->items1c[4] = 0;
        s->f3a = 0;
        s->f3c = 0;
        s->f3e = 0;
        s->f40 = 0;
        s->active17 |= 0x20u;
    }
    if (s->f1a < 99) s->f1a = 99;
    if (s->f42 < 99) s->f42 = 99;
    if (s->f4a < 99) s->f4a = 99;
    if (s->f4c < 99) s->f4c = 99;
    if (s->f4e < 99) s->f4e = 99;
}

void tfe_cheats_on_stage_enter(void)
{
    uint32_t mask = g_tfe_cheat_mask;
    TfeCheatSaveState *s;

    if (mask == 0 || g_004b5c58 == NULL)
        return;

    s = g_004b5c58;
    if (mask & TFE_CHEAT_INVINCIBLE) {
        s->shield56 = 1;
        s->active17 |= 0x08u;
    }
    if (mask & (TFE_CHEAT_WEAPONS | TFE_CHEAT_UNLIM_AMMO)) {
        top_up_weapons_and_ammo(s, mask);
    }
    if (mask & TFE_CHEAT_ITEMS) {
        grant_all_items_once(s);
    }
    tfe_cheats_on_gameplay_tick();
    tfe_debug_log("CHEAT", "stage enter applied (mask=0x%02x flags00=0x%08x w14=0x%02x shield=%d mags=%u/%u/%u/%u)",
                  mask, s->flags00, (unsigned)s->weapons14, (int)s->shield56,
                  (unsigned)g_00a69008, (unsigned)g_00a6900b,
                  (unsigned)g_00a6900a, (unsigned)g_00a69009);
}

void tfe_cheats_on_gameplay_tick(void)
{
    uint32_t mask = g_tfe_cheat_mask;
    TfeCheatSaveState *s;

    if (mask == 0 || g_004b5c58 == NULL)
        return;

    s = g_004b5c58;

    if (mask & TFE_CHEAT_INVINCIBLE) {
        TfeCheatPlayer *p = g_004c6560;
        s->shield56 = 1;
        if (p != NULL && (p->flags248 & 1u) != 0 && (p->flags248 & 0x12180000u) == 0) {
            uint16_t max_hp = g_00a362d4[p->type2f2].max_hp;
            if (max_hp > 0) {
                if (p->hp2c2 < (int16_t)max_hp)
                    p->hp2c2 = (int16_t)max_hp;
                if (g_00a68fcc < max_hp)
                    g_00a68fcc = max_hp;
            }
        }
    }

    if (mask & (TFE_CHEAT_WEAPONS | TFE_CHEAT_UNLIM_AMMO)) {
        top_up_weapons_and_ammo(s, mask);
    }

    if ((mask & TFE_CHEAT_ITEMS) && (mask & TFE_CHEAT_UNLIM_AMMO)) {
        if (s->f1a < 99) s->f1a = 99;
        if (s->f42 < 99) s->f42 = 99;
        if (s->f4a < 99) s->f4a = 99;
        if (s->f4c < 99) s->f4c = 99;
        if (s->f4e < 99) s->f4e = 99;
    }
}
