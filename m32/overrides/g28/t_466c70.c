/* m32/overrides/g28/t_466c70.c — Fix IDirect3DDevice2::DrawPrimitive vtable slot prototype from 5 args to 6 args (matches call site at line 63). */
#include <string.h>
#pragma intrinsic(memset)

typedef struct DevVtbl {
    void *pad[0x17];
    void (__stdcall *SetRenderState)(void *self, int state, int value);
    void *pad18[5];
    void (__stdcall *DrawPrimitiveUP)(void *self, int primType, int vertType, void *verts, int count, int flags);
} DevVtbl;
typedef struct Dev { DevVtbl *vtbl; } Dev;
typedef struct TLVertex {
    float x, y, z, rhw;
    unsigned char color[4], specular[4];
    float tu, tv;
} TLVertex;
extern Dev *g_005e9cd0;
extern int g_004b5c68;
extern int g_004b5c6c;

void __fastcall t_466c70(void)
{
    TLVertex verts[16];
    int i, w, h;
    __int64 wi, hi;
    float fi, fw, fh;
    float *px, *py;
    unsigned char *pa;

    g_005e9cd0->vtbl->SetRenderState(g_005e9cd0, 1, 0);
    g_005e9cd0->vtbl->SetRenderState(g_005e9cd0, 0x15, 2);
    g_005e9cd0->vtbl->SetRenderState(g_005e9cd0, 0x1c, 0);
    h = g_004b5c6c;
    memset(verts, 0, sizeof(verts));
    w = g_004b5c68;
    i = 0;
    pa = &verts[0].color[3];
    py = &verts[0].y;
    px = &verts[0].x;
    for (; i < 2; i++) {
        fi = (float)i;
        px[0] = fi; py[0] = fi; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        wi = (unsigned)(w - i - 1);
        fw = (float)wi;
        px[0] = fw; py[0] = fi; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        px[0] = fw; py[0] = fi; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        px[0] = fw;
        hi = (unsigned)(h - i - 1);
        fh = (float)hi;
        py[0] = fh; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        px[0] = fw; py[0] = fh; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        px[0] = fi; py[0] = fw; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        px[0] = fi; py[0] = fw; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
        px[0] = fi; py[0] = fi; pa[0] = 0xff;
        px += 8; py += 8; pa += 0x20;
    }
    g_005e9cd0->vtbl->DrawPrimitiveUP(g_005e9cd0, 2, 3, verts, 0x10, 4);
}
