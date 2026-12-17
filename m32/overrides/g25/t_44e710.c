/* PORT OVERRIDE of tfe-decomp-2/src/g25/t_44e710.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define t_44e710 tfe_orig_44e710
#include "g25/t_44e710.c"
#undef t_44e710

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_on_44e710_pre(void *ctx, void *mat);
extern void tfe_smooth_on_44e710_post(void *ctx);

void __fastcall t_44e710(Ctx *c, void *ctxArg)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_44e710(c, ctxArg);
        return;
    }
    tfe_smooth_on_44e710_pre(c, ctxArg);
    tfe_orig_44e710(c, ctxArg);
    tfe_smooth_on_44e710_post(c);
}
