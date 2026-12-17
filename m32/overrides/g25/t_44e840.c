/* PORT OVERRIDE of tfe-decomp-2/src/g25/t_44e840.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define t_44e840 tfe_orig_44e840
#include "g25/t_44e840.c"
#undef t_44e840

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_on_44e840_pre(void *node, void *mat);
extern void tfe_smooth_on_44e840_post(void *node);

void __fastcall t_44e840(Node *node, void *transform)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_44e840(node, transform);
        return;
    }
    tfe_smooth_on_44e840_pre(node, transform);
    tfe_orig_44e840(node, transform);
    tfe_smooth_on_44e840_post(node);
}
