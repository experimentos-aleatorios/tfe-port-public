/*
 * m32/semantic/s_4029c0.c -- Clean semantic C for PC.EXE 0x004029c0 (2,592 B span, TU000)
 *
 * Main-menu page item formatter, slider/bar layout, and proportional bitmap-font
 * PolyFT4 renderer for the active menu page g_004ae370[g_004c6334].
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct MenuItem {
    char *str;          /* +0x00 */
    uint32_t flags;     /* +0x04 */
    int16_t y;          /* +0x08 */
    int16_t x;          /* +0x0a */
    uint16_t pad0c;     /* +0x0c */
    uint16_t action;    /* +0x0e */
    int16_t value;      /* +0x10 */
    uint8_t pad12[10];  /* +0x12..0x1b */
} MenuItem;             /* sizeof == 0x1c (28) */

typedef struct MenuPage {
    MenuItem *items;    /* +0x00 */
    uint8_t count;      /* +0x04 */
    uint8_t pad05[3];   /* +0x05..0x07 */
    uint8_t page_id;    /* +0x08 */
    uint8_t align;      /* +0x09 */
    int16_t anchor_x;   /* +0x0a */
    uint8_t pad0c[4];   /* +0x0c..0x0f */
} MenuPage;             /* sizeof == 0x10 (16) */

typedef struct PolyFT4 {
    uint32_t tag;
    uint8_t r0, g0, b0, code;
    int16_t x0, y0;
    uint8_t u0, v0;
    uint16_t clut;
    int16_t x1, y1;
    uint8_t u1, v1;
    uint16_t tpage;
    int16_t x2, y2;
    uint8_t u2, v2;
    uint16_t pad1e;
    int16_t x3, y3;
    uint8_t u3, v3;
    uint16_t pad26;
} PolyFT4;              /* sizeof == 0x28 (40) */

typedef struct VideoModeOut {
    int16_t modeIndex;
    int16_t modeCount;
    int16_t width;
    int16_t height;
} VideoModeOut;

extern MenuPage g_004ae370[];
extern uint8_t *g_004b5c58;
extern char *g_004c631c;
extern int g_004c6330;
extern int g_004c6334;
extern int g_004c6338;
extern int g_004c6354;

extern uint8_t g_004ad0f8;
extern int8_t g_004ad0fc;
extern uint8_t g_004ad320[];
extern uint8_t g_004ad340[];
extern uint8_t g_004ad3c0[];
extern const char g_004ad440[]; /* " L" */
extern const char g_004ad444[]; /* " K" */
extern const char g_004ad448[]; /* " K+L" */
extern const char g_004ad450[]; /* "%s (%d)" */

extern uint8_t g_00a6a9a8;
extern uint8_t g_00a6afc0;
extern uint8_t g_00a70120;
extern uint8_t g_00a704a0;
extern uint8_t g_00a704a1;
extern uint8_t g_00a705b0;
extern int g_00a6a320[];
extern int g_00a6a6a0[];
extern char g_00a6a780[];
extern uint8_t g_00a6adc4;
extern int16_t g_00a6adc6;
extern int16_t g_00a6adc8;
extern int16_t g_00a6adca;

extern PolyFT4 g_00a6ade0[2][6];
extern PolyFT4 g_00a704c0[2][3];
extern PolyFT4 g_00a6b120[2][256];
extern uint8_t g_00a702d8[];
extern uint8_t g_00a702dc[];
extern uint8_t g_00a702e8[];

extern unsigned int __fastcall fn_402620(unsigned char x);
extern int __fastcall fn_406980(void);
extern char *__fastcall fn_42e260(MenuPage *tbl, char *text, char *out, int section, int idx);
extern void __fastcall fn_42e350(char *str, int field);
extern void __fastcall fn_454d20(void *ot, PolyFT4 *p);
extern int __fastcall fn_459b70(VideoModeOut *out);
extern char *__fastcall fn_459c90(int keycode);

