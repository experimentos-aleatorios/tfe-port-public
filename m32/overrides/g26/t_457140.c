/* PORT OVERRIDE of tfe-decomp-2/src/g26/t_457140.c (PC.EXE VA 0x00457140..0x004574f0).
 * Upstream measures `delta = now - g_004b5c5c` BEFORE presenting and BEFORE calling
 * busy-wait `fn_45e870(0x2A - delta)`, which causes frames to alternate ~44ms / ~12ms
 * (~34.9 FPS instead of 0x2A = 42ms / ~23.8 FPS, ~1.47x too fast on per-frame logic).
 * Replace only the tail wait with steady 42ms deadline pacing via tfe_hal_sleep_ms.
 */
#include <stdlib.h>
#include <stdio.h>

typedef int (__fastcall *GfxFn154)(int key);
typedef void (__fastcall *GfxFn114)(void *self);
typedef void (__fastcall *GfxFn118)(void *buf, int x, int y);

typedef struct GfxObj {
    int type;                  /* +0x00 */
    char pad04[0x110];         /* +0x04..+0x113 */
    GfxFn114 fn114;            /* +0x114 */
    GfxFn118 fn118;            /* +0x118 */
    char pad11c[0x38];         /* +0x11c..+0x153 */
    GfxFn154 fn154;            /* +0x154 */
} GfxObj;

extern int fn_45e8a0(void);
extern int __fastcall fn_4582e0(int key);
extern void __fastcall fn_459c00(int val);
extern void __fastcall fn_459b00(void);
extern void __fastcall fn_45ae30(void);
extern int sprintf(char *buf, const char *fmt, ...);
extern int tfe_hal_is_headless(void);
extern void tfe_hal_sleep_ms(unsigned int ms);
extern int tfe_smooth_in_gameplay(void);

extern int g_004b5c5c;
extern int g_004b5c80;
extern int g_004b5c84;
extern int g_004c6914;
extern int g_0051055c;
extern int g_00510560;
extern int g_00510564;
extern int g_00510568;
extern int g_0051056c;
extern int g_00510570;
extern float g_00510574;
extern int g_0051057c;
extern int g_00510580;
extern int g_0051058c;
extern int g_00510590;
extern int g_00510594;
extern int g_00510598;
extern int g_0051059c;
extern int g_005105a0;
extern int g_00534a54;
extern int g_0054595c;
extern GfxObj *g_005ea754;
extern int g_005e8ed8;
extern int g_005f1600;
extern int g_006aebf4;
extern int g_0079ed9c;
extern int g_0079edb4;
extern int g_0079edb8;
extern int g_00a866d4;

extern const float g_004aa288;
extern const float g_004b7cd4;

extern const char g_004b5d08[];
extern const char g_004b5d14[];
extern const char g_004b5d38[];
extern const char g_004b5d58[];

int t_457140(void)
{
    int now;
    int prev;
    int delta;
    int count;

    now = fn_45e8a0();
    prev = g_004b5c5c;
    if (prev == -1) prev = now;
    delta = now - prev;
    g_00510568 = delta;
    g_004b5c5c = now;

    if (g_0079edb8 != 0) {
        int t;
        t = fn_45e8a0() - g_0079edb4;
        if ((unsigned int)t < 0x1388u) {
            do {
                t = fn_45e8a0() - g_0079edb4;
            } while ((unsigned int)t < 0x1388u);
        }
        g_0079edb8 = 0;
    }

    if (g_00510598 % 32 == 0) {
        int old;
        old = g_00510594;
        g_00510594 = now;
        g_00510590 = now - old;
        g_00510574 = g_004aa288 / (float)g_00510590;
    }

    delta = now - g_004c6914;
    g_0051058c = delta;
    count = delta / 16;
    g_004c6914 = now - (delta % 16);
    if (count > 3) count = 3;

    if (g_00534a54 != 0) {
        if (g_005ea754->fn154(0x56) == 0) {
            if (count > 0) {
                int i = count;
                do {
                    ((void (*)(void))g_00534a54)();
                    i--;
                } while (i != 0);
            }
        } else {
            ((void (*)(void))g_00534a54)();
        }
    }

    if (fn_4582e0(0x71) != 0) {
        if (g_005105a0 == 0) fn_459c00(g_0054595c + 1);
        g_005105a0 = 1;
    } else {
        g_005105a0 = 0;
    }

    if (fn_4582e0(0x70) != 0) {
        if (g_0051059c == 0) fn_459c00(g_0054595c - 1);
        g_0051059c = 1;
    } else {
        g_0051059c = 0;
    }

    if (g_00a866d4 == 0) {
        if (g_005ea754->fn154(0x46) != 0) {
            {
                char buf[0x100];
                sprintf(buf, g_004b5d58, (int)g_00510574, g_0051056c, g_00510570, count);
                g_005ea754->fn118(buf, 5, 0xE6);
            }
            if (g_005ea754->type == 3) {
                char buf[0x100];
                sprintf(buf, g_004b5d38, g_006aebf4, g_0079ed9c);
                g_005ea754->fn118(buf, 5, 0xFA);
            }
            if (g_005ea754->type == 2) {
                char buf[0x100];
                sprintf(buf, g_004b5d14, g_005e8ed8, g_005f1600, (double)g_004b7cd4);
                g_005ea754->fn118(buf, 5, 0xFA);
                sprintf(buf, g_004b5d08, (double)g_004b7cd4);
                g_005ea754->fn118(buf, 5, 0x28);
                g_005e8ed8 = 0;
            }
        }
    }

    g_0051056c = 0;
    g_00510570 = 0;
    g_0051058c = g_0051058c % 16;

    if (g_00a866d4 == 0) {
        if (fn_4582e0(0x12) != 0) {
            if (fn_4582e0(0x57) != 0) {
                if (g_0051055c == 0) {
                    g_0051055c = 1;
                    g_00510560 = g_00510560 ^ 1;
                }
            } else {
                g_0051055c = 0;
            }
        } else {
            g_0051055c = 0;
        }
    }

    if (!tfe_smooth_in_gameplay()) {
        g_005ea754->fn114(g_005ea754);
    }
    fn_459b00();

    if (g_005ea754->fn154(0x12) != 0 && g_005ea754->fn154(0x58) != 0) {
        fn_45ae30();
    } else if (g_00510564 != 0) {
        fn_45ae30();
    }

    g_004b5c80 = 0x100;
    g_004b5c84 = 0x100;
    g_0051057c = 0;
    g_00510580 = 0;
    g_00510598 = g_00510598 + 1;

    if (!tfe_hal_is_headless() && !tfe_smooth_in_gameplay()) {
        static unsigned int s_next_ms = 0;
        unsigned int cur = (unsigned int)fn_45e8a0();
        if (s_next_ms == 0u || (int)(cur - s_next_ms) > 120) {
            s_next_ms = cur + 0x2Au;
        } else {
            if ((int)(s_next_ms - cur) > 0) {
                tfe_hal_sleep_ms(s_next_ms - cur);
            }
            s_next_ms += 0x2Au;
        }
    }
    return 0;
}
