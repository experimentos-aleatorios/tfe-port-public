/* Imported semantic C from tfe-decomp/probes/r_4141f0/READABLE.c */
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/*
 * t_4141f0
 * PORT NOTES:
 * - Fix reverse scan case 2 bounds to 21/21 (0x15) per target.
 */
typedef struct State4b5c58 { unsigned char flags0; unsigned char pad1[0x17]; short items[32]; } State4b5c58;
extern State4b5c58 *g_004b5c58;
extern int tfe_hal_aspect_width(int height);
extern int g_004c6540;
extern short g_00a371d6;
extern int g_00a68fc0;
extern short g_a68fc0;
extern short g_00a68fc2;
extern short g_00a68fc4;
extern short g_00a68fc6;
extern int g_00a68fc8;
extern short g_00a68fce;
extern short g_00a68fe8;
extern short g_00a68fea;
extern short g_00a68fec;
extern short g_00a68fee;
extern short g_00a68ff0;
extern short g_00a68ff2;
extern short g_00a68ff4;
extern short g_00a68ff6;
extern int g_00a68ff8;
extern short g_00a690e6[];
extern void __fastcall fn_40cff0(int angle);
extern short __fastcall fn_40d010(int angle);
extern void __fastcall fn_412500(short index, short offset, int flag);
extern void __fastcall fn_4125f0(int index, int five, int x, int y, void *arg);
extern void __fastcall fn_413a40(void);
extern void __fastcall fn_413df0(void);
extern void __fastcall fn_413f70(void);
extern void __fastcall fn_4140e0(int lo, int hi);
extern void __fastcall fn_414150(int lo, int hi);
extern int __fastcall fn_4141c0(int lo, int hi);
extern void __fastcall fn_458ac0(int width, int height);

