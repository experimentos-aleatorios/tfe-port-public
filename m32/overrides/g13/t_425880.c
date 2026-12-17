/* PORT OVERRIDE of tfe-decomp-2/src/g13/t_425880.c -- thin --smooth capture wrapper. */
#define t_425880 tfe_orig_425880
#include "g13/t_425880.c"
#undef t_425880

extern int  tfe_smooth_is_capturing(void);
extern int  tfe_smooth_on_425880(const void *a1, const void *a2, const void *a3, const void *a4,
                                 int a5, int a6, int a7, short a8, short a9, int a10);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);

void __fastcall t_425880(SVector *a1, SVector *a2, SVector *a3, SVector *a4,
                         int a5, int a6, int a7, short a8, short a9, int a10)
{
    if (!tfe_smooth_is_capturing() ||
        !tfe_smooth_on_425880(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)) {
        tfe_orig_425880(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
        return;
    }
    tfe_smooth_reemit_push();
    tfe_orig_425880(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
    tfe_smooth_reemit_pop();
}
