/* PORT OVERRIDE of tfe-decomp-2/src/g25/t_44e920.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define fn_44e690 tfe_smooth_44e690_hook
#define t_44e920  tfe_orig_44e920
#include "g25/t_44e920.c"
#undef t_44e920
#undef fn_44e690

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_on_44e920_pre(void *ctx, void *node, void *mat, void *scale);
extern void tfe_smooth_on_44e920_post(void *node);

void __fastcall t_44e920(Ctx *ctx, Node *node, MATRIX *mat, ScaleParam *scale)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_44e920(ctx, node, mat, scale);
        return;
    }
    tfe_smooth_on_44e920_pre(ctx, node, mat, scale);
    tfe_orig_44e920(ctx, node, mat, scale);
    tfe_smooth_on_44e920_post(node);
}
