/* m32/overrides/g31/t_476320.c — Fix fn_475fe0 return type void -> int (PC.EXE @ 0x47633f returns eax directly from t_475fe0). */
/*
 * probes/r_476320/cand.c -- Clean C reconstruction of 0x00476320
 *
 * PORT NOTES:
 * - Target: PC.EXE VA 0x00476320 (TU 31, 39 B code / 48 B span).
 * - Semantics: If first arg is non-null, stores it to g_00a81c40, clears
 *   g_00a7fc2c, and calls fn_475fe0 with the second arg.
 * - Compiler: MSVC 5.0 SP3 CL 11.00.7022 (/nologo /Gr /O2 /c) under wibo 1.2.0.
 */

extern int g_00a81c40;
extern int g_00a7fc2c;
extern int __stdcall fn_475fe0(int);

int __stdcall t_476320(int a, int b)
{
    if (a == 0) {
        return 0;
    }
    g_00a81c40 = a;
    g_00a7fc2c = 0;
    return fn_475fe0(b);
}
