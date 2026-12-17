/* m32/overrides/g83/t_485540.c — Replace MSVC `&_iob[0x40]` (`&_iob[2]`) with glibc `stderr`. */
#include <stdio.h>

typedef struct T485540Obj {
    void (__fastcall **vt)(struct T485540Obj *self, void *buf);
} T485540Obj;

extern void __cdecl fn_49d970(const void *stream, const char *fmt, void *arg);
extern const char g_004c19a0[];

void __fastcall t_485540(T485540Obj *self)
{
    unsigned char buf[0xC8];
    self->vt[3](self, buf);
    fn_49d970(stderr, g_004c19a0, buf);
}
