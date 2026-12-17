/*
 * m32/semantic/s_401570.c -- Clean semantic C for PC.EXE 0x00401570 (80 B span, TU000)
 *
 * Polls input via fn_458380(), checks pad/input header bytes g_004c6290/g_004c6291,
 * and returns 1 if Enter (0x0d) or Escape (0x1b) is pressed via fn_4582e0().
 */

extern void __fastcall fn_458380(void);
extern int __fastcall fn_4582e0(int key);
extern unsigned char g_004c6290;
extern unsigned char g_004c6291;

int __fastcall t_401570(void)
{
    fn_458380();
    if (g_004c6290 != 0xffu && (g_004c6291 & 0xf0u) == 0x40u) {
        int a = fn_4582e0(0x0d);
        int b = fn_4582e0(0x1b);
        if ((a | b) != 0) {
            return 1;
        }
    }
    return 0;
}
