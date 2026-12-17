/* Imported semantic C from tfe-decomp-work/probes/screen_41df30/BEST_DRAFT.c */
/*
 * 0x0041df30 -- TU 12 (GAME).
 *
 * PORT NOTES:
 *  - __fastcall; self arrives in ECX and stays in EBP. Frame is
 *    sub esp,0x28 followed by ebx/ebp/esi/edi saves.
 *  - f10 is the flags word forwarded to fn_41bc10; it is chosen from the
 *    entity's phase/model/state before the draw flags are reset.
 *  - Cell hash: ((y / 512) * 512) / 8 + (x / 512).
 *  - g_00a35f98 is the cell table; the word at index cellIdx is a byte
 *    offset to the entity-id list of that cell.
 *  - The scan table is walked through its id field: a record is 0x7c bytes
 *    with id/flags at +0x78/+0x7a, so the owning record of an id starts at
 *    (char *)&g_00a2fc54[i] - 0x78.
 */

typedef struct ScanEntry {
    unsigned char pad00[0x78];
    short id;
    short flags;
} ScanEntry;

typedef struct AnimInfo {
    unsigned int field0;
    unsigned char pad4[0x20];
} AnimInfo;

typedef struct Entity {
    unsigned char pad000[0x200];
    int f200;
    unsigned char pad204[4];
    int f208;
    unsigned char pad20c[0xc];
    short f218;
    short f21a;
    short f21c;
    unsigned char pad21e[0x2a];
    unsigned int flags248;
    unsigned int flags24c;
    unsigned int flags250;
    unsigned char pad254[0x40];
    unsigned int f294;
    unsigned char pad298[0x20];
    short f2b8;
    unsigned char pad2ba[2];
    short f2bc;
    short f2be;
    unsigned char pad2c0[0x2a];
    unsigned char f2ea;
    unsigned char f2eb;
    unsigned char f2ec;
    unsigned char f2ed;
    unsigned char pad2ee[3];
    unsigned char f2f1;
    unsigned char pad2f2[0x12];
    unsigned char f304;
    unsigned char f305;
    unsigned char pad306[3];
    unsigned char f309;
    unsigned char pad30a[6];
} Entity;

typedef struct Param {
    int f00;
    int f04;
    int f08;
    int f0c;
} Param;

extern AnimInfo *g_00a2fa00;
extern ScanEntry g_00a2fbdc[32];
extern unsigned char *g_00a35f98;
extern short *g_00a5c200;
extern int g_00a5c204;
extern int g_00a5c000[];
extern int g_00a5c210;
extern int g_00a5c218;
extern int g_00a5c220;

extern short __fastcall fn_41bc10(int idx, int slot, unsigned int flags, int x, int y, Entity *self, void *entry);
extern void __fastcall fn_41e560(Entity *self, Param *param);
extern int __fastcall fn_41e620(Entity *self, Param *param);
extern void __fastcall fn_41e6e0(Entity *self, Param *param);
extern int __fastcall fn_41ea50(Entity *self, int x, int y);
extern int __fastcall fn_42f7e0(Entity *self);
extern void __fastcall fn_43b0f0(short key, Param *out);
extern void *__fastcall fn_445950(unsigned short key);

