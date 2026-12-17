/* Imported semantic C from tfe-decomp/probes/r_41f100/READABLE.c */
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
/*
 * probes/r_41f100/DRAFT.c -- Clean C reconstruction of 0x0041f100 (DRAFT)
 *
 * PORT NOTES:
 * - Target: PC.EXE VA 0x0041f100..0x0041f47f (895 B code / 896 B span, TU 12 / GAME).
 * - Status: DRAFT.
 * - Matching status:
 *   * +0x000..+0x080 (prologue, mask ternary, cx/cz grid calc) is 100% exact.
 *   * +0x2c6..+0x37e (41-entry g_00a30b5c entity AABB collision loop with abs())
 *     is 100% exact.
 * - Remaining diff note:
 *   1) At +0x81..+0x93, CL 11.00.7022 CSEs `base + cx` between Loop 1 and Loop 2,
 *      placing row in [esp+0x18] instead of [esp+0x2c]. Target keeps cx in
 *      [esp+0x20], row_ptr in [esp+0x18], row in [esp+0x2c].
 *   2) SIB base/index swap in g_00a2fa00[idx*9] accesses (1-byte diffs).
 */
typedef struct Ent41f100 {
    unsigned char pad0[0x200];
    int x;
    unsigned char pad204[4];
    int z;
    unsigned char pad20c[0x248 - 0x20c];
    unsigned int f248;
    unsigned char pad24c[0x294 - 0x24c];
    unsigned int f294;
    unsigned char pad298[0x2b6 - 0x298];
    short f2b6;
    short f2b8;
    unsigned char pad2ba[0x2c2 - 0x2ba];
    short f2c2;
    unsigned char pad2c4[0x2fb - 0x2c4];
    unsigned char f2fb;
} Ent41f100;

extern unsigned short __fastcall fn_41bc10(
    int idx, int neg1, int mask, int x, int z, Ent41f100 *self, int zero);

extern void *g_00a35f98;
extern int g_00a5c204;
extern struct { unsigned int flags; unsigned char rest[32]; } *g_00a2fa00;
extern Ent41f100 *g_00a30b5c[41];

int __fastcall t_41f100(Ent41f100 *self, int x, int z, int row)
{
    int cx_save;
    unsigned short *base;
    int mask;
    int cx, cz;
    int res;
    unsigned short *row_ptr;
    unsigned short *p2;
    int self_r;
    Ent41f100 **ep;

    base = (unsigned short *)((unsigned char *)g_00a35f98 + 4);
    res = 0;
    self->f2b6 = (short)row;
    self->f2b8 = 0;
    mask = (self->f248 & 1) ? 0x800 : 0x48080800;

    cx = x / 512;
    cz = z / 512;
    g_00a5c204 = 0;
    if (cx != 0)
        cx--;
    if (cz != 0)
        cz--;

    cx += (cz * 512) / 8;
    /* row offset computed once */
    cx_save = cx + 1;
    p2 = (unsigned short *)(cx_save - 1);
    row_ptr = base + cx;
    row = 0;

    for (;;) {
        unsigned int idx;
        unsigned short *p;

        p = (unsigned short *)((unsigned char *)base + *row_ptr);

        idx = *p++;
        while (idx != 0xffff) {
            if (!(g_00a2fa00[idx].flags & 0x20)) {
                res = fn_41bc10((int)idx, -1, mask, x, z, self, 0);
                if (res != 0)
                    goto done_grid;
                g_00a2fa00[idx].flags |= 0x20;
            }
            idx = *p++;
        }

        idx = *p++;
        while (idx != 0xffff) {
            if (!(g_00a2fa00[idx].flags & 0x20)) {
                res = fn_41bc10((int)idx, -1, mask, x, z, self, 0);
                if (res != 0)
                    goto done_grid;
                g_00a2fa00[idx].flags |= 0x20;
            }
            idx = *p++;
        }

        idx = *p++;
        while (idx != 0xffff) {
            if (!(g_00a2fa00[idx].flags & 0x20)) {
                res = fn_41bc10((int)idx, -1, mask, x, z, self, 0);
                if (res != 0)
                    goto done_grid;
                g_00a2fa00[idx].flags |= 0x20;
            }
            idx = *p++;
        }

        row++;
        row_ptr += 64;
        if (row >= 3)
            break;
    }

done_grid:
    {
        int i;
        p2 = base + cx_save - 1;
        for (i = 3; i != 0; i--) {
            unsigned short *p = (unsigned short *)((unsigned char *)base + *p2);
            unsigned int idx;

            idx = *p++;
            while (idx != 0xffff) {
                g_00a2fa00[idx].flags &= ~0x20;
                idx = *p++;
            }

            idx = *p++;
            while (idx != 0xffff) {
                g_00a2fa00[idx].flags &= ~0x20;
                idx = *p++;
            }

            idx = *p++;
            while (idx != 0xffff) {
                g_00a2fa00[idx].flags &= ~0x20;
                idx = *p++;
            }
            p2 += 64;
        }
    }
    if (res != 0)
        return 1;

    self_r = self->f2fb;
    for (ep = g_00a30b5c; (int)ep < (int)(g_00a30b5c + 41); ep++) {
        Ent41f100 *e = *ep;
        int ex, ez, dist;
        if (e == 0)
            continue;
        if (!(self->f248 & 1) && (e->f248 & 1))
            goto check_self;
        if (e->f248 & 0x12000000)
            continue;
        if ((e->f294 & 0x40000000) && e->f2c2 <= 0)
            continue;
    check_self:
        if (e == self)
            continue;
        ex = e->x >> 8;
        ez = e->z >> 8;
        dist = e->f2fb + self_r;
        if (abs(x - ex) > dist)
            continue;
        if (abs(z - ez) > dist)
            continue;
        return 1;
    }

    return 0;
}
