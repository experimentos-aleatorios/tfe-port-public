/* PORT OVERRIDE of tfe-decomp-2/src/g24/t_447450.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define t_447450 tfe_orig_447450
#include "g24/t_447450.c"
#undef t_447450

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);
extern void tfe_smooth_record_447450(void *ctx, void *obj, void *ot, unsigned int flags, int arg5);

void __fastcall t_447450(RenderCtx *ctx, RenderObj *obj, int *arg0, unsigned int flags, int arg5)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_447450(ctx, obj, arg0, flags, arg5);
        return;
    }
    tfe_smooth_record_447450(ctx, obj, arg0, flags, arg5);
    tfe_smooth_reemit_push();
    tfe_orig_447450(ctx, obj, arg0, flags, arg5);
    tfe_smooth_reemit_pop();
}
