/* Imported semantic C from tfe-decomp-work/probes/screen_442f00/BEST_DRAFT.c */
#include <windows.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/*
 * PORT NOTES:
 * Target: PC.EXE VA 0x00442f00 (TU 23, GAME), 4790 B code / 4800 B span.
 * Semantics: menu entry renderer. It formats each entry's resource text with
 * the active substitutions, measures it, and emits textured quads (glyphs or
 * box frames) into the 0x28-byte primitive ring at g_00a2d800 / g_00a2d7c8.
 * The stack frame holds one shared text work buffer, one shared fn_42e260
 * output buffer and the per-entry state; the exact slot map was recovered
 * from the target and is pinned by `struct Locals` (0x74 bytes) followed by
 * text[0x80] and out[0x70] (frame 0x164).
 * Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c) under wibo 1.2.0.
 */
#pragma intrinsic(memcpy, strcpy, strcat)

typedef struct Entry Entry;
typedef struct Menu Menu;
typedef struct Vertex Vertex;
typedef struct Prim Prim;
typedef struct Settings Settings;
typedef struct VideoModeOut VideoModeOut;
typedef struct Locals Locals;

/* One 0x1c-byte menu entry. */
struct Entry {
    unsigned int f0;        /* +0x00 */
    unsigned int flags;     /* +0x04 */
    unsigned short f8;      /* +0x08 */
    unsigned short fA;      /* +0x0a */
    short fC;               /* +0x0c */
    short fE;               /* +0x0e */
    short f10;              /* +0x10 */
    unsigned short pad12;   /* +0x12 */
    unsigned int f14;       /* +0x14 */
    unsigned int f18;       /* +0x18 */
};

/* Menu object owning the entry table. */
struct Menu {
    Entry *entries;         /* +0x00 */
    unsigned char count;    /* +0x04 */
    unsigned char pad5;     /* +0x05 */
    unsigned char field6;   /* +0x06 */
    unsigned char field7;   /* +0x07 */
    unsigned char field8;   /* +0x08 */
    unsigned char flags9;   /* +0x09 */
    unsigned char padA[2];
    short fieldC;           /* +0x0c */
    short fieldE;           /* +0x0e */
};

/* One quad vertex. */
struct Vertex {
    short x, y;
    unsigned char u, v;
    short z;
};

/* 0x28-byte primitive submitted through fn_454d20 (AddPrim). */
struct Prim {
    unsigned char pad0[4];
    union {
        unsigned int color;
        struct { unsigned char r, g, b, code; } c;
    } col;
    Vertex v[4];
};

/* Global game settings reached through g_004b5c58. */
struct Settings {
    unsigned int flags;         /* +0x00 */
    char field_4;               /* +0x04 */
    char field_5;               /* +0x05 */
    unsigned char pad6[2];
    short field_8;              /* +0x08 */
    short field_a;              /* +0x0a */
    unsigned char pad_c[9];
    unsigned char field_15;     /* +0x15 */
    unsigned char pad16[0x4c];
    unsigned char field_62;     /* +0x62 */
    unsigned char pad63[1];
    unsigned int field_64;      /* +0x64 */
    short field_68;             /* +0x68 */
};

struct VideoModeOut {
    short modeIndex;
    short modeCount;
    short width;
    short height;
};

/* Stack locals below the two shared 0x80-byte buffers. */
struct Locals {
    unsigned char pad0[3];      /* 0x00 */
    unsigned char glyphIdx;     /* 0x03 */
    Entry *ent;                 /* 0x04 */
    unsigned char pad8[3];      /* 0x08 */
    unsigned char curCh;        /* 0x0b */
    int curY;                   /* 0x0c */
    Menu *menu;                 /* 0x10 */
    int endIdx;                 /* 0x14 */
    int i;                      /* 0x18 */
    int adv;                    /* 0x1c */
    int scale;                  /* 0x20 */
    unsigned int curColor;      /* 0x24 */
    unsigned char *ot;          /* 0x28 */
    unsigned char colLoop;      /* 0x2c */
    unsigned char pad2d[3];
    int save3;                  /* 0x30 */
    unsigned char pad34[2];
    unsigned short save2;       /* 0x36 */
    unsigned int mask;          /* 0x38 */
    unsigned int save1;         /* 0x3c */
    int w50;                    /* 0x40 */
    unsigned int fadeBot;       /* 0x44 */
    int shiftFlag;              /* 0x48 */
    unsigned int fadeTop;       /* 0x4c */
    char *p;                    /* 0x50 */
    unsigned char k2;           /* 0x54 */
    unsigned char pad55[3];
    unsigned int f14cache;      /* 0x58 */
    VideoModeOut vo;            /* 0x5c */
};

