/*
 * m32/overrides/g14/t_42e500.c -- Opt-in PS1 VAGp fallback hook (0x0042e500).
 *
 * When --ps1-audio is off, identical to ../tfe-decomp-2/src/g14/t_42e500.c.
 */
extern int  tfe_ps1_audio_is_enabled(void);
extern void tfe_ps1_audio_on_missing(void *entry_ptr, const void *vag_hdr);

typedef struct Obj {
    int field0;
    char *field4;
} Obj;

extern const char g_004ae620[];
extern const char g_004ae62c[];

extern int __cdecl fn_49c8f0(char *dst, const char *fmt, ...);
extern int __fastcall fn_457ae0(char *path);

int __fastcall t_42e500(Obj *self)
{
    char buf[64];
    int entry;

    fn_49c8f0(buf, g_004ae620, g_004ae62c, self->field4 + 0x20);
    entry = fn_457ae0(buf);
    self->field0 = entry;
    if (tfe_ps1_audio_is_enabled() && entry != 0 && *(void **)((unsigned char *)entry + 0x100) == 0) {
        tfe_ps1_audio_on_missing((void *)entry, self->field4);
    }
    return 1;
}
