/* m32/overrides/g30/t_470d00.c -- Default SW renderer detail to 2 (High, perspective-correct) when --no-jiggly is enabled. */
#define t_470d00 tfe_orig_470d00
#include "g30/t_470d00.c"
#undef t_470d00

extern int tfe_no_jiggly_is_enabled(void);
extern int g_007a09b8;

void __fastcall t_470d00(void)
{
    tfe_orig_470d00();
    if (tfe_no_jiggly_is_enabled()) {
        g_007a0860.f_f0 = 2;
        g_007a09b8 = 0;
    }
}