static void emit_slider(MenuItem *item, int bar_base, int thumb_idx, int16_t slider_val)
{
    int buf = g_004c6330;
    int s;
    uint8_t shade = (uint8_t)(g_004b5c58[0x15] + 0x80u);
    PolyFT4 *b0 = &g_00a6ade0[buf][bar_base];
    PolyFT4 *b1 = &g_00a6ade0[buf][bar_base + 1];
    PolyFT4 *th = &g_00a704c0[buf][thumb_idx];
    int16_t y0 = (int16_t)(item->y + 2);
    int16_t off_x = (int16_t)((((int)slider_val * 155) / 128));

    b0->y0 = y0;
    b0->y1 = y0;
    b0->y2 = (int16_t)(y0 + 16);
    b0->y3 = (int16_t)(y0 + 16);
    b1->y0 = (int16_t)(b0->y2 + 2);
    b1->y1 = (int16_t)(b0->y3 + 2);
    b1->y2 = (int16_t)(b1->y0 + 16);
    b1->y3 = (int16_t)(b1->y1 + 16);

    for (s = 0; s < 2; s++) {
        PolyFT4 *b = &g_00a6ade0[buf][bar_base + s];
        b->x0 = (int16_t)(item->x - 0x50);
        b->x1 = (int16_t)(item->x + 0x50);
        b->x2 = (int16_t)(item->x - 0x50);
        b->x3 = (int16_t)(item->x + 0x50);
        b->r0 = shade;
        b->g0 = shade;
        b->b0 = shade;
        fn_454d20(g_00a702d8 + buf * 0x100, b);
    }

    th->x0 = (int16_t)(item->x + off_x - 0x52);
    th->y0 = (int16_t)(item->y + 4);
    th->x1 = (int16_t)(item->x + off_x - 0x4e);
    th->y1 = (int16_t)(item->y + 4);
    th->x2 = (int16_t)(item->x + off_x - 0x52);
    th->y2 = (int16_t)(item->y + 0x24);
    th->x3 = (int16_t)(item->x + off_x - 0x4e);
    th->y3 = (int16_t)(item->y + 0x24);
    th->r0 = shade;
    th->g0 = shade;
    th->b0 = shade;
    fn_454d20(g_00a702dc + buf * 0x100, th);
}

