/* m32 override: replace hardcoded PE .bss literal 0xa380c0 with relocated &g_00a380c0 */
extern int *g_004b5c58;
extern short g_00a371d6;
extern char g_004c6418;
extern int g_00a365a0;
extern unsigned char g_00a380c0[];

extern void __fastcall fn_422b50(int a, int b, int c, int d, int e, int f, int g, int h);
extern void __fastcall fn_422a80(int a, int b, int c);
extern void __fastcall fn_422bb0(void);
extern void __fastcall fn_422c00(void);
extern void __fastcall fn_44e1b0(void);
extern int  __fastcall fn_435d20(int a);
extern void __fastcall fn_435860(void);
extern int  __fastcall fn_435db0(void);

int __fastcall t_435c70(int a, int b)
{
    *g_004b5c58 &= 0xffce35f8;
    *g_004b5c58 |= 1;
    fn_422b50(0x140, 0xf0, 0, 0xfa, 0, 0, 0, (int)g_00a380c0);
    g_00a371d6 = (short)b;
    g_004c6418 = 0;
    fn_422a80(0x140, 0xf0, 0xfa);
    fn_422bb0();
    fn_422c00();
    fn_44e1b0();
    g_00a365a0 = 1;

    if (fn_435d20(a)) {
        fn_435860();
        return 1;
    }
    if (fn_435db0()) {
        fn_435860();
        return 1;
    }
    return 0;
}
