#ifndef TFE_SOUND_H
#define TFE_SOUND_H

/*
 * Clean shared DirectSound / audio stream structs (TU 29 g18 + TU 48 g19).
 * Verified against game/PC.EXE disassembly and exact src/ units.
 */

typedef struct SoundObj {
    unsigned int field_00;
    unsigned int field_04;
    unsigned int field_08;
    unsigned int field_0c;
    unsigned int field_10;
    unsigned int field_14;
    unsigned int field_18;
    unsigned int field_1c;
    unsigned int field_20;
    unsigned int field_24;
    unsigned int field_28;
    unsigned int field_2c;
    unsigned int field_30;
    unsigned int field_34;
    unsigned int field_38;
    void *dsbuf;            /* +0x3c: IDirectSoundBuffer* */
    unsigned int field_40;
    unsigned int field_44;
    unsigned int field_48;
} SoundObj;

/* DirectSoundBuffer COM interface + vtable used across TU 48 (g19) */
typedef struct DSoundBuf DSoundBuf;

typedef struct DSoundBufVtbl {
    void *slot00;           /* 0x00 QueryInterface */
    void *slot01;           /* 0x04 AddRef */
    int (__stdcall *Release)(DSoundBuf *self);                      /* 0x08 */
    void *slot03;           /* 0x0c GetCaps */
    int (__stdcall *GetCurrentPosition)(DSoundBuf *self, int *play, int *write); /* 0x10 */
    void *slot05;           /* 0x14 GetFormat */
    void *slot06;           /* 0x18 GetVolume */
    void *slot07;           /* 0x1c GetPan */
    void *slot08;           /* 0x20 GetFrequency */
    int (__stdcall *GetStatus)(DSoundBuf *self, unsigned int *status); /* 0x24 */
    void *slot10;           /* 0x28 Initialize */
    int (__stdcall *Lock)(DSoundBuf *self, int off, int bytes,
                          void **p1, int *n1, void **p2, int *n2, int flags); /* 0x2c */
    int (__stdcall *Play)(DSoundBuf *self, int res1, int res2, int flags); /* 0x30 */
    int (__stdcall *SetCurrentPosition)(DSoundBuf *self, int pos);  /* 0x34 */
    void *slot14;           /* 0x38 SetFormat */
    int (__stdcall *SetVolume)(DSoundBuf *self, int vol);           /* 0x3c */
    int (__stdcall *SetPan)(DSoundBuf *self, int pan);              /* 0x40 */
    int (__stdcall *SetFrequency)(DSoundBuf *self, int freq);       /* 0x44 */
    int (__stdcall *Stop)(DSoundBuf *self);                         /* 0x48 */
    int (__stdcall *Unlock)(DSoundBuf *self, void *p1, int n1, void *p2, int n2); /* 0x4c */
    void *slot20;           /* 0x50 Restore */
} DSoundBufVtbl;

struct DSoundBuf {
    DSoundBufVtbl *lpVtbl;
};

typedef struct DSoundWaveFormat {
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned long nSamplesPerSec;
    unsigned long nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
} DSoundWaveFormat;

typedef struct DSoundBufferDesc {
    unsigned long dwSize;
    unsigned long dwFlags;
    unsigned long dwBufferBytes;
    unsigned long dwReserved;
    DSoundWaveFormat *lpwfxFormat;
} DSoundBufferDesc;

typedef struct DSoundDevice DSoundDevice;
typedef struct DSoundDeviceVtbl {
    void *slots[3];
    int (__stdcall *CreateSoundBuffer)(DSoundDevice *self, DSoundBufferDesc *desc,
                                       DSoundBuf **outBuf, void *outer); /* 0x0c */
} DSoundDeviceVtbl;

struct DSoundDevice {
    DSoundDeviceVtbl *lpVtbl;
};

/* Global audio/stream object pointed to by g_00a7b3c8 (TU 48 g19) */
typedef struct AudioStream {
    unsigned long nSamplesPerSec;   /* +0x00 */
    unsigned char pad04[8];
    unsigned short nBlockAlign;     /* +0x0c */
    unsigned char pad0e[6];
    unsigned short nChannels;       /* +0x14 */
    unsigned char pad16[6];
    unsigned long nAvgBytesPerSec;  /* +0x1c */
    unsigned short wBitsPerSample;  /* +0x20 */
    unsigned char pad22[0x1a];
    DSoundBuf *buf;                 /* +0x3c */
} AudioStream;

typedef struct VideoFrameHeader {
    int a;
    int b;
    int c;
} VideoFrameHeader;

#endif /* TFE_SOUND_H */
