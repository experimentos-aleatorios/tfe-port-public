/* m32 override: replace hardcoded PE .bss joystick literals 0xa824dc/0xa8236c..78 with relocated symbols */
extern int g_00a89300;
extern const char g_004b7eb4[];
extern const char g_004b98e0[];
extern unsigned char g_00a824dc[];
extern unsigned char g_00a8236c[];
extern unsigned char g_00a82370[];
extern unsigned char g_00a82374[];
extern unsigned char g_00a82378[];

int __cdecl fn_45b2b0(int a1, int a2, int a3);
double __fastcall fn_471d50(int a, int b, int c);

__declspec(dllimport) int __stdcall joyGetPosEx(int uJoyID, void *pji);

typedef struct {
    unsigned int dwSize;
    unsigned int dwFlags;
    unsigned int dwXpos;
    unsigned int dwYpos;
    unsigned int dwZpos;
    unsigned int dwRpos;
    unsigned int dwUpos;
    unsigned int dwVpos;
    unsigned int dwButtons;
    unsigned int dwButtonNumber;
    unsigned int dwPOV;
    unsigned int dwReserved1;
    unsigned int dwReserved2;
} JOYINFOEX;

int __fastcall t_471d80(int a, void *b)
{
    int devId = 0;
    JOYINFOEX info;
    int ok;

    if (g_00a89300 != 0)
    {
        ok = fn_45b2b0(8, (int)g_004b7eb4, (int)g_004b98e0);
    }
    else
    {
        ok = 1;
    }

    if (!ok)
        return 0;

    {
        int esi = a * 0x198;
        if (*(int *)(g_00a824dc + esi) == 0)
            return 0;

        switch (a)
        {
        case 1:
            devId = 0;
            break;
        case 2:
            devId = 1;
            break;
        default:
            break;
        }

        info.dwSize = 0x34;
        info.dwFlags = 0xc83;

        if (joyGetPosEx(devId, &info) != 0)
            return 0;

        *(double *)((char *)b + 0x0c) = fn_471d50((int)info.dwXpos, *(int *)(g_00a8236c + esi), *(int *)(g_00a82370 + esi));
        *(double *)((char *)b + 0x14) = fn_471d50((int)info.dwYpos, *(int *)(g_00a82374 + esi), *(int *)(g_00a82378 + esi));

        *(int *)b = (int)info.dwXpos;
        *(int *)((char *)b + 0x04) = (int)info.dwYpos;
        *(int *)((char *)b + 0x24) = (int)info.dwButtons;
    }

    return 1;
}
