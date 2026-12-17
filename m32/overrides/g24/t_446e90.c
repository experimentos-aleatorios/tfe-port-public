/* PORT OVERRIDE of tfe-decomp-2/src/g24/t_446e90.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define t_446e90 tfe_orig_446e90
#include "g24/t_446e90.c"
#undef t_446e90

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);
extern void tfe_smooth_record_446e90(void *world, void *node, int state);

void __fastcall t_446e90(World *world, Node *node, int state)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_446e90(world, node, state);
        return;
    }
    tfe_smooth_record_446e90(world, node, state);
    tfe_smooth_reemit_push();
    tfe_orig_446e90(world, node, state);
    tfe_smooth_reemit_pop();
}
