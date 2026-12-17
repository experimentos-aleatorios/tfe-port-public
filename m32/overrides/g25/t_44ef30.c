/* PORT OVERRIDE of tfe-decomp-2/src/g25/t_44ef30.c -- thin --smooth capture wrapper.
 * Routes internal fn_44e6c0 through tfe_smooth_44e6c0_hook so sub-frame replay
 * injects interpolated aim angles without double-damping or mutating g_004c6534.
 */
#define fn_44e690 tfe_smooth_44e690_hook
#define fn_44e6c0 tfe_smooth_44e6c0_hook
#define t_44ef30  tfe_orig_44ef30
#include "g25/t_44ef30.c"
#undef t_44ef30
#undef fn_44e6c0
#undef fn_44e690

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_on_44ef30_pre(void *ctx);
extern void tfe_smooth_on_44ef30_post(void *ctx);

void __fastcall t_44ef30(Ctx *ctx)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_44ef30(ctx);
        return;
    }
    tfe_smooth_on_44ef30_pre(ctx);
    tfe_orig_44ef30(ctx);
    tfe_smooth_on_44ef30_post(ctx);
}