#pragma warning(disable:4234)
void __fastcall t_41df30(Entity *self)
{
    unsigned int f10;
    int cellIdx;
    unsigned char *gridBase;
    int gx, gy;
    short *cell;
    int i;
    ScanEntry *e;
    unsigned short *p;
    unsigned int idx;
    Param localParam;

    if (self->f2f1 & 0x0c)
        return;
    if (self->flags248 & 0x20000000u)
        return;
    if (self->flags250 & 0x00010000u)
        return;

    if (self->flags248 & 1u) {
        if (self->f304 == 5 || self->f304 == 8)
            f10 = 0x40000800u;
        else if (self->f304 == 7 || self->f304 == 6 ||
                 fn_42f7e0(self) != 0 || self->f305 == 4 ||
                 (self->f309 >= 0x41 && self->f309 <= 0x50))
            f10 = 0x48000800u;
        else
            f10 = 0x00000800u;
    } else {
        if (self->f305 == 0x10 || self->f305 == 0x11 || self->f305 == 0x13 ||
            self->f309 == 0x35 || self->f309 == 0x37 ||
            self->f309 == 0x34 || self->f309 == 0x36)
            f10 = 0x00080800u;
        else
            f10 = (self->flags250 & 0x00400000u) ? 0x00080800u : 0x90080800u;
    }

    self->flags250 &= ~0x00400000u;
    g_00a5c220 = 0;
    g_00a5c204 = 1;
    self->flags248 &= 0xf7ffebe9u;
    self->flags24c &= 0xf9fffffeu;
    cell = &self->f218;
    gx = (cell[0] + self->f200) >> 8;
    gy = (self->f208 - cell[2]) >> 8;
    g_00a5c200 = cell;
    cellIdx = gy / 512 * 512 / 8 + gx / 512;
    gridBase = g_00a35f98 + 4;

    e = g_00a2fbdc;
    for (i = 0; i < 32; i++, e++) {
        if (e->flags) {
            fn_41bc10(e->id, -1, f10, gx, gy, self, e);
            g_00a2fa00[e->id].field0 |= 0x20u;
        }
    }

    p = (unsigned short *)(gridBase + ((unsigned short *)gridBase)[cellIdx]);
    for (idx = *p++; idx != 0xffffu; idx = *p++) {
        if (!(g_00a2fa00[idx].field0 & 0x20u)) {
            fn_41bc10(idx, -1, f10, gx, gy, self, 0);
            g_00a2fa00[idx].field0 |= 0x20u;
        }
    }

    i = 0x20;
    e = g_00a2fbdc;
    do {
        g_00a2fa00[e->id].field0 &= ~0x20u;
        e++;
    } while (--i);

    p = (unsigned short *)(gridBase + ((unsigned short *)gridBase)[cellIdx]);
    idx = *p++;
    while (idx != 0xffffu) {
        g_00a2fa00[idx].field0 &= ~0x20u;
        idx = *p++;
    }

    fn_41ea50(self, gx, gy);

    if (g_00a5c220 != 0) {
        int di;
        g_00a5c200[0] = g_00a5c200[2] = 0;
        g_00a5c204 = 0;
        g_00a5c210 = 0;
        g_00a5c218 = 0;
        for (i = 0; i < g_00a5c220; i++) {
            int *q = g_00a5c000 + i * 4;
            int cx = (q[0] + self->f200) >> 8;
            int cy = (self->f208 - q[2]) >> 8;
            int ci = cx / 512 + cy / 512 * 512 / 8;
            int j;
            ScanEntry *s = g_00a2fbdc;
            for (j = 0; j < 32; j++, s++) {
                if (s->flags) {
                    int sid = s->id;
                    if (!(g_00a2fa00[sid].field0 & 0x20u) &&
                        fn_41bc10(sid, -1, f10, cx, cy, self, s))
                        goto mark;
                }
            }
            di = (int)(gridBase + ((unsigned short *)gridBase)[ci]);
            idx = *(unsigned short *)di;
            di += 2;
            while (idx != 0xffffu) {
                if (!(g_00a2fa00[idx].field0 & 0x20u)) {
                    unsigned int dv = (unsigned int)di;
                    g_00a2fa00[idx].field0 |= 0x20u;
                    if (fn_41bc10(idx, i, f10, cx, cy, self, 0))
                        goto mark;
                    di = (int)dv;
                }
                idx = *(unsigned short *)di;
                di += 2;
            }
            if (fn_41ea50(self, cx, cy))
                goto mark;
            if (q[0] * q[0] + q[2] * q[2] <
                g_00a5c200[2] * g_00a5c200[2] + g_00a5c200[0] * g_00a5c200[0])
                goto mark;
            g_00a5c200[0] = (short)q[0];
            g_00a5c200[2] = (short)q[2];
mark:
            e = g_00a2fbdc;
            for (j = 0; j < 32; j++, e++)
                g_00a2fa00[e->id].field0 &= ~0x20u;

            di = (int)(gridBase + ((unsigned short *)gridBase)[ci]);
            idx = *(unsigned short *)di;
            di += 2;
            while (idx != 0xffffu) {
                g_00a2fa00[idx].field0 &= ~0x20u;
                idx = *(unsigned short *)di;
                di += 2;
            }
        }
        if (fn_445950(self->f2bc))
            goto done;
        if (g_00a5c210 == 0 && g_00a5c218 == 0)
            goto done;

    g_00a5c200[0] += g_00a5c210;
    g_00a5c200[2] += g_00a5c218;
    if (fn_41ea50(self,
                  (g_00a5c200[0] + self->f200) >> 8,
                  (self->f208 - g_00a5c200[2]) >> 8)) {
        g_00a5c200[0] -= g_00a5c210;
        g_00a5c200[2] -= g_00a5c218;
        } else {
            self->flags248 |= 2u;
        }
    }

done:
    if (self->f2ec)
        return;
    if (self->flags248 & 1u) {
        fn_43b0f0(self->f2be, &localParam);
        fn_41e6e0(self, &localParam);
    }
    fn_43b0f0(self->f2bc, &localParam);
    fn_41e560(self, &localParam);
    if (self->f2bc != self->f2be)
        fn_41e620(self, &localParam);
    if ((self->f294 & 0x1000u) || (self->flags248 & 0x20u))
        self->f2b8 += self->f21a >> 4;
}
