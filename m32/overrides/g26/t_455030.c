/* m32/overrides/g26/t_455030.c -- OT walker with per-frame 3D Z-buffer lifecycle
 * and world-to-HUD OT boundary Z-clear (keeps 3D HUD weapon/ammo overlays above world geometry).
 */
#include <stdint.h>

extern int g_004b5c68;
extern int g_004b5c6c;
extern void *g_00a2d814;

extern void __fastcall fn_455060(unsigned int node, unsigned int arg);
extern void tfe_sw_zbuf_begin(int w, int h);
extern void tfe_sw_zbuf_clear(void);
extern void tfe_sw_zbuf_end(void);

void __fastcall t_455030(unsigned int node, unsigned int arg)
{
    unsigned int cur = node;
    unsigned char *p = (unsigned char *)arg;
    uintptr_t wbase = (uintptr_t)g_00a2d814;
    int entered_hud = 0;

    tfe_sw_zbuf_begin(g_004b5c68, g_004b5c6c);

    while (cur != 0x00FFFFFFu) {
        if ((cur & 3u) == 0u) {
            fn_455060(cur, (unsigned int)p);
        } else if (!entered_hud && wbase != 0u) {
            uintptr_t addr = (uintptr_t)(cur & 0xFFFFFFFCu);
            /* Panel OT layout (t_445db0): [base+0x70, base+0x180) = HUD/overlay OT,
             * [base+0x180, base+0x2180) = world 3D OT rooted at g_00a2d814. */
            if (addr >= wbase - 0x110u && addr < wbase) {
                entered_hud = 1;
                tfe_sw_zbuf_clear();
            }
        }
        cur &= 0xFFFFFFFCu;
        p++;
        cur = *(unsigned int *)cur;
    }

    tfe_sw_zbuf_end();
}
