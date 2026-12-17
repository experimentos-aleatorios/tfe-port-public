/* PORT OVERRIDE of tfe-decomp-2/src/g12/t_422d50.c -- thin --smooth capture wrapper. */
#define t_422d50 tfe_orig_422d50
#include "g12/t_422d50.c"
#undef t_422d50

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_on_422d50(void *self);

void __fastcall t_422d50(T422d50Self *self)
{
    if (tfe_smooth_is_capturing()) {
        tfe_smooth_on_422d50(self);
    }
    tfe_orig_422d50(self);
}
