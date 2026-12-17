/* m32/overrides/g27/t_45fa00.c — Use MSVC-compatible __thiscall on virtual dispatch table calls. */
/*
 * src/g27/t_45fa00.c -- Clean C++ reconstruction of 0x0045fa00
 *
 * PORT NOTES:
 * - Target: PC.EXE VA 0x0045fa00..0x0045ffa0 (1429 B code / 1440 B span, TU 27, GAME).
 * - Signature: int __fastcall t_45fa00(int page, int index, int doClip,
 *   int x0, int y0, int x1, int y1, int x2, int y2, int clipX, int clipY);
 *   ECX = page, EDX = index, 9 stack args (ret 0x24) — identical to fn_461c30.
 * - Semantics: Texture-page tile-cache lookup and dirty-rectangle blit.
 *   Resolves WorldSlot `g_004c6584->slots[page & 0x1f]` and its TexPage; delegates
 *   to fn_461c30 in HW mode (`mode == 2 && g_005e8edc == 1`), maps palette entry
 *   via `g_004d0560`/`g_004c6920`, lazily allocates one of 300 RenderPages (0x84 B),
 *   collects distinct covered tile slots in `palObj[]`, and on a single valid tile
 *   either hits or lazily allocates a renderer-specific CacheObj (`mode` 2/3/4 via
 *   `operator new` -> fn_49d100 and vtables g_004aa310/g_004aa338/g_004aa360);
 *   otherwise merges the bounding Rect of all covered tiles and vertices, aligns to
 *   64x64 tiles, and calls `RenderPage::fn_45f540` + `RenderPage::fn_45f610`.
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /TP /c) under wibo 1.2.0.
 * - EXTRA_FLAGS: /nologo /Gr /O2 /TP /c
 */
#include <string.h>

struct WorldSlot {
    void *surface;
    void *field4;
    void *texPage;
};

struct World {
    WorldSlot slots[32];
};

struct TextureEntry {
    void *texture;
    int unknown;
};

struct GfxDriver {
    int mode;
};

struct RenderObj;

struct CacheObj {
    CacheObj *next;
    unsigned char pad08[0x10];
    int field18;
    int field1c;
    int field20;
    int field24;

    virtual __attribute__((thiscall)) CacheObj *first();
    virtual __attribute__((thiscall)) void slot1();
    virtual __attribute__((thiscall)) void slot2();
    virtual __attribute__((thiscall)) int getType();
    virtual __attribute__((thiscall)) void slot4();
    virtual __attribute__((thiscall)) void release();
    virtual __attribute__((thiscall)) void init(void *surf, RenderObj *render, void *texture, int palette, int flags);
};

struct RenderObj {
    int left;
    int top;
    int right;
    int bottom;
    unsigned char pad10[0x08];
    CacheObj *list;
};

struct Rect {
    int left;
    int top;
    int right;
    int bottom;
    int size;

    void expand(int x, int y) {
        if (x < left) left = x;
        if (y < top) top = y;
        if (x > right) right = x;
        if (y > bottom) bottom = y;
    }
};

struct RenderPage {
    RenderObj *slots[16];
    int active;
    int grid[4][4];

    void fn_45f540(Rect *rect);
    void fn_45f610(Rect *rect, void *surf, int tile, int palette);
};

struct TexPage {
    unsigned char pad0[0x9ab0];
    int count;
    int indices[1];
};

extern "C" {
extern World *g_004c6584;
extern GfxDriver *g_005ea754;
extern int g_005e8edc;
extern int g_004d0560[];
extern TextureEntry g_004c6920[];
extern int g_0051057c;
extern int g_00510580;
extern int g_004b5c80;
extern int g_004b5c84;
extern const char g_004b6c44[];
extern void *g_004aa310;
extern void *g_004aa338;
extern void *g_004aa360;

extern int __cdecl fn_45b2b0(int level, ...);
extern int __fastcall fn_461c30(int page, int index, int doClip,
                                int x0, int y0, int x1, int y1,
                                int x2, int y2, int clipX, int clipY);
extern void *__cdecl fn_49d100(unsigned int size);
}

struct CacheObjMode2 {
    void *vtable;
    CacheObj *next;
    unsigned char pad08[0x10];
    int field18;
    int field1c;
    int field20;
    int field24;

    void *operator new(unsigned int sz) { return fn_49d100(sz); }
    CacheObjMode2() { vtable = &g_004aa310; field24 = -1; field1c = 1; next = 0; }
};

struct CacheObjMode3 {
    void *vtable;
    CacheObj *next;
    unsigned char pad08[0x10];
    int field18;
    int field1c;
    int field20;
    int field24;
    int pad28[3];

    void *operator new(unsigned int sz) { return fn_49d100(sz); }
    CacheObjMode3() { vtable = &g_004aa338; field20 = -1; field18 = 1; next = 0; }
};

struct CacheObjMode4 {
    void *vtable;
    CacheObj *next;
    unsigned char pad08[0x10];
    int field18;
    int field1c;
    int field20;
    int field24;

