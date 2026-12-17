#ifndef TFE_DDRAW_H
#define TFE_DDRAW_H

/*
 * Clean shared DirectDraw / Win32 video surface structs (TU 27 g17: 0x4624f0..0x462a20).
 * Replaces 29 __fN mangled types (BOOL__f2, HWND__f2, IDirectDraw__f8, Gamesys__f5,
 * FlipObj__f7, DDOwner4627c0__f8, DDSurfaceDesc__f8, DDPixelFormat__f8, etc.)
 * with the four real aligned engine structs verified against game/PC.EXE.
 */

#ifndef TFE_WIN32_BASIC_DEFINED
#define TFE_WIN32_BASIC_DEFINED
typedef struct tagPOINT {
    long x;
    long y;
} POINT;

typedef struct HWND__ { int unused; } *HWND;
typedef int BOOL;
#endif

#define DDERR_SURFACELOST  ((long)0x887601C2)
#define DDERR_WRONGMODE    ((long)0x8876024B)

typedef struct TfeDDSurface TfeDDSurface;
typedef struct TfeDDSurfaceVtbl {
    void *slot00[11];                                                       /* 0x00..0x2B */
    int (__stdcall *Flip)(TfeDDSurface *self, int target, int flags);       /* 0x2C */
    void *slot12[12];                                                       /* 0x30..0x5F */
    long (__stdcall *IsLost)(TfeDDSurface *self);                           /* 0x60 */
    void *slot25[2];                                                        /* 0x64..0x6B */
    long (__stdcall *Restore)(TfeDDSurface *self);                          /* 0x6C */
} TfeDDSurfaceVtbl;

struct TfeDDSurface {
    TfeDDSurfaceVtbl *lpVtbl;
};

typedef struct TfeDDPixelFormat {
    unsigned int dwSize;            /* +0x00 */
    unsigned int dwFlags;           /* +0x04 */
    unsigned int dwFourCC;          /* +0x08 */
    unsigned int dwRGBBitCount;     /* +0x0c */
    unsigned int dwRBitMask;        /* +0x10 */
    unsigned int dwGBitMask;        /* +0x14 */
    unsigned int dwBBitMask;        /* +0x18 */
    unsigned int dwRGBAlphaBitMask; /* +0x1c */
} TfeDDPixelFormat;                 /* sizeof == 0x20 */

typedef struct TfeDDSurfaceDesc {
    unsigned int dwSize;            /* +0x00 */
    unsigned int dwFlags;           /* +0x04 */
    unsigned int dwHeight;          /* +0x08 */
    unsigned int dwWidth;           /* +0x0c */
    unsigned int lPitch;            /* +0x10 */
    unsigned int dwBackBufferCount; /* +0x14 */
    unsigned char pad18[0x30];      /* +0x18..+0x47 */
    TfeDDPixelFormat ddpf;          /* +0x48..+0x67 */
    unsigned int dwCaps;            /* +0x68 */
} TfeDDSurfaceDesc;                 /* sizeof == 0x6c */

typedef struct TfeIDirectDraw TfeIDirectDraw;
typedef struct TfeIDirectDrawVtbl {
    void *pad_00[6];
    int (__stdcall *CreateSurface)(TfeIDirectDraw *self, TfeDDSurfaceDesc *desc,
                                   TfeDDSurface **out, void *outer);        /* 0x18 */
} TfeIDirectDrawVtbl;

struct TfeIDirectDraw {
    TfeIDirectDrawVtbl *lpVtbl;
};

typedef struct DDVideoState DDVideoState;

/* Engine surface wrapper (Obj4624f0 / Obj4625a0 / SurfaceHolder / Gamesys / Surface4627c0) */
typedef struct DDSurfObj {
    int pitch;                                              /* +0x00 */
    int width;                                              /* +0x04 */
    int height;                                             /* +0x08 */
    void *pixels;                                           /* +0x0c */
    int kind;                                               /* +0x10 */
    TfeDDSurface *dds;                                      /* +0x14 */
    int field18;                                            /* +0x18 */
    int bpp;                                                /* +0x1c */
    int field20;                                            /* +0x20 */
    void (__fastcall *onRestored)(struct DDSurfObj *self);  /* +0x24 */
    int field28;                                            /* +0x28 */
    int fmt;                                                /* +0x2c */
    int field30;                                            /* +0x30 */
    DDVideoState *state;                                    /* +0x34 */
} DDSurfObj;

/* DirectDraw owner reached at DDVideoState+0x578 */
typedef struct DDOwner {
    int field00;                /* +0x00 */
    TfeIDirectDraw *dd;         /* +0x04 */
    TfeDDSurface *primary;      /* +0x08 */
    unsigned char pad0c[0x1c];  /* +0x0c..+0x27 */
    HWND hwnd;                  /* +0x28 */
} DDOwner;

/* Video/screen state (State34 / ScreenState / FlipObj / Video4627c0) */
struct DDVideoState {
    DDSurfObj *primary_obj;     /* +0x000 */
    DDSurfObj *back;            /* +0x004 */
    unsigned char pad08[0x55c]; /* +0x008..+0x563 */
    int mode;                   /* +0x564 */
    unsigned char pad568[0x10]; /* +0x568..+0x577 */
    DDOwner *owner;             /* +0x578 */
};

#endif /* TFE_DDRAW_H */
