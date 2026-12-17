/*
 * m32/overrides/g28/t_465d40.c -- 2-line m32 port override of upstream src/g28/t_465d40.c
 *
 * Adds explicit __fastcall (MSVC /Gr default) on extern fn_45ec00 and fn_4794e0.
 */

typedef struct IComObject IComObject;
typedef struct IComVtbl IComVtbl;
typedef struct SurfaceNode SurfaceNode;

struct IComVtbl {
    int (__stdcall *QueryInterface)(IComObject *self, const void *iid, void **out);
    void *unk1[2];
    int (__stdcall *GetHandle)(IComObject *self, const void *desc, int *handle);
    void *unk4[3];
    int (__stdcall *DuplicateSurface)(IComObject *self, IComObject *src,
                                      IComObject **out);
    void *unk8[15];
    int (__stdcall *GetVidMem)(IComObject *self, int *caps, int *total,
                               int *freeMem);
};

struct IComObject {
    IComVtbl *lpVtbl;
};

struct SurfaceNode {
    int flags;
    IComObject *surface;
    IComObject *other;
    IComObject *handleObj;
    int handle;
    SurfaceNode *next;
};

typedef struct RenderDevice {
    char pad0[0x5e0];
    IComObject *ddraw;
    int unk5e4;
    const void *srcDesc;
    char pad5ec[8];
    SurfaceNode *head;
} RenderDevice;

#define DDERR_DUPLICATE_OK 0x88760247
#define E_OUTOFMEMORY      0x8007000E

extern int g_005f15fc;
extern const char g_004b7aa0[];
extern const char g_004b7ad4[];
extern const char g_004b7b30[];
extern const unsigned char g_004aa570[];
extern const unsigned char g_004aa560[];

extern int __cdecl fn_45b2b0(int a1, const char *msg, const char *text);
extern void *__fastcall fn_45ec00(int size);
extern char *__fastcall fn_4794e0(int hr);

int __fastcall t_465d40(RenderDevice *self, int handle)
{
    SurfaceNode *node;
    SurfaceNode *head;
    IComObject *handleObj;
    IComObject *surface;
    IComObject *other;
    int totalMem;
    int caps;
    int newHandle;
    int freeBefore;
    int freeAfter;
    int hr;

    if (self == 0 || handle == 0)
        return 0;

    for (node = self->head; node != 0; node = node->next) {
        if (node->handle == handle)
            goto found;
    }
    return 0;

found:
    self->ddraw->lpVtbl->GetVidMem(self->ddraw, &caps, &totalMem, &freeBefore);

    hr = self->ddraw->lpVtbl->DuplicateSurface(self->ddraw, node->surface, &surface);
    if (hr == DDERR_DUPLICATE_OK)
        return 0;
    if (hr == E_OUTOFMEMORY)
        return 0;
    if (hr != 0)
        fn_45b2b0(0, g_004b7b30, fn_4794e0(hr));

    hr = surface->lpVtbl->QueryInterface(surface, g_004aa570, (void **)&other);
    if (hr != 0)
        fn_45b2b0(0, g_004b7ad4, fn_4794e0(hr));

    hr = other->lpVtbl->QueryInterface(other, g_004aa560, (void **)&handleObj);
    if (hr != 0)
        fn_45b2b0(0, g_004b7ad4, fn_4794e0(hr));

    hr = handleObj->lpVtbl->GetHandle(handleObj, self->srcDesc, &newHandle);
    if (hr != 0)
        fn_45b2b0(0, g_004b7aa0, fn_4794e0(hr));

    head = self->head;
    self->ddraw->lpVtbl->GetVidMem(self->ddraw, &caps, &totalMem, &freeAfter);

    node = (SurfaceNode *)fn_45ec00(0x18);
    node->handleObj = handleObj;
    node->surface = surface;
    node->other = other;
    node->handle = newHandle;
    node->next = head;
    node->flags = 0;
    self->head = node;

    g_005f15fc++;
    return node->handle;
}
