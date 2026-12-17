/*
 * work/tu_scaffolds/tu024/semantic/s_444db0.c
 *
 * STATUS: SEMANTIC_C_ONLY (NOT byte-exact tracked src/; live link uses exact
 *         carrier work/rebuild/m3_exact/car_text_019_00444db0.obj).
 *
 * Target: PC.EXE VA 0x00444db0..0x00445000 (592 B span, 586 B code, TU 24, GAME).
 * Calling convention: __fastcall(GridEntity *self, int old_cell, int new_cell,
 *                                int *pts, int idx)  [ret 0x0c]
 *
 * Semantics:
 *   Moves an entity's 16-bit ID (self->id, +0x78) from bucket `old_cell` to
 *   bucket `new_cell` inside the packed 2D spatial grid at `g_00a35f98`:
 *     - header[0] (`empty_off`, +0x00): sentinel byte offset marking empty cells.
 *     - offsets[] (`+0x04`): array of 16-bit byte offsets relative to `offsets`.
 *     - lists (`(char *)offsets + offsets[cell]`): packed 0xFFFF-terminated arrays
 *       of 16-bit entity IDs.
 *   Updates the entity's cached position (`self->pts[idx] = pts[idx]` when `pts`
 *   is non-null; otherwise copies `self->sub->sx`/`sz` into `self->f6e`/`f70`),
 *   then compacts forward (`old_cell < new_cell`, subtracting 2 from intervening
 *   non-empty cell offsets once `self->id` is skipped) or shifts backward
 *   (`old_cell > new_cell`, adding 2 to intervening non-empty cell offsets) and
 *   writes `self->id` into the freed slot in `new_cell`.
 *
 * Caller in TU 24: src/g24/t_445000.c (immediately follows 0x00444db0).
 * Companion grid reader: src/g24/t_445a10.c.
 */

#include "tfe_scene.h"

typedef struct SpatialGrid {
    unsigned short empty_off;   /* +0x00 */
    unsigned short pad_02;      /* +0x02 */
    unsigned short offsets[1];  /* +0x04 */
} SpatialGrid;

typedef struct GridEntity {
    WorldCell *sub;             /* +0x00 */
    unsigned char pad_04[8];    /* +0x04 */
    int pts[24];                /* +0x0c */
    short pad_6c;               /* +0x6c */
    short f6e;                  /* +0x6e */
    short f70;                  /* +0x70 */
    short pad_72[3];            /* +0x72 */
    short id;                   /* +0x78 */
    unsigned char flags;        /* +0x7a */
} GridEntity;

extern SpatialGrid *g_00a35f98;

void __fastcall t_444db0(GridEntity *self, int old_cell, int new_cell, int *pts, int idx)
{
    SpatialGrid *grid;
    unsigned char *base;
    unsigned short *offsets;
    int shift;

    grid = g_00a35f98;
    offsets = grid->offsets;
    base = (unsigned char *)offsets;
    shift = 0;

    if (old_cell < new_cell) {
        unsigned short new_off = offsets[new_cell];
        unsigned short old_off = offsets[old_cell];
        unsigned short *wp = (unsigned short *)(base + old_off);
        unsigned short *new_p = (unsigned short *)(base + new_off);

        if (wp != new_p && new_off != grid->empty_off) {
            unsigned short *off_p;
            unsigned short *rp;

            if (pts != 0) {
                self->pts[idx] = pts[idx];
            } else {
                WorldCell *sub = self->sub;
                self->f6e = sub->sx;
                self->f70 = sub->sz;
            }

            off_p = &offsets[old_cell + 1];
            rp = wp;
            for (;;) {
                unsigned short v = *rp;
                if (v == 0xFFFFu) {
                    while (*off_p == grid->empty_off) {
                        off_p++;
                    }
                    *off_p -= (unsigned short)shift;
                    off_p++;
                    while (*off_p == grid->empty_off) {
                        off_p++;
                    }
                    *wp++ = *rp++;
                    if (off_p >= &offsets[new_cell + 1]) {
                        break;
                    }
                } else if (shift == 0 && (int)v == (int)self->id) {
                    rp++;
                    shift = 2;
                } else {
                    *wp++ = v;
                    rp++;
                }
            }
            *wp = (unsigned short)self->id;
        }
    }

    if (old_cell > new_cell) {
        unsigned short *off_p = &offsets[old_cell];
        unsigned short *stop_off_p = &offsets[new_cell];
        unsigned short old_off = *off_p;
        unsigned short new_off = *stop_off_p;
        unsigned short *wp = (unsigned short *)(base + old_off);
        unsigned short *new_p = (unsigned short *)(base + new_off);

        if (wp != new_p && new_off != grid->empty_off) {
            unsigned short *rp;

            if (pts != 0) {
                self->pts[idx] = pts[idx];
            } else {
                WorldCell *sub = self->sub;
                self->f6e = sub->sx;
                self->f70 = sub->sz;
            }

            while (*wp != 0xFFFFu) {
                wp++;
            }
            wp--;
            rp = wp;
            for (;;) {
                unsigned short v = *rp;
                if (v == 0xFFFFu) {
                    while (*off_p == grid->empty_off) {
                        off_p--;
                    }
                    *off_p += (unsigned short)shift;
                    off_p--;
                    while (*off_p == grid->empty_off) {
                        off_p--;
                    }
                    *wp-- = *rp--;
                    if (off_p <= stop_off_p) {
                        break;
                    }
                } else if (shift == 0 && (int)v == (int)self->id) {
                    rp--;
                    shift = 2;
                } else {
                    *wp-- = v;
                    rp--;
                }
            }
            *wp = (unsigned short)self->id;
        }
    }
}
