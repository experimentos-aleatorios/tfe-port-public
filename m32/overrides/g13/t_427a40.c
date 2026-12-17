/* PORT OVERRIDE of tfe-decomp-2/src/g13/t_427a40.c -- thin --smooth capture wrapper. */
#define t_427a40 tfe_orig_427a40
#include "g13/t_427a40.c"
#undef t_427a40

extern int  tfe_smooth_is_capturing(void);
extern int  tfe_smooth_on_427a40(int ot, int a, int s1, int s2, const void *s3);
extern void tfe_smooth_reemit_push(void);
extern void tfe_smooth_reemit_pop(void);

int __fastcall t_427a40(int ot, int A, int s1, int s2, Src5 *s3)
{
    int r;
    if (!tfe_smooth_is_capturing() || !tfe_smooth_on_427a40(ot, A, s1, s2, s3)) {
        return tfe_orig_427a40(ot, A, s1, s2, s3);
    }
    tfe_smooth_reemit_push();
    r = tfe_orig_427a40(ot, A, s1, s2, s3);
    tfe_smooth_reemit_pop();
    return r;
}
