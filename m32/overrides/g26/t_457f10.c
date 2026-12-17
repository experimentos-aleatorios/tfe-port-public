/*
 * m32/overrides/g26/t_457f10.c -- Clear cached PS1 VAGp PCM on sound bank reset (0x00457f10).
 *
 * When --ps1-audio is off, identical to ../tfe-decomp-2/src/g26/t_457f10.c (cache is empty).
 */
extern void tfe_ps1_audio_clear_cache(void);

extern void __fastcall fn_457de0(void);
extern int g_005349ec;

int __fastcall t_457f10(void)
{
    fn_457de0();
    g_005349ec = 0;
    tfe_ps1_audio_clear_cache();
    return 1;
}