void __fastcall t_4029c0(void)
{
    MenuPage *page = &g_004ae370[g_004c6334];
    int glyph_idx = 0;
    int i;
    char fmt_buf[128];
    char str_buf[128];

    for (i = 0; i < (int)page->count; i++) {
        MenuItem *item = &page->items[i];
        uint32_t fl = item->flags;
        char *s;
        int cur_x, cur_y;

        if (fl & 0x400u) continue;

        s = fn_42e260(page, g_004c631c, str_buf, g_004c6334, i);
        if (!s) continue;

        if (fl & 0x80u) {
            uint32_t gs_fl = *(uint32_t *)g_004b5c58;
            if (gs_fl & 0x800000u) fn_42e350(s, 0);
            fn_42e350(s, (gs_fl & 0x2000000u) ? 1 : 2);
        }
        if (fl & 0x100u) {
            fn_42e350(s, (g_004b5c58[0x62] & 1u) ? 0 : 1);
        }
        if (fl & 0x4000000u) {
            fn_42e350(s, (g_004b5c58[0x62] & 2u) ? 0 : 1);
        }
        if (fl & 0x80000u)   fn_42e350(s, g_00a6a9a8 ? 1 : 0);
        if (fl & 0x100000u)  fn_42e350(s, g_00a704a0 ? 1 : 0);
        if (fl & 0x200000u)  fn_42e350(s, g_00a705b0 ? 1 : 0);
        if (fl & 0x400000u)  fn_42e350(s, g_00a704a1 ? 1 : 0);
        if (fl & 0x800000u)  fn_42e350(s, g_00a6afc0 ? 1 : 0);
        if (fl & 0x1000000u) fn_42e350(s, g_00a70120 ? 1 : 0);

        if (fl & 0x2000000u) {
            int val = ((int)g_004b5c58[0x15] * 10) / 100;
            sprintf(fmt_buf, s, val);
            s = fmt_buf;
        }

        if (page->page_id == 0x0f && i == 0) {
            fn_42e350(s, fn_406980() ? 0 : 1);
        }

        if (page->page_id == 0x10 || page->page_id == 0x11) {
            if (g_004c6354 != 0 && g_004c6354 == i + 1) {
                char *p;
                s = fn_42e260(page, g_004c631c, str_buf, (int)page->page_id, i);
                p = s;
                while (*p && *p != ':') p++;
                if (*p == ':') p++;
                while (*p) {
                    if (p[1] == '\0') break;
                    p++;
                    *p = '?';
                }
            } else {
                char *p;
                const char *kname;
                s = fn_42e260(page, g_004c631c, str_buf, (int)page->page_id, i);
                p = s;
                while (*p && *p != ':') p++;
                if (*p == ':') p++;
                if (g_004c6334 == 0x10) {
                    kname = fn_459c90(g_00a6a6a0[item->action]);
                } else {
                    kname = fn_459c90(g_00a6a320[item->action]);
                }
                if (kname) strcpy(p + 1, kname);
            }
        }

        if (fl & 0x20000000u) {
            VideoModeOut vm;
            int idx = fn_459b70(&vm);
            item->value = (int16_t)idx;
            sprintf(fmt_buf, s, (int)vm.width, (int)vm.height);
            s = fmt_buf;
        }

        if (fl & 0x40000u) {
            sprintf(fmt_buf, s, &g_00a6a780[(int)g_00a6adc4 * 32]);
            s = fmt_buf;
        }

        if ((fl & 0x40u) && (fl & 0x01u)) {
            int lv = (int)item->value & 0x1f;
            int sub = ((int)item->value >> 5) & 7;
            unsigned int mask;
            const char *suf;
            sprintf(fmt_buf, g_004ad450, &g_00a6a780[lv * 32], sub);
            mask = fn_402620((unsigned char)(i - 2));
            if (((mask & (1u << lv)) == 0u) && ((mask & (1u << (lv + 16))) == 0u)) {
                suf = g_004ad448;
            } else if ((mask & (1u << lv)) != 0u) {
                suf = g_004ad440;
            } else {
                suf = g_004ad444;
            }
            strcat(fmt_buf, suf);
            s = fmt_buf;
        }

        if (page->align & 1u) {
            item->x = page->anchor_x;
        } else {
            int total_w = 0;
            size_t len = strlen(s), k;
            for (k = 0; k < len; k++) {
                total_w += (int)(g_004ad320[(uint8_t)s[k]] >> 1);
            }
            if (page->align & 2u) {
                item->x = (int16_t)(page->anchor_x - total_w);
            } else {
                item->x = (int16_t)((320 - total_w) / 2);
            }
        }

        cur_y = (int)(uint16_t)item->y;
        cur_x = (int)(uint16_t)item->x;

        if (g_004c6338 == i) {
            int len = (int)strlen(s);
            if (page->align & 2u) {
                cur_x -= len * 2;
            } else if ((page->align & 1u) == 0u) {
                cur_x -= len;
            }
        }

        if (fl & 0x2000u) {
            emit_slider(item, 0, 0, g_00a6adca);
            continue;
        }
        if (fl & 0x4000u) {
            emit_slider(item, 2, 1, g_00a6adc8);
            continue;
        }
        if (fl & 0x8000000u) {
            emit_slider(item, 4, 2, g_00a6adc6);
            continue;
        }

        while (*s != '\0' && glyph_idx < 256) {
            uint8_t c = (uint8_t)(*s - 0x20);
            uint8_t w_raw = g_004ad340[c];
            int adv = (int)(w_raw >> 1);
            uint8_t v_row = g_004ad3c0[c];
            uint8_t u_col = 0;
            int k;
            int buf = g_004c6330;
            PolyFT4 *g = &g_00a6b120[buf][glyph_idx];

            for (k = 0; k < (int)c; k++) {
                if (g_004ad3c0[k] == v_row) u_col = (uint8_t)(u_col + g_004ad340[k]);
            }

            g->x0 = (int16_t)cur_x;
            g->y0 = (int16_t)cur_y;
            g->x1 = (int16_t)(cur_x + adv);
            g->y1 = (int16_t)cur_y;
            g->x2 = (int16_t)cur_x;
            g->y2 = (int16_t)(cur_y + 20);
            g->x3 = (int16_t)(cur_x + adv);
            g->y3 = (int16_t)(cur_y + 20);

            g->u0 = u_col;
            g->v0 = v_row;
            g->u1 = (uint8_t)(u_col + w_raw - 1u);
            g->v1 = v_row;
            g->u2 = u_col;
            g->v2 = (uint8_t)(v_row + 19u);
            g->u3 = (uint8_t)(u_col + w_raw - 1u);
            g->v3 = (uint8_t)(v_row + 19u);

            if (g_004c6338 == i) {
                g->x1 = (int16_t)(g->x1 + 2);
                g->x3 = (int16_t)(g->x3 + 2);
                g->y0 = (int16_t)(g->y0 - 1);
                g->y1 = (int16_t)(g->y1 - 1);
                g->y2 = (int16_t)(g->y2 + 1);
                g->y3 = (int16_t)(g->y3 + 1);
                g->r0 = g_004ad0f8;
                g->g0 = 0x10;
                g->b0 = 0x10;
                cur_x += adv + 2;
            } else {
                uint8_t col = (uint8_t)(g_004b5c58[0x15] + 0x80u);
                g->r0 = col;
                g->g0 = col;
                g->b0 = col;
                cur_x += adv;
            }

            fn_454d20(g_00a702e8 + buf * 0x100, g);
            glyph_idx++;
            s++;
        }
    }

    g_004ad0f8 = (uint8_t)(g_004ad0f8 + g_004ad0fc);
    if (g_004ad0f8 == 0xc0u) g_004ad0fc = -4;
    if (g_004ad0f8 == 0x50u) g_004ad0fc = 4;
}
