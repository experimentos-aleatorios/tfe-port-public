/* PORT OVERRIDE of tfe-decomp-2/src/g24/t_4485e0.c -- thin --smooth capture wrapper. */
#define t_4485e0 tfe_orig_4485e0
#include "g24/t_4485e0.c"
#undef t_4485e0

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_record_4485e0(void *self);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);

void __fastcall t_4485e0(Self *self)
{
    if (!tfe_smooth_is_capturing()) {
        tfe_orig_4485e0(self);
        return;
    }
    tfe_smooth_record_4485e0(self);
    tfe_smooth_reemit_push();
    tfe_orig_4485e0(self);
    tfe_smooth_reemit_pop();
}