extern Settings *g_004b5c58;
extern int g_004c64a8;
extern char *g_004c64ac;
extern int g_004c64b4;
extern short g_004c6558;
extern unsigned char *g_00a2d7c4;
extern unsigned int g_00a2d7c8;
extern Prim *g_00a2d800;
extern unsigned short g_00a365de;
extern int g_00a365e0;
extern unsigned short g_00a36606;
extern unsigned int g_00a36608;
extern unsigned short g_00a3660a;
extern char *g_00a2d820[];
extern char *g_00a6a320[];
extern char *g_00a6a6a0[];
extern unsigned char g_004b3a08[];
extern unsigned char g_004b3a88[];
extern unsigned int g_00a68fd4;
extern unsigned char g_00a68fd6;
extern unsigned char g_004b5ac8;
extern char g_004b5acc;

extern const char g_004ad440[];
extern const char g_004ad444[];
extern const char g_004ad448[];
extern const char g_004ad450[];

extern int __fastcall fn_402620(int idx);
extern int __fastcall fn_406980(void);
extern void __fastcall fn_4111d0(Prim *obj, int flag,
                                 int a04, int a08, int a0c, int a10, int a14,
                                 int a18, int a1c, int a20, int a24, int a28,
                                 int a2c, int a30, int a34, int a38, int a3c,
                                 short a40, short a44, void *a48);
extern char * __fastcall fn_42e260(Menu *tbl, char *text, char *out, int section, int idx);
extern void __fastcall fn_42e350(char *str, int field);
extern int __fastcall fn_434a90(void);
extern int __fastcall fn_434ac0(void);
extern int __fastcall fn_436820(void);
extern short __fastcall fn_4424b0(const char *s);
extern void __fastcall fn_446af0(unsigned char *color, int fade);
extern void __fastcall fn_454d20(void *ot, Prim *prim);
extern int __fastcall fn_459b70(VideoModeOut *out);
extern char * __fastcall fn_459c90(char *src);

