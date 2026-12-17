/* m32/overrides/g27/t_461300.c — Use MSVC-compatible __thiscall on virtual dispatch table calls. */
/*
 * src/g27/t_461300.c -- Clean C++ reconstruction of 0x00461300 (TU 27, GAME).
 *
 * PORT NOTES:
 * - Target: PC.EXE VA 0x00461300..0x004613f0 (230 B code / 240 B span, 17 relocs).
 * - Semantics: TexObj::Release() -- removes this from active table g_005d9428,
 *   calls virtual __attribute__((thiscall)) slot 7 on field_04, unloads & marks its g_005db3f8 texture cache
 *   slot freed (decrementing Cache::count @ 0x005e8ed0), frees field_0c via
 *   fn_45d840, and marks the texture object freed.
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /TP /c) under wibo 1.2.0.
 * - EXTRA_FLAGS: /nologo /Gr /O2 /TP /c
 */
extern "C" {
extern void *g_005d9428[];
extern int g_005db3e8;
extern unsigned char g_005e96e8[];
extern int g_007a1884;
extern const char g_004b6df4[];

extern void __cdecl fn_45b2b0(int level, const char *msg);
extern void __fastcall fn_45d840(void *obj);
extern void __fastcall fn_465fb0(void *mgr, int handle);
}

struct TexSurface {
    virtual __attribute__((thiscall)) void v0();
    virtual __attribute__((thiscall)) void v1();
    virtual __attribute__((thiscall)) void v2();
    virtual __attribute__((thiscall)) void v3();
    virtual __attribute__((thiscall)) void v4();
    virtual __attribute__((thiscall)) void v5();
    virtual __attribute__((thiscall)) void v6();
    virtual __attribute__((thiscall)) void v7();
};

struct CacheEntry {
    int handle;
    int aux;
    int priority;
    int removed;
    int used;
    void *holder;
    int size;

    inline void unload() {
        g_007a1884 -= size;
        fn_465fb0(g_005e96e8, handle);
    }
};

struct Cache {
    int useFreeList;
    int pad04[3];
    int mode;
    int pad14;
    CacheEntry entries[2000];
    int count;

    void fn_4790e0(int handle, int aux);

    inline void remove(int i) {
        if (entries[i].removed)
            fn_45b2b0(0, g_004b6df4);
        if (entries[i].handle) {
            entries[i].unload();
            if (useFreeList)
                fn_4790e0(entries[i].handle, entries[i].aux);
            entries[i].handle = 0;
        }
        entries[i].removed = 1;
        entries[i].used = 0;
        count--;
    }
};

extern "C" Cache g_005db3f8;

struct TexObj {
    int pad00;
    TexSurface *field_04;
    int idx;
    void *field_0c;
    int pad10[3];
    int freed;

    int t_461300();
};

int TexObj::t_461300()
{
    if (freed)
        return 0;
    for (int i = 0; i < g_005db3e8; i++) {
        if (g_005d9428[i] == this)
            g_005d9428[i] = 0;
    }
    if (field_04)
        field_04->v7();
    g_005db3f8.remove(idx);
    if (field_0c)
        fn_45d840(field_0c);
    freed = 1;
    field_0c = 0;
    field_04 = 0;
    return 1;
}
