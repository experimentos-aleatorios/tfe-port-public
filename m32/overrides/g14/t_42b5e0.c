/* PORT OVERRIDE of tfe-decomp-2/src/g14/t_42b5e0.c -- tags active VFX slot for --smooth. */
/*
 * PORT NOTES:
 * - Target: PC.EXE VA 0x0042b5e0..0x0042b890 (684 B code / 688 B span, TU 14, GAME).
 * - Semantics: Iterates over g_00a366a8 records of stride 0x48 at g_00a366ac,
 *   dispatching on a 16-bit opcode (1..47) stored at offset 0 to the
 *   corresponding entity update handler via __fastcall.
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c) under wibo 1.2.0.
 */

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

extern int g_00a366a8;

typedef struct Record {
    short opcode;
    char rest[0x46];
} Record;

extern Record *g_00a366ac;

extern void __fastcall fn_42b460(Record *p);
extern void __fastcall fn_42b070(Record *p);
extern void __fastcall fn_42a650(Record *p);
extern void __fastcall fn_42a1f0(Record *p);
extern void __fastcall fn_42a310(Record *p);
extern void __fastcall fn_458300(Record *p);
extern void __fastcall fn_42a010(Record *p);
extern void __fastcall fn_429f60(Record *p);
extern void __fastcall fn_429de0(Record *p);
extern void __fastcall fn_427f40(Record *p);
extern void __fastcall fn_428160(Record *p);
extern void __fastcall fn_429c30(Record *p);
extern void __fastcall fn_4283b0(Record *p);
extern void __fastcall fn_428590(Record *p);
extern void __fastcall fn_427840(Record *p);
extern void __fastcall fn_4274f0(Record *p);
extern void __fastcall fn_427630(Record *p);
extern void __fastcall fn_428e80(Record *p);
extern void __fastcall fn_427290(Record *p);
extern void __fastcall fn_425ca0(Record *p);
extern void __fastcall fn_425d80(Record *p);
extern void __fastcall fn_425e10(Record *p);
extern void __fastcall fn_425e80(Record *p);
extern void __fastcall fn_425f50(Record *p);
extern void __fastcall fn_425fd0(Record *p);
extern void __fastcall fn_4260e0(Record *p);
extern void __fastcall fn_426a40(Record *p);
extern void __fastcall fn_4269e0(Record *p);
extern void __fastcall fn_428ed0(Record *p);
extern void __fastcall fn_4291d0(Record *p);
extern void __fastcall fn_429480(Record *p);
extern void __fastcall fn_4294e0(Record *p);
extern void __fastcall fn_426170(Record *p);
extern void __fastcall fn_426750(Record *p);
extern void __fastcall fn_426680(Record *p);
extern void __fastcall fn_429560(Record *p);
extern void __fastcall fn_429660(Record *p);
extern void __fastcall fn_42a4e0(Record *p);
extern void __fastcall fn_42a570(Record *p);

extern void tfe_smooth_set_vfx_item(void *rec, unsigned short opcode);

void __fastcall t_42b5e0(void)
{
    int i;
    Record *p;
    int count;

    count = g_00a366a8;
    p = g_00a366ac;
    for (i = 0; i < count; i++, p++) {
        if (p->opcode != 0) {
            tfe_smooth_set_vfx_item(p, (unsigned short)p->opcode);
            switch (p->opcode) {
                case 47: fn_42b460(p); break;
                case 46: fn_42b070(p); break;
                case 45: fn_42a650(p); break;
                case 27: fn_42a1f0(p); break;
                case 28: fn_42a310(p); break;
                case 42: fn_458300(p); break;
                case 41: fn_42a010(p); break;
                case 25: fn_429f60(p); break;
                case 24: fn_429de0(p); break;
                case 19: fn_427f40(p); break;
                case 20: fn_428160(p); break;
                case 23: fn_429c30(p); break;
                case 14: fn_4283b0(p); break;
                case 15: fn_428590(p); break;
                case 18: fn_427840(p); break;
                case 16: fn_4274f0(p); break;
                case 17: fn_427630(p); break;
                case 12: fn_428e80(p); break;
                case 13: fn_427290(p); break;
                case  1: fn_425ca0(p); break;
                case  2: fn_425d80(p); break;
                case  3: fn_425e10(p); break;
                case  4: fn_425e80(p); break;
                case  5: fn_425f50(p); break;
                case 37: fn_425fd0(p); break;
                case  6:
                case  8: fn_4260e0(p); break;
                case  7: fn_426a40(p); break;
                case 22: fn_4269e0(p); break;
                case  9:
                case 11: fn_428ed0(p); break;
                case 10: fn_4291d0(p); break;
                case 29: fn_429480(p); break;
                case 30: fn_4294e0(p); break;
                case 31: fn_426170(p); break;
                case 32: fn_426750(p); break;
                case 33: fn_426680(p); break;
                case 36: fn_429560(p); break;
                case 39: fn_429660(p); break;
                case 43: fn_42a4e0(p); break;
                case 44: fn_42a570(p); break;
            }
        }
        tfe_smooth_set_vfx_item(0, 0);
        count = g_00a366a8;
    }
}
