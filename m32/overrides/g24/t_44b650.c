/* PORT OVERRIDE of tfe-decomp-2/src/g24/t_44b650.c -- thin --smooth capture wrapper.
 * Zero overhead/behavior change when --smooth is disabled.
 */
#define t_44b650 tfe_orig_44b650
#include "g24/t_44b650.c"
#undef t_44b650

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);
extern void tfe_smooth_record_44b650(void *self, void *arg2, void *arg3);

void __fastcall t_44b650(Ent44b650 *self, InputArg *arg2, int *arg3)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_44b650(self, arg2, arg3);
        return;
    }
    tfe_smooth_record_44b650(self, arg2, arg3);
    tfe_smooth_reemit_push();
    tfe_orig_44b650(self, arg2, arg3);
    tfe_smooth_reemit_pop();
}
