#ifndef _TFE_M32_MMSYSTEM_H
#define _TFE_M32_MMSYSTEM_H

#include <windows.h>

typedef UINT MMRESULT;
typedef UINT MCIERROR;

#define MAXPNAMELEN        32
#define MAX_JOYSTICKOEMVXDNAME 260
#define MM_MCINOTIFY       0x03B9
#define MCI_NOTIFY_SUCCESSFUL 0x0001
#define MCI_NOTIFY_SUPERSEDED 0x0002
#define MCI_NOTIFY_ABORTED    0x0004
#define MCI_NOTIFY_FAILURE    0x0008

#define AUXCAPS_CDAUDIO    1
#define AUXCAPS_AUXIN      2
#define AUXCAPS_VOLUME     0x0001
#define AUXCAPS_LRVOLUME   0x0002

typedef struct tagAUXCAPSA {
    WORD wMid;
    WORD wPid;
    UINT vDriverVersion;
    CHAR szPname[MAXPNAMELEN];
    WORD wTechnology;
    WORD wReserved1;
    DWORD dwSupport;
} AUXCAPSA, *LPAUXCAPSA;
typedef AUXCAPSA AUXCAPS;

typedef struct joyinfoex_tag {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwXpos;
    DWORD dwYpos;
    DWORD dwZpos;
    DWORD dwRpos;
    DWORD dwUpos;
    DWORD dwVpos;
    DWORD dwButtons;
    DWORD dwButtonNumber;
    DWORD dwPOV;
    DWORD dwReserved1;
    DWORD dwReserved2;
} JOYINFOEX, *LPJOYINFOEX;

typedef struct tagJOYCAPSA {
    WORD wMid;
    WORD wPid;
    CHAR szPname[MAXPNAMELEN];
    UINT wXmin;
    UINT wXmax;
    UINT wYmin;
    UINT wYmax;
    UINT wZmin;
    UINT wZmax;
    UINT wNumButtons;
    UINT wPeriodMin;
    UINT wPeriodMax;
    UINT wRmin;
    UINT wRmax;
    UINT wUmin;
    UINT wUmax;
    UINT wVmin;
    UINT wVmax;
    UINT wCaps;
    UINT wMaxAxes;
    UINT wNumAxes;
    UINT wMaxButtons;
    CHAR szRegKey[MAXPNAMELEN];
    CHAR szOEMVxD[MAX_JOYSTICKOEMVXDNAME];
} JOYCAPSA, *LPJOYCAPSA;
typedef JOYCAPSA JOYCAPS, *LPJOYCAPS;

#ifdef __cplusplus
extern "C" {
#endif

UINT WINAPI auxGetNumDevs(void);
MMRESULT WINAPI auxGetDevCapsA(UINT uDeviceID, LPAUXCAPSA pac, UINT cbac);
MMRESULT WINAPI auxSetVolume(UINT uDeviceID, DWORD dwVolume);
MCIERROR WINAPI mciSendStringA(LPCSTR lpstrCommand, LPSTR lpstrReturnString,
                               UINT uReturnLength, HWND hwndCallback);
MMRESULT WINAPI joyGetPosEx(UINT uJoyID, LPJOYINFOEX pji);
MMRESULT WINAPI joyConfigChanged(DWORD dwFlags);
MMRESULT WINAPI joyGetDevCapsA(UINT uJoyID, LPJOYCAPSA pjc, UINT cbjc);

#ifdef __cplusplus
}
#endif

#endif /* _TFE_M32_MMSYSTEM_H */
