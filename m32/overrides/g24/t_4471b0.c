/* PORT OVERRIDE of tfe-decomp-2/src/g24/t_4471b0.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define t_4471b0 tfe_orig_4471b0
#include "g24/t_4471b0.c"
#undef t_4471b0

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);
extern void tfe_smooth_record_4471b0(void *ctx, void *src, void *tbl);

void __fastcall t_4471b0(Ctx4471b0 *ctx, SrcObj *src, int *tbl)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_4471b0(ctx, src, tbl);
        return;
    }
    tfe_smooth_record_4471b0(ctx, src, tbl);
    tfe_smooth_reemit_push();
    tfe_orig_4471b0(ctx, src, tbl);
    tfe_smooth_reemit_pop();
}
