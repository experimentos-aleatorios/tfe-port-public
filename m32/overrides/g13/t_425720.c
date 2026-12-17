/* PORT OVERRIDE of tfe-decomp-2/src/g13/t_425720.c -- thin --smooth capture wrapper. */
#define t_425720 tfe_orig_425720
#include "g13/t_425720.c"
#undef t_425720

extern int  tfe_smooth_is_capturing(void);
extern int  tfe_smooth_on_425720(void *self, int ot_base, int rgb_code, int use_shade);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);

void __fastcall t_425720(Obj *self, int a2, int a3, int a4)
{
    if (!tfe_smooth_is_capturing() || !tfe_smooth_on_425720(self, a2, a3, a4)) {
        tfe_orig_425720(self, a2, a3, a4);
        return;
    }
    tfe_smooth_reemit_push();
    tfe_orig_425720(self, a2, a3, a4);
    tfe_smooth_reemit_pop();
}