void __fastcall t_4141f0(void *arg)
{
    int z_off;
    int item;

    if (g_004b5c58->flags0 & 2) return;
    fn_413df0();
    z_off = g_00a68fc8 * 2 - 120;

    if (g_00a68fc4 & 2) {
        if (g_00a371d6 == 2 || g_00a371d6 == 3) {
            if (fn_4141c0(1, 21) + g_004b5c58->items[0] == 0) { g_00a68fc4 &= 0xFFFD; return; }
        } else {
            switch (g_00a68fc2) {
            case 0: if (fn_4141c0(2, 20) + g_004b5c58->items[0] == 0) { g_00a68fc4 &= 0xFFFD; return; } break;
            case 1: if (fn_4141c0(25, 27) + g_004b5c58->items[0] == 0) { g_00a68fc4 &= 0xFFFD; return; } break;
            case 2: if (fn_4141c0(21, 21) + g_004b5c58->items[0] == 0) { g_00a68fc4 &= 0xFFFD; return; } break;
            case 3: if (g_004b5c58->items[0] == 0) { g_00a68fc4 &= 0xFFFD; return; } break;
            }
        }

        if (g_00a68fc4 & 4) g_00a68fce += (short)((g_004c6540 - g_00a68ff8) * 45);
        else g_00a68fce += (short)((g_00a68ff8 - g_004c6540) * 45);

        if (abs(g_00a68fce) >= 0x200) {
            g_00a68fce = 0;
            fn_413f70();
            if (g_00a68fc4 & 4) {
                if (g_00a371d6 == 2 || g_00a371d6 == 3) fn_4140e0(21, 1);
                else switch (g_00a68fc2) { case 0: fn_4140e0(20,2); break; case 1: fn_4140e0(27,25); break; case 2: fn_4140e0(21,21); break; case 3: fn_4140e0(0,0); break; }
            } else {
                if (g_00a371d6 == 2 || g_00a371d6 == 3) fn_414150(1, 21);
                else switch (g_00a68fc2) { case 0: fn_414150(2,20); break; case 1: fn_414150(25,27); break; case 2: fn_414150(21,21); break; case 3: fn_414150(0,0); break; }
            }
            if (g_00a68fc6 != 0) { if (g_00a68fc6 < 0) g_00a68fc6++; else g_00a68fc6--; }
            else g_00a68fc4 &= 0xFFF9;
    item = g_00a68fc0;
            if ((short)item != 0) { fn_458ac0(g_00a68fec, g_00a68fee); fn_412500((short)item, (short)(g_00a690e6[(short)item] - z_off), 0); }
            fn_413a40(); return;
        }

        fn_413f70();
    item = g_00a68fc0;
        if ((short)item != 0) { fn_458ac0(g_00a68fec, g_00a68fee); fn_412500((short)item, (short)(g_00a690e6[(short)item] - z_off), 0); }

        if (g_00a68fc4 & 4) {
            if (g_00a371d6 == 2 || g_00a371d6 == 3) {
                if (g_004b5c58->items[0] != 0) item = 0;
                else { if ((short)item + 1 > 21) item = 1; else item = (short)item + 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item + 1; if (item > 21) item = 1; } }
            } else if (g_004b5c58->items[0] != 0) { item = 0; } else switch (g_00a68fc2) {
                case 0: if ((short)item < 2) item = 2; if ((short)item + 1 > 20) item = 2; else item = (short)item + 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item + 1; if (item > 20) item = 2; } break;
                case 1: if ((short)item < 25) item = 25; if ((short)item + 1 > 27) item = 25; else item = (short)item + 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item + 1; if (item > 27) item = 25; } break;
                case 2: if ((short)item < 21) item = 21; if ((short)item + 1 > 21) item = 21; else item = (short)item + 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item + 1; if (item > 21) item = 21; } break;
                case 3: if ((short)item < 0) item = 0; item = (short)item + 1; item = item <= 0 ? item : 0; while (g_004b5c58->items[(short)item] == 0) { item = (short)item + 1; item = item <= 0 ? item : 0; } break;
            }
            if ((short)item != 0) { fn_458ac0(g_00a68fe8, g_00a68fea); fn_412500((short)item, (short)(g_00a690e6[(short)item] - z_off), 0); }
        } else {
            if (g_00a371d6 == 2 || g_00a371d6 == 3) {
                if (g_004b5c58->items[0] != 0) item = 0;
                else { if ((short)item - 1 < 1) item = 21; else item = (short)item - 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item - 1; if (item < 1) item = 21; } }
            } else if (g_004b5c58->items[0] != 0) { item = 0; } else switch (g_00a68fc2) {
                case 0: if ((short)item > 20) item = 20; if ((short)item - 1 < 2) item = 20; else item = (short)item - 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item - 1; if (item < 2) item = 20; } break;
                case 1: if ((short)item > 27) item = 27; if ((short)item - 1 < 25) item = 27; else item = (short)item - 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item - 1; if (item < 25) item = 27; } break;
                case 2: if ((short)item > 21) item = 21; if ((short)item - 1 < 21) item = 21; else item = (short)item - 1; while (g_004b5c58->items[(short)item] == 0) { item = (short)item - 1; if (item < 21) item = 21; } break;
                case 3: if ((short)item > 0) item = 0; item = ((short)item - 1) >= 0 ? (short)item - 1 : 0; while (g_004b5c58->items[(short)item] == 0) { item = ((short)item - 1) >= 0 ? (short)item - 1 : 0; } break;
            }
            fn_40cff0(((short)g_00a68fce + 0x400) * 16);
            fn_40d010(((short)g_00a68fce + 0x400) * 16);
            if ((short)item != 0) { fn_458ac0(g_00a68ff0, g_00a68ff2); fn_412500((short)item, (short)(g_00a690e6[(short)item] - z_off), 0); }
        }
        fn_413a40(); return;
    }

    fn_413f70();
    if (g_004b5c58->items[g_a68fc0] != 0) {
        int idx = g_00a68fc0;
        if ((short)idx != 0) {
            short mode = g_004b5c58->items[(short)idx];
            if (mode > 1) fn_4125f0(mode, 5, 0x12a + (tfe_hal_aspect_width(240) - 320) / 2, 0xe8, arg);
            fn_458ac0(g_00a68ff4, g_00a68ff6);
            fn_412500(idx, (short)(g_00a690e6[(short)idx] - z_off), 0);
            fn_413a40();
            return;
        }
    } else {
        int idx = g_00a68fc0;
        if ((short)idx != 0) {
            fn_458ac0(g_00a68ff4, g_00a68ff6);
            fn_412500(idx, (short)(g_00a690e6[(short)idx] - z_off), 0);
            g_00a68fc4 |= 2;
        }
    }
    fn_413a40();
}
