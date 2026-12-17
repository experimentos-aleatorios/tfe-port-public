/* m32/overrides/g31/t_479300.c — Remove redundant `extern int fclose(void *)` conflicting with <stdio.h> `int fclose(FILE *)`. */
/*
 * PORT NOTES:
 * Target: PC.EXE VA 0x00479300 (464 B code / 464 B span), TU 31.
 * JPEG save routine.
 * Packed span: second function t_4794c0 at 0x004794c0 in same section.
 * EXTRA_FLAGS: /nologo /Gr /Og /Oi /Ot /Oy /Ob1 /Gs /Gf /c
 * Compiler: MSVC 5.0 SP3 CL 11.00.7022 under wibo 1.2.0.
 */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct Obj45d840 {
    int field_00;
    int field_04;
    int field_08;
    void *field_0c;
    char pad10[0x1c];
    unsigned int field_2c;
} Obj45d840;

typedef struct JpegErrorMgr {
    void (*error_exit)(void);
    char pad04[0x80];
} JpegErrorMgr;

typedef struct JpegEncoder {
    void *vt;
    char pad04[0x14];
    int width;
    int height;
    int comps;
    int field_24;
    char pad28[0xb0];
    unsigned int next_scanline;
    char pad_dc[0x8c];
} JpegEncoder;

extern const char g_004bdf78[];
extern const char g_004bdf94[];
extern const char g_004bdf98[];
extern const char g_004bdfbc[];

extern char *__cdecl strcpy(char *dst, const char *src);
extern int __cdecl fn_45b2b0(int level, const char *fmt, ...);
extern void __fastcall fn_45c040(char *path);
extern void __fastcall fn_45d840(Obj45d840 *obj);
extern void __fastcall fn_45e770(Obj45d840 *img);
extern void __fastcall fn_45e7e0(Obj45d840 *img);
extern void __fastcall fn_484a10(JpegEncoder *self, int param2, int param3);
extern void __fastcall fn_484ac0(JpegEncoder *self);
extern void __fastcall fn_484b20(JpegEncoder *self);
extern void __fastcall fn_484c20(JpegEncoder *self, int flag);
extern void __fastcall fn_484c90(JpegEncoder *self, unsigned char **rowp, int count);
extern int __fastcall fn_484e80(JpegEncoder *self, int quality, int flag);
extern void __fastcall fn_484ea0(JpegEncoder *self);
extern void __fastcall fn_4853b0(JpegEncoder *self, void *arg);
extern void *__fastcall fn_4854d0(JpegErrorMgr *ctx);
extern void *__cdecl fn_49da80(const char *name, const char *mode);
extern void __cdecl fn_4a9e60(char *path);

static void jpeg_error_exit(void);

int __fastcall t_479300(Obj45d840 *obj, const char *name, int quality)
{
    JpegErrorMgr err;
    char path[0x100];
    JpegEncoder enc;
    Obj45d840 *img;
    unsigned char *row;
    void *fp;
    int dummy;
    int pad[4];

    dummy = 0;
    strcpy(path, name);
    fn_4a9e60(path);
    fn_45c040(path);

    if (obj->field_2c != 0x800) {
        fn_45b2b0(0, g_004bdf98);
    } else {
        img = obj;
    }

    enc.vt = fn_4854d0(&err);
    err.error_exit = jpeg_error_exit;
    fn_484a10(&enc, 0x3d, 0x168);

    fp = fn_49da80(path, g_004bdf94);
    if (fp == 0) {
        fn_45b2b0(8, g_004bdf78, path);
        return 0;
    }

    fn_4853b0(&enc, fp);
    enc.width = img->field_04;
    enc.height = img->field_08;
    enc.comps = 3;
    enc.field_24 = 2;
    fn_484ea0(&enc);
    fn_484e80(&enc, quality, 1);
    fn_484c20(&enc, 1);

    fn_45e770(img);
    row = (unsigned char *)img->field_0c;
    while (enc.next_scanline < (unsigned int)enc.height) {
        fn_484c90(&enc, &row, 1);
        row += img->field_00;
    }
    fn_45e7e0(img);

    fn_484b20(&enc);
    fclose(fp);
    fn_484ac0(&enc);

    if (obj != img)
        fn_45d840(img);

    return 1;
}

static void jpeg_error_exit(void)
{
    fn_45b2b0(0, g_004bdfbc);
}
