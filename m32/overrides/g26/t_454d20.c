/* PORT OVERRIDE of tfe-decomp-2/src/g26/t_454d20.c -- thin --smooth capture wrapper.
 * Records non-reemitted OT packets (2D HUD, fades, VFX, particles) in order when
 * --smooth is actively capturing a gameplay tick.
 */
#define t_454d20 tfe_orig_454d20
#include "g26/t_454d20.c"
#undef t_454d20

extern int  tfe_smooth_is_capturing(void);
extern void tfe_smooth_record_prim(void *head, void *prim);

void __fastcall t_454d20(Prim **head, Prim *p)
{
    tfe_orig_454d20(head, p);
    if (tfe_smooth_is_capturing() && head && *head == p) {
        tfe_smooth_record_prim(head, p);
    }
}
