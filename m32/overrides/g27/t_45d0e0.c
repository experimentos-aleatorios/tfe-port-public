/* m32/overrides/g27/t_45d0e0.c — WinMain: remove MSVC-only SEH __try/__except wrapper around fn_45ab50 for Linux gcc -m32. */
/*
 * PORT NOTES:
 * - Target: PC.EXE VA 0x0045d0e0 (489 B code / 496 B span), TU 27 (GAME).
 * - Entry point: WinMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow) (__stdcall).
 * - Clears global state tables, initializes window & DirectX version check (>= 0x500),
 *   creates accelerator table, invokes main game entry fn_45ab50 under SEH __try/__except
 *   crash capture (emitting authentic 12 B SEH scopetable at 0x004AA2F0..0x004AA2FC),
 *   releases DC, and frees parsed argv strings.
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 /nologo /Gr /O2 /c under wibo 1.2.0.
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <excpt.h>
#pragma intrinsic(memset, memcpy)

extern int __fastcall fn_45d2d0(HINSTANCE hInstance, int nCmdShow);
extern void __fastcall fn_45d020(char *p, unsigned short *count, char **outPtrs);
extern void __fastcall fn_472240(void);
extern void __fastcall fn_475c80(int *outA, int *outB);
extern void __fastcall fn_46b280(void);
extern int __fastcall fn_45ab50(int argc, char **argv);
extern int __fastcall fn_475900(int param1, int id);
extern void __fastcall fn_4753f0(void);
extern void __cdecl fn_49c990(int code);
extern void __cdecl fn_49d1f0(void *ptr);

__declspec(dllimport) int __stdcall ShowCursor(BOOL bShow);
__declspec(dllimport) HACCEL __stdcall CreateAcceleratorTableA(ACCEL *paccel, int cEntries);
__declspec(dllimport) int __stdcall MessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType);
__declspec(dllimport) int __stdcall ReleaseDC(HWND hWnd, HDC hDC);

extern unsigned char g_00a86160[];
extern unsigned char g_00a86720[];
extern int g_00a866dc;
extern HWND g_00a86130;
extern HDC g_00a8612c;
extern unsigned char g_00546b04[];
extern HACCEL g_00546b0c;
extern int g_00a86708;
extern void *g_007a1234;
extern unsigned char g_00a81cc0[];
extern unsigned char g_00a81c60[];
extern int g_00a81d8c;
extern int g_00a81c6c;
extern int g_00a81d84;
extern const char g_004b6a40[];
extern const char g_004b69e0[];

int __stdcall t_45d0e0(HINSTANCE hInstance, int hPrevInstance, char *cmdLine, int nCmdShow)
{
    int ver[3];
    char *argv[512];
    unsigned short count;

    (void)hPrevInstance;
    memset(g_00a86160, 0, 0x16b * 4);
    memset(g_00a86720, 0, 0xafa * 4);
    g_00a866dc = 0;

    if (fn_45d2d0(hInstance, nCmdShow) == 0) {
        return 0;
    }

    fn_45d020(cmdLine, &count, argv);

    while (ShowCursor(FALSE) >= 0) {
    }

    fn_472240();
    fn_475c80(&ver[0], &ver[1]);
    if (ver[0] < 0x500) {
        fn_46b280();
        MessageBoxA(g_00a86130, g_004b69e0, g_004b6a40, 0x2010);
        fn_49c990(-1);
    }

    g_00546b04[0] = 0x11;
    *(unsigned short *)(g_00546b04 + 2) = 0x20;
    *(unsigned short *)(g_00546b04 + 4) = 0xFADA;
    g_00546b0c = CreateAcceleratorTableA((ACCEL *)g_00546b04, 1);

    (void)g_00a86708;
    fn_45ab50(count & 0xFFFF, argv);

    ReleaseDC(g_00a86130, g_00a8612c);

    for (nCmdShow = 0; (unsigned short)nCmdShow < count; nCmdShow++) {
        fn_49d1f0(argv[(unsigned short)nCmdShow]);
        argv[(unsigned short)nCmdShow] = 0;
    }

    return 0;
}
