/* m32/overrides/g83/t_485470.c — Replace MSVC-internal `s->file->_flag & 0x20` (_IOERR) with portable `ferror(s->file)`. */
/*
 * PORT NOTES:
 * - Target: PC.EXE VA 0x00485470..0x004854D0 (96 B code / 96 B span)
 * - Semantics: Flushes remaining bytes in a 0x1000-byte stream buffer via
 *   fwrite; on write failure or stream error flag (0x20) stores error 0x24
 *   into the owner and invokes its first virtual handler, then fflushes.
 */
#include <stdio.h>

typedef struct Stream485470 {
    char pad00[0x04];
    int size;           /* 0x04 */
    char pad08[0x0C];
    FILE *file;         /* 0x14 */
    void *buf;          /* 0x18 */
} Stream485470;

typedef struct Owner485470 {
    void (__fastcall *handler)(struct Ctx485470 *); /* 0x00 */
    char pad04[0x10];
    int error;          /* 0x14 */
} Owner485470;

typedef struct Ctx485470 {
    Owner485470 *owner;    /* 0x00 */
    char pad04[0x10];
    Stream485470 *stream;  /* 0x14 */
} Ctx485470;

extern int __cdecl fn_49f120(void *buf, int count, int size, FILE *file);
extern int __cdecl fn_49f270(FILE *file);

void __fastcall t_485470(Ctx485470 *self)
{
    Stream485470 *s = self->stream;
    int remaining = 0x1000 - s->size;
    if (remaining != 0) {
        if (fn_49f120(s->buf, 1, remaining, s->file) != remaining) {
            self->owner->error = 0x24;
            self->owner->handler(self);
        }
    }
    fn_49f270(s->file);
    if (ferror(s->file)) {
        self->owner->error = 0x24;
        self->owner->handler(self);
    }
}
