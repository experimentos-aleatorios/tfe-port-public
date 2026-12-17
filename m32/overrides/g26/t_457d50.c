/*
 * m32/overrides/g26/t_457d50.c -- Opt-in PS1 VAGp post-FMV reload hook (0x00457d50).
 *
 * When --ps1-audio is off, identical to ../tfe-decomp-2/src/g26/t_457d50.c.
 */
extern int  tfe_ps1_audio_is_enabled(void);
extern void tfe_ps1_audio_reload_slot(int slot_idx, void *entry_ptr);

typedef struct Entry {
    unsigned char a[0x80];      /* 0x000 */
    unsigned char b[0x80];      /* 0x080 */
    int c;                      /* 0x100 */
    unsigned char pad[0x10];    /* 0x104 */
} Entry; /* sizeof == 0x114 */

extern int g_005349e8;
extern int g_005349ec;
extern int g_005349f4;
extern Entry g_005105b0[];

extern int __fastcall fn_45af10(void *p);
extern int __fastcall fn_46b290(void *p, int arg);

int __fastcall t_457d50(void)
{
    int i;

    if (g_005349e8)
        return 1;

    g_005349e8 = 1;
    i = 0;
    if (g_005349ec > 0) {
        unsigned char *p = (unsigned char *)g_005105b0 + 0x80;
        do {
            unsigned char *a = p - 0x80;
            if (fn_45af10(a)) {
                *(int *)(p + 0x80) = fn_46b290(a, 4);
                g_005349f4++;
            } else if (fn_45af10(p)) {
                *(int *)(p + 0x80) = fn_46b290(p, 4);
                g_005349f4++;
            } else if (tfe_ps1_audio_is_enabled()) {
                tfe_ps1_audio_reload_slot(i, a);
            }
            i++;
            p += 0x114;
        } while (i < g_005349ec);
    }

    return 1;
}