void __fastcall t_442f00(int unused, Menu *menu)
{
    Locals l;
    char text[0x84];
    char out[0x78];
    unsigned char w;
    unsigned char row;
    unsigned char colOff;
    int glyphX;
    unsigned char k;
    int val;
    int idx;
    char *q; /* string cursor */

    (void)unused;

    l.save1 = g_00a36608;
    l.save2 = g_00a3660a;
    l.save3 = g_00a365e0 - 1;
    l.ot = g_00a2d7c4;
    l.curColor = 0x000a3378u;
    l.curY = 0;
    l.i = 0;
    l.scale = 1;
    l.w50 = 0x140;
    l.ent = menu->entries;
    l.endIdx = menu->count;
    l.ent = menu->entries;
    l.curColor = l.curColor;
    l.menu = menu;
    if (menu->entries == 0)
        return;

    if (g_004b5c58->flags & 0x20000) {
        l.scale = 2;
        l.w50 = 0x280;
    }

    if ((g_004b5c58->flags & 0x40000) && (menu->flags9 & 0x20)) {
        l.curY = menu->field6;
        l.i = menu->field7;
        l.ent = menu->entries + l.i;
        l.endIdx = menu->fieldC + l.i;

        if (menu->fieldE != 0) {
            l.fadeTop = l.curColor;
            l.fadeBot = l.curColor;
            l.curY += menu->fieldE;
            fn_446af0((unsigned char *)&l.fadeTop, (-(int)menu->fieldE << 8) / 22);
            fn_446af0((unsigned char *)&l.fadeBot, (((int)menu->fieldE + 22) << 8) / 22);
            if (menu->flags9 & 0x80)
                menu->fieldE += -2;
            else
                menu->fieldE += 2;
            if (menu->fieldE != 0)
                l.endIdx++;
        }

        if (l.endIdx > (int)(unsigned char)menu->count)
            l.endIdx = (int)(unsigned char)menu->count;

        if ((g_004b5c58->flags & 0x40000) && menu->count > 6) {
            if (l.i != 0 && g_00a2d7c8 != 0x140) {
                g_00a2d800->v[0].x = 0x1ba;
                g_00a2d800->v[0].y = 0x16;
                g_00a2d800->v[1].x = 0x1c7;
                g_00a2d800->v[1].y = 0x16;
                g_00a2d800->v[2].x = 0x1ba;
                g_00a2d800->v[2].y = 0x23;
                g_00a2d800->v[3].x = 0x1c7;
                g_00a2d800->v[3].y = 0x23;
                g_00a2d800->v[0].u = 0x00;
                g_00a2d800->v[0].v = 0xb9;
                g_00a2d800->v[1].u = 0x0c;
                g_00a2d800->v[1].v = 0xb9;
                g_00a2d800->v[2].u = 0x00;
                g_00a2d800->v[2].v = 0xc5;
                g_00a2d800->v[3].u = 0x0c;
                g_00a2d800->v[3].v = 0xc5;
                g_00a2d800->v[1].z = (short)l.save3;
                g_00a2d800->v[0].z = (short)l.save1;
                g_00a2d800->col.c.r = 0x80;
                g_00a2d800->col.c.g = 0x80;
                g_00a2d800->col.c.b = 0x80;
                g_00a2d800->col.c.code = 0x2c;
                fn_454d20(l.ot, g_00a2d800);
                g_00a2d800++;
                g_00a2d7c8++;
            }
            if (l.endIdx != (int)(unsigned char)menu->count && g_00a2d7c8 != 0x140) {
                g_00a2d800->v[0].x = 0x1ba;
                g_00a2d800->v[0].y = 0xaa;
                g_00a2d800->v[1].x = 0x1c7;
                g_00a2d800->v[1].y = 0xaa;
                g_00a2d800->v[2].x = 0x1ba;
                g_00a2d800->v[2].y = 0xb7;
                g_00a2d800->v[3].x = 0x1c7;
                g_00a2d800->v[3].y = 0xb7;
                g_00a2d800->v[0].u = 0x0d;
                g_00a2d800->v[0].v = 0xb9;
                g_00a2d800->v[1].u = 0x19;
                g_00a2d800->v[1].v = 0xb9;
                g_00a2d800->v[2].u = 0x0d;
                g_00a2d800->v[2].v = 0xc5;
                g_00a2d800->v[3].u = 0x19;
                g_00a2d800->v[3].v = 0xc5;
                g_00a2d800->v[1].z = (short)l.save3;
                g_00a2d800->v[0].z = (short)l.save1;
                g_00a2d800->col.c.r = 0x80;
                g_00a2d800->col.c.g = 0x80;
                g_00a2d800->col.c.b = 0x80;
                g_00a2d800->col.c.code = 0x2c;
                fn_454d20(l.ot, g_00a2d800);
                g_00a2d800++;
                g_00a2d7c8++;
            }
        }
    }

    for (; l.i < l.endIdx; l.i++, l.ent++, l.curY += 0x16) {
        char *tp;
        Entry *e;

        if (g_00a2d7c8 == 0x140)
            continue;
        idx = l.i;
        tp = fn_42e260(l.menu, g_004c64ac, out, (int)(unsigned char)l.menu->field8, l.i);
        if (tp == 0)
            continue;

        if (l.ent->flags & 0x20000) {
            l.k2 = (unsigned char)fn_436820();
            if (g_004b5c58->field_64 & (1u << l.k2))
                continue;
            if (g_004b5c58->field_64 & (1u << ((int)l.k2 + 0x10)))
                continue;
        }

        e = l.ent;
        if ((e->flags & 0x0E000000) == 0) {
            if (e->flags & 0x40) {
                sprintf(text, tp, fn_434a90());
                tp = text;
            }
            if (e->flags & 0x20) {
                sprintf(text, tp, g_00a68fd6, g_00a68fd4 & 0xff, (g_00a68fd4 >> 8) & 0xff);
                tp = text;
            }
            if (e->flags & 0x80) {
                sprintf(text, tp, fn_434ac0());
                tp = text;
            }
            if ((e->flags & 0x8000) && e->f10 >= 0) {
                short f10 = e->f10;
                int m;
                const char *str;

                sprintf(text, g_004ad450, g_00a2d820[f10 & 0x1f], (f10 >> 5) & 7);
                m = fn_402620(idx - 2);
                if (m & (1u << ((unsigned char)f10 & 0x1f))) {
                    str = g_004ad440;
                } else if (m & (1u << (((unsigned char)f10 & 0x1f) + 0x10))) {
                    str = g_004ad444;
                } else {
                    str = g_004ad448;
                }
                strcat(text, str);
                tp = text;
            }
            if (e->flags & 0x10000) {
                val = (g_004b5c58->flags & 0x40000) ? (int)l.menu->fieldE : (int)g_004c6558;
                sprintf(text, tp, val + 1, g_00a2d820[val]);
                tp = text;
            }
            if (e->flags & 0x1000000) {
                val = ((int)g_004b5c58->field_15 * 10) / 100;
                sprintf(text, tp, val);
                tp = text;
            }
            if (l.ent->flags & 0x800) {
                l.ent->f10 = (short)fn_459b70(&l.vo);
                sprintf(text, tp, (int)l.vo.width, (int)l.vo.height);
                tp = text;
            }
            if (l.ent->flags & 0x800000) {
                if (g_004b5c58->flags & 0x800000)
                    fn_42e350(tp, 0);
                fn_42e350(tp, (g_004b5c58->flags & 0x2000000) ? 1 : 2);
            }
            if (l.ent->flags & 0x400000) {
                fn_42e350(tp, (g_004b5c58->field_62 & 1) ? 0 : 1);
            }
            if (l.ent->flags & 0x200000) {
                fn_42e350(tp, (g_004b5c58->field_62 & 2) ? 0 : 1);
            }
            if (l.ent->flags & 0x4000) {
                if ((unsigned char)l.menu->field8 == 0x23 && l.i == 0) {
                    fn_42e350(tp, fn_406980() ? 0 : 1);
                }
                if ((unsigned char)l.menu->field8 == 0x24 || (unsigned char)l.menu->field8 == 0x25) {
                    if (g_004c64b4 != 0 && g_004c64b4 == l.i + 1) {
                        tp = fn_42e260(l.menu, g_004c64ac, out, (int)(unsigned char)l.menu->field8, l.i);
                        q = tp;
                        while (*q != ':')
                            q++;
                        q++;
                        while (*++q)
                            *q = '?';
                    } else if (g_004c64a8 == 0x24) {
                        tp = fn_42e260(l.menu, g_004c64ac, out, (int)(unsigned char)l.menu->field8, l.i);
                        q = tp;
                        while (*q != ':')
                            q++;
                        q++;
                        strcpy(q + 1, fn_459c90(g_00a6a6a0[(unsigned short)l.menu->entries[l.i].fE]));
                    } else {
                        tp = fn_42e260(l.menu, g_004c64ac, out, (int)(unsigned char)l.menu->field8, l.i);
                        q = tp;
                        while (*q != ':')
                            q++;
                        q++;
                        strcpy(q + 1, fn_459c90(g_00a6a320[(unsigned short)l.menu->entries[l.i].fE]));
                    }
                }
            }

            val = (int)fn_4424b0(tp);
            if (g_004b5c58->flags & 0x20000)
                val <<= 1;
            if (l.ent->flags & 0x80000000u)
                l.ent->fC = (short)val;
            else
                l.ent->fC = (short)(val >> 1);
            if (!(l.ent->flags & 0x40000000))
                l.ent->fA = (short)(((l.w50 & 0xffff) - val) / 2);

            glyphX = (int)(unsigned short)l.ent->fA;
            if (l.menu->flags9 & 0x20) {
                l.curColor = 0x000a3378u;
                if (l.menu->fieldE != 0) {
                    if (l.i == (int)(unsigned char)l.menu->field7)
                        l.curColor = l.fadeTop;
                    if (l.i == l.endIdx - 1)
                        l.curColor = l.fadeBot;
                }
            } else {
                l.curY = (int)(unsigned short)l.ent->f8;
            }
            l.p = tp;
            l.mask = 1;
            l.f14cache = l.ent->f14;
            l.shiftFlag = 0;
            for (;;) {
                l.curCh = (unsigned char)*l.p++;
                if (l.curCh == 0)
                    break;
                if (l.curCh == 0x9f)
                    l.glyphIdx = 0x1f;
                else
                    l.glyphIdx = (unsigned char)(l.curCh - 0x20);
                /* advance arm moved to the else of the draw block */
                if (l.glyphIdx != 0) {

                row = g_004b3a88[l.glyphIdx];
                w = g_004b3a08[l.glyphIdx];
                l.adv = (int)w;
                if (g_004b5c58->flags & 0x20000)
                    l.adv = l.adv * 2;
                if (l.ent->flags & 0x80000000u)
                    l.adv = l.adv >> 1;

                colOff = 0;
                for (k = 0; k < l.glyphIdx; k++) {
                    if (g_004b3a88[k] == row)
                        colOff += g_004b3a08[k];
                }

                if (g_00a2d7c8 == 0x140)
                    break;

                g_00a2d800->v[0].z = (short)l.save1;
                g_00a2d800->v[1].z = (short)l.save3;
                if (l.curCh == 0x9f) {
                    g_00a2d800->v[2].x = (short)(glyphX + l.adv);
                    g_00a2d800->v[0].x = g_00a2d800->v[2].x;
                    g_00a2d800->v[3].x = (short)glyphX;
                    g_00a2d800->v[1].x = (short)glyphX;
                    g_00a2d800->v[1].y = (short)(l.curY + 0x12);
                    g_00a2d800->v[0].y = g_00a2d800->v[1].y;
                    g_00a2d800->v[3].y = (short)l.curY;
                    g_00a2d800->v[2].y = (short)l.curY;
                } else {
                    g_00a2d800->v[2].x = (short)glyphX;
                    g_00a2d800->v[0].x = (short)glyphX;
                    g_00a2d800->v[3].x = (short)(glyphX + l.adv);
                    g_00a2d800->v[1].x = g_00a2d800->v[3].x;
                    g_00a2d800->v[1].y = (short)l.curY;
                    g_00a2d800->v[0].y = (short)l.curY;
                    g_00a2d800->v[3].y = (short)(g_00a2d800->v[0].y + 0x12);
                    g_00a2d800->v[2].y = g_00a2d800->v[3].y;
                }
                g_00a2d800->v[2].u = colOff;
                g_00a2d800->v[0].u = colOff;
                g_00a2d800->v[3].u = (unsigned char)(colOff + w - 1);
                g_00a2d800->v[1].u = g_00a2d800->v[3].u;
                g_00a2d800->v[1].v = (unsigned char)(row + 0x80);
                g_00a2d800->v[0].v = g_00a2d800->v[1].v;
                g_00a2d800->v[3].v = (unsigned char)(row - 0x6f);
                g_00a2d800->v[2].v = g_00a2d800->v[3].v;

                if (l.ent->flags & 1) {
                    if ((g_004b5c58->flags & 0x40000) || (l.menu->flags9 & 0x20)) {
                        g_00a2d800->col.color = l.curColor;
                    } else {
                        g_00a2d800->col.color = 0x206060;
                        g_00a2d800->col.c.g = g_004b5ac8;
                    }
                } else if (l.ent->flags & 0x20000000) {
                    g_00a2d800->col.color = 0x408080;
                } else if (l.ent->flags & 0x200) {
                    g_00a2d800->col.color = 0x202070;
                } else {
                    g_00a2d800->col.color = l.curColor;
                }

                glyphX += l.adv + (l.scale & 0xffff);
                g_00a2d800->col.c.code = 0x2c;

                if (l.glyphIdx >= 0x5a) {
                    g_00a2d800->col.c.code &= 0xfd;
                    if (l.ent->flags & 0x100)
                        g_00a2d800->v[0].z = (short)l.save2;
                } else if ((l.f14cache & l.mask) != 0) {
                    g_00a2d800->col.c.code &= 0xfd;
                } else if (l.ent->flags & 0x600) {
                    l.ent->f18 = 0;
                    l.ent->f14 |= l.mask;
                    g_00a2d800->col.c.code &= 0xfd;
                } else {
                    g_00a2d800->v[0].z = (short)g_00a3660a;
                    l.shiftFlag = 1;
                    l.ent->f18 = 0;
                    l.ent->f14 |= l.mask;
                    g_00a2d800->col.c.code |= 2;
                }

                l.mask <<= 1;
                fn_454d20(l.ot, g_00a2d800);
                g_00a2d800++;
                g_00a2d7c8++;
                if (l.shiftFlag)
                    break;
                if (*l.p == 0)
                    l.ent->f14 = 0xFFFFFFFF;
            } else {
                if (l.ent->flags & 0x80000000u) {
                    if (g_004b5c58->flags & 0x20000)
                        glyphX += (g_004b3a08[0] & 0xff) + (l.scale & 0xffff);
                    else
                        glyphX += ((g_004b3a08[0] & 0xff) >> 1) + (l.scale & 0xffff);
                } else {
                    if (g_004b5c58->flags & 0x20000)
                        glyphX += (g_004b3a08[0] & 0xff) * 2 + (l.scale & 0xffff);
                    else
                        glyphX += (g_004b3a08[0] & 0xff) + (l.scale & 0xffff);
                }
                continue;
            }
            }
        } else {
            if (g_00a2d7c8 >= 0x13d)
                continue;
            g_00a2d800->v[0].z = (short)g_00a36606;
            g_00a2d800->v[1].z = (short)(g_00a365de - 1);
            g_00a2d800->v[2].x = 0x60;
            g_00a2d800->v[0].x = 0x60;
            if (l.ent->flags & 0x8000000) {
                g_00a2d800->v[3].x = (short)(g_004b5c58->field_8 + 0x60);
                g_00a2d800->v[1].x = g_00a2d800->v[3].x;
            }
            if (l.ent->flags & 0x4000000) {
                g_00a2d800->v[3].x = (short)(g_004b5c58->field_a + 0x60);
                g_00a2d800->v[1].x = g_00a2d800->v[3].x;
            }
            if (l.ent->flags & 0x2000000) {
                g_00a2d800->v[3].x = (short)(g_004b5c58->field_68 + 0x60);
                g_00a2d800->v[1].x = g_00a2d800->v[3].x;
            }
            g_00a2d800->v[1].y = (short)l.curY;
            g_00a2d800->v[0].y = (short)l.curY;
            g_00a2d800->v[3].y = (short)(g_00a2d800->v[0].y + 6);
            g_00a2d800->v[2].y = g_00a2d800->v[3].y;
            g_00a2d800->v[2].u = 0xc4;
            g_00a2d800->v[0].u = 0xc4;
            g_00a2d800->v[3].u = 0xc5;
            g_00a2d800->v[1].u = 0xc5;
            g_00a2d800->v[1].v = 0xd0;
            g_00a2d800->v[0].v = 0xd0;
            g_00a2d800->v[3].v = 0xd1;
            g_00a2d800->v[2].v = 0xd1;
            g_00a2d800->col.c.r = 0x80;
            g_00a2d800->col.c.g = 0x80;
            g_00a2d800->col.c.b = 0x80;
            g_00a2d800->col.c.code = 0x2c;
            fn_454d20(l.ot, g_00a2d800);
            g_00a2d800++;
            g_00a2d7c8++;

            g_00a2d800->v[0].z = (short)g_00a36606;
            g_00a2d800->v[1].z = (short)(g_00a365de - 1);
            g_00a2d800->v[2].x = 0x60;
            g_00a2d800->v[0].x = 0x60;
            g_00a2d800->v[3].x = 0xe0;
            g_00a2d800->v[1].x = 0xe0;
            g_00a2d800->v[1].y = (short)l.curY;
            g_00a2d800->v[0].y = (short)l.curY;
            g_00a2d800->v[3].y = (short)(g_00a2d800->v[0].y + 6);
            g_00a2d800->v[2].y = g_00a2d800->v[3].y;
            g_00a2d800->v[2].u = 0xcc;
            g_00a2d800->v[0].u = 0xcc;
            g_00a2d800->v[3].u = 0xcd;
            g_00a2d800->v[1].u = 0xcd;
            g_00a2d800->v[1].v = 0xc8;
            g_00a2d800->v[0].v = 0xc8;
            g_00a2d800->v[3].v = 0xc9;
            g_00a2d800->v[2].v = 0xc9;
            g_00a2d800->col.c.r = 0x80;
            g_00a2d800->col.c.g = 0x80;
            g_00a2d800->col.c.b = 0x80;
            g_00a2d800->col.c.code = 0x2c;
            fn_454d20(l.ot, g_00a2d800);
            g_00a2d800++;
            g_00a2d7c8++;

            g_00a2d800->v[0].z = (short)g_00a36606;
            g_00a2d800->v[1].z = (short)(g_00a365de - 1);
            g_00a2d800->v[2].x = 0x5e;
            g_00a2d800->v[0].x = 0x5e;
            g_00a2d800->v[3].x = 0xe2;
            g_00a2d800->v[1].x = 0xe2;
            g_00a2d800->v[1].y = (short)(l.curY - 2);
            g_00a2d800->v[0].y = (short)(l.curY - 2);
            g_00a2d800->v[3].y = (short)(g_00a2d800->v[0].y + 0xa);
            g_00a2d800->v[2].y = g_00a2d800->v[3].y;
            g_00a2d800->v[2].u = 0xc0;
            g_00a2d800->v[0].u = 0xc0;
            g_00a2d800->v[3].u = 0xc1;
            g_00a2d800->v[1].u = 0xc1;
            g_00a2d800->v[1].v = 0xd0;
            g_00a2d800->v[0].v = 0xd0;
            g_00a2d800->v[3].v = 0xd1;
            g_00a2d800->v[2].v = 0xd1;
            g_00a2d800->col.c.r = 0x80;
            g_00a2d800->col.c.g = 0x80;
            g_00a2d800->col.c.b = 0x80;
            g_00a2d800->col.c.code = 0x2c;
            fn_454d20(l.ot, g_00a2d800);
            g_00a2d800++;
            g_00a2d7c8++;
        }
    }

    if ((l.menu->flags9 & 0x20) && l.menu->fieldE != 0 &&
        (l.menu->flags9 & 0x80) && l.menu->fieldE == -22) {
        l.menu->flags9 &= 0x3f;
        l.menu->fieldE = 0;
        l.menu->entries[l.menu->field7].flags &= ~1u;
        l.menu->field7++;
        l.menu->entries[l.menu->field7].flags |= 1u;
    }

    g_004b5ac8 = (unsigned char)(g_004b5ac8 + g_004b5acc);
    if (g_004b5ac8 == 0x80 || g_004b5ac8 == 0x20)
        g_004b5acc = -g_004b5acc;

    if ((g_004b5c58->flags & 0x2010) && !(g_004b5c58->flags & 0x40000) &&
        g_00a2d7c8 != 0x140) {
        fn_4111d0(g_00a2d800, 1, 0, 0, 0, 0, 0, l.w50, 0xf0,
                  0xc4, 0xc8, 0xc5, 0xc9, 0xc4, 0xc8, 0xc5, 0xc9,
                  (short)(g_00a365de - 1), (short)g_00a36606, l.ot + 4);
        g_00a2d800++;
        g_00a2d7c8++;
    }
}