    void *operator new(unsigned int sz) { return fn_49d100(sz); }
    CacheObjMode4() { vtable = &g_004aa360; field24 = -1; field1c = 1; next = 0; }
};

extern "C" int __fastcall t_45fa00(int pageArg, int index, int doClip,
                                   int x0, int y0, int x1, int y1,
                                   int x2, int y2, int clipX, int clipY)
{
    int palette;
    TextureEntry *tex;
    WorldSlot *slot;
    int bad;
    int tile;
    Rect rect;
    int palObj[10];
    TexPage *page;
    int mode;
    int count;
    int texIndex;
    int pageIndex;
    RenderPage *renderBase;
    RenderObj *render;
    CacheObj *cur;
    CacheObj *prev;
    int p0, p1, p2, p3;

    tile = index;
    slot = &g_004c6584->slots[pageArg & 0x1f];
    page = (TexPage *)slot->texPage;
    rect.bottom = 0;
    rect.top = 0x100;
    rect.left = 0x100;
    rect.right = 0;
    rect.size = 0;
    mode = g_005ea754->mode;
    bad = 0;
    count = 0;

    if (mode == 1)
        return 0;
    if (mode == 2 && g_005e8edc == 1)
        return fn_461c30(pageArg, index, doClip, x0, y0, x1, y1, x2, y2, clipX, clipY);

    texIndex = g_004d0560[tile];
    tex = (texIndex == -1) ? 0 : &g_004c6920[texIndex];
    if (tex == 0)
        return 0;
    if (page == 0)
        return 0;

    if (doClip == 0)
        palette = -1;
    else
        palette = ((unsigned int)pageArg >> 5) & 3;

    pageIndex = page->indices[tile];
    if (pageIndex == -1) {
        if (page->count >= 300)
            fn_45b2b0(0, g_004b6c44);
        pageIndex = page->count;
        page->indices[tile] = pageIndex;
        page->count++;
    }
    renderBase = (RenderPage *)((char *)page + pageIndex * sizeof(RenderPage));

    if (g_004b5c80 != 0x100 && g_004b5c84 != 0x100) {
        x0 = g_0051057c;
        y0 = g_00510580;
        x1 = g_004b5c80 + g_0051057c - 1;
        y1 = g_00510580;
        if (clipX == -1) {
            x2 = g_0051057c;
            y2 = g_004b5c84 + g_00510580 - 1;
        } else {
            x2 = x1;
            y2 = g_004b5c84 + g_00510580 - 1;
            clipX = g_0051057c;
            clipY = g_004b5c84 + g_00510580 - 1;
        }
    }

    p0 = renderBase->grid[x0 >> 6][y0 >> 6];
    if (x0 != -1 && p0 != -1)
        palObj[count++] = p0;

    p1 = renderBase->grid[x1 >> 6][y1 >> 6];
    if (x1 != -1 && p1 != -1 && p1 != p0)
        palObj[count++] = p1;

    p2 = renderBase->grid[x2 >> 6][y2 >> 6];
    if (x2 != -1 && p2 != -1 && p2 != p0 && p2 != p1)
        palObj[count++] = p2;

    if (clipX != -1) {
        p3 = renderBase->grid[clipX >> 6][clipY >> 6];
        if (p3 != -1 && p3 != p0 && p3 != p1 && p3 != p2)
            palObj[count++] = p3;
    }

    if (p0 == -1 || p1 == -1 || p2 == -1 || (clipX != -1 && p3 == -1))
        bad = 1;

    if (bad == 0 && count == 1) {
        render = renderBase->slots[palObj[0]];
        if (palette == render->list->getType()) {
            render->list->first()->release();
            return count;
        }
        prev = render->list->first();
        cur = prev->next;
        while (cur != 0) {
            if (cur->getType() == palette) {
                cur->release();
                return 1;
            }
            prev = cur;
            cur = cur->next;
        }

        switch (g_005ea754->mode) {
        case 2: {
            CacheObj *p = (CacheObj *)new CacheObjMode2();
            cur = p;
            break;
        }
        case 3: {
            CacheObj *p = (CacheObj *)new CacheObjMode3();
            cur = p;
            break;
        }
        case 4: {
            CacheObj *p = (CacheObj *)new CacheObjMode4();
            cur = p;
            break;
        }
        }

        cur->init(slot->surface, render, tex->texture, palette, 0);
        prev->next = cur;
        cur->next = 0;
        cur->release();
        return 1;
    }

    for (int i = 0; i < count; i++) {
        rect.expand(renderBase->slots[palObj[i]]->left, renderBase->slots[palObj[i]]->top);
        rect.expand(renderBase->slots[palObj[i]]->right, renderBase->slots[palObj[i]]->bottom);
    }

    rect.expand(x0, y0);
    rect.expand(x1, y1);
    rect.expand(x2, y2);
    if (clipX != -1)
        rect.expand(clipX, clipY);

    rect.right |= 0x3f;
    rect.bottom |= 0x3f;
    rect.left &= ~0x3f;
    rect.top &= ~0x3f;
    renderBase->fn_45f540(&rect);
    renderBase->fn_45f610(&rect, slot->surface, tile, palette);
    return 1;
}
