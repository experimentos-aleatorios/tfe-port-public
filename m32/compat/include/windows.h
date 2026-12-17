#ifndef _TFE_M32_WINDOWS_H
#define _TFE_M32_WINDOWS_H

/*
 * Minimal 32-bit ILP32 Win32 compatibility header for compiling upstream
 * ../tfe-decomp-2/src/ TUs verbatim under Linux gcc -m32.
 * Mirrors guimo-5th-port/m32/compat/include/ (types & constants only;
 * runtime implementations live in m32/compat/win32_shim.c and src/hal/).
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef WINAPI
#define WINAPI __attribute__((stdcall))
#endif
#ifndef CALLBACK
#define CALLBACK __attribute__((stdcall))
#endif
#ifndef APIENTRY
#define APIENTRY __attribute__((stdcall))
#endif

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef CONST
#define CONST const
#endif

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned long DWORD;
typedef unsigned int UINT;
typedef int INT;
typedef long LONG;
typedef unsigned long ULONG;
typedef short SHORT;
typedef unsigned short USHORT;
typedef char CHAR;
typedef unsigned char UCHAR;
typedef void VOID;
typedef void *PVOID;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef UINT WPARAM;
typedef LONG LPARAM;
typedef LONG LRESULT;
typedef LONG HRESULT;
typedef WORD ATOM;

typedef void *HANDLE;
typedef void *HINSTANCE;
typedef void *HMODULE;
typedef void *HWND;
typedef void *HDC;
typedef void *HICON;
typedef void *HCURSOR;
typedef void *HBRUSH;
typedef void *HMENU;
typedef void *HACCEL;
typedef void *HKEY;
typedef void *HRGN;
typedef void *HWINEVENTHOOK;

typedef DWORD *LPDWORD;
typedef WORD *LPWORD;
typedef BYTE *LPBYTE;
typedef LONG *LPLONG;
typedef HKEY *PHKEY;
typedef void *LPSECURITY_ATTRIBUTES;
typedef void *LPCREATESTRUCTA;
typedef void *LPPAINTSTRUCT;

typedef struct tagPOINT {
    LONG x;
    LONG y;
} POINT, *LPPOINT;

typedef struct tagRECT {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT, *LPRECT;

typedef struct tagMSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG, *LPMSG;

typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef VOID (CALLBACK *TIMERPROC)(HWND, UINT, UINT, DWORD);

typedef struct tagWNDCLASSA {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
} WNDCLASSA, *LPWNDCLASSA;
typedef WNDCLASSA WNDCLASS;

typedef struct tagPAINTSTRUCT {
    HDC hdc;
    BOOL fErase;
    RECT rcPaint;
    BOOL fRestore;
    BOOL fIncUpdate;
    BYTE rgbReserved[32];
} PAINTSTRUCT;

typedef struct tagWINDOWPOS {
    HWND hwnd;
    HWND hwndInsertAfter;
    int x;
    int y;
    int cx;
    int cy;
    UINT flags;
} WINDOWPOS, *LPWINDOWPOS;

typedef struct tagACCEL {
    BYTE fVirt;
    WORD key;
    WORD cmd;
} ACCEL, *LPACCEL;

typedef struct tagWAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
} WAVEFORMATEX, *LPWAVEFORMATEX;

typedef struct _EXCEPTION_POINTERS {
    void *ExceptionRecord;
    void *ContextRecord;
} EXCEPTION_POINTERS;

typedef DWORD (WINAPI *LPTHREAD_START_ROUTINE)(LPVOID);

/* Drive types */
#define DRIVE_UNKNOWN     0
#define DRIVE_NO_ROOT_DIR 1
#define DRIVE_REMOVABLE   2
#define DRIVE_FIXED       3
#define DRIVE_REMOTE      4
#define DRIVE_CDROM       5
#define DRIVE_RAMDISK     6

/* Window styles & messages */
#define WS_OVERLAPPED      0x00000000L
#define WS_POPUP           0x80000000L
#define WS_CAPTION         0x00C00000L
#define WS_SYSMENU         0x00080000L
#define WS_VISIBLE         0x10000000L
#define WS_MINIMIZEBOX     0x00020000L
#define WS_EX_TOPMOST      0x00000008L
#define WS_EX_APPWINDOW    0x00040000L

#define SW_HIDE            0
#define SW_SHOWNORMAL      1
#define SW_SHOW            5

#define SM_CXSCREEN        0
#define SM_CYSCREEN        1

#define WM_DESTROY         0x0002
#define WM_SETFOCUS        0x0007
#define WM_KILLFOCUS       0x0008
#define WM_PAINT           0x000F
#define WM_CLOSE           0x0010
#define WM_QUIT            0x0012
#define WM_ACTIVATEAPP     0x001C
#define WM_WINDOWPOSCHANGING 0x0046
#define WM_NCHITTEST       0x0084
#define WM_KEYDOWN         0x0100
#define WM_KEYUP           0x0101
#define WM_CHAR            0x0102
#define WM_SYSCOMMAND      0x0112
#define WM_COMMAND         0x0111
#define WM_TIMER           0x0113

#define HTNOWHERE          0
#define HTCLIENT           1
#define HTSYSMENU          3
#define SC_KEYMENU         0xF100
#define SC_SCREENSAVE      0xF140
#define SC_MONITORPOWER    0xF170

#define SWP_NOSIZE         0x0001
#define SWP_NOMOVE         0x0002
#define SWP_NOZORDER       0x0004
#define SWP_NOACTIVATE     0x0010

#define PM_NOREMOVE        0x0000
#define PM_REMOVE          0x0001

#define ERROR_SUCCESS      0L
#define REG_SZ             1
#define REG_DWORD          4
#define REG_MULTI_SZ       7
#define HKEY_LOCAL_MACHINE ((HKEY)(uintptr_t)0x80000002u)
#define HKEY_CURRENT_USER  ((HKEY)(uintptr_t)0x80000001u)

#define WAVE_FORMAT_PCM    1
#define LOWORD(l)          ((WORD)((DWORD)(l) & 0xFFFFu))
#define HIWORD(l)          ((WORD)(((DWORD)(l) >> 16) & 0xFFFFu))

#define MAX_PATH           260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)

#include <mmsystem.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Minimal Win32 declarations for TUs that don't emit local externs */
HICON WINAPI LoadIconA(HINSTANCE hInstance, LPCSTR lpIconName);
HCURSOR WINAPI LoadCursorA(HINSTANCE hInstance, LPCSTR lpCursorName);
ATOM WINAPI RegisterClassA(const WNDCLASSA *lpWndClass);
HWND WINAPI CreateWindowExA(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName,
                            DWORD dwStyle, int X, int Y, int nWidth, int nHeight,
                            HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam);
BOOL WINAPI ShowWindow(HWND hWnd, int nCmdShow);
BOOL WINAPI UpdateWindow(HWND hWnd);
BOOL WINAPI SetFocus(HWND hWnd);
HDC WINAPI GetDC(HWND hWnd);
int WINAPI ReleaseDC(HWND hWnd, HDC hDC);
int WINAPI GetSystemMetrics(int nIndex);
int WINAPI GetDeviceCaps(HDC hdc, int index);
UINT WINAPI RegisterWindowMessageA(LPCSTR lpString);
VOID WINAPI PostQuitMessage(int nExitCode);
LRESULT WINAPI DefWindowProcA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam);
HDC WINAPI BeginPaint(HWND hWnd, PAINTSTRUCT *lpPaint);
BOOL WINAPI EndPaint(HWND hWnd, const PAINTSTRUCT *lpPaint);
BOOL WINAPI PeekMessageA(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax, UINT wRemoveMsg);
int WINAPI TranslateAcceleratorA(HWND hWnd, HACCEL hAccTable, LPMSG lpMsg);
BOOL WINAPI TranslateMessage(const MSG *lpMsg);
LRESULT WINAPI DispatchMessageA(const MSG *lpMsg);
HACCEL WINAPI CreateAcceleratorTableA(LPACCEL paccel, int cAccel);
int WINAPI ShowCursor(BOOL bShow);
int WINAPI MessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType);
VOID WINAPI Sleep(DWORD dwMilliseconds);
UINT WINAPI SetTimer(HWND hWnd, UINT nIDEvent, UINT uElapse, TIMERPROC lpTimerFunc);
BOOL WINAPI KillTimer(HWND hWnd, UINT uIDEvent);
LONG WINAPI RegSetValueExA(HKEY hKey, LPCSTR lpValueName, DWORD Reserved, DWORD dwType,
                           const BYTE *lpData, DWORD cbData);
UINT WINAPI GetDriveTypeA(LPCSTR lpRootPathName);
DWORD WINAPI GetLogicalDrives(void);
DWORD WINAPI GetLogicalDriveStringsA(DWORD nBufferLength, LPSTR lpBuffer);
DWORD WINAPI GetFileAttributesA(LPCSTR lpFileName);
BOOL WINAPI GetVolumeInformationA(LPCSTR lpRootPathName, LPSTR lpVolumeNameBuffer,
                                  DWORD nVolumeNameSize, LPDWORD lpVolumeSerialNumber,
                                  LPDWORD lpMaximumComponentLength, LPDWORD lpFileSystemFlags,
                                  LPSTR lpFileSystemNameBuffer, DWORD nFileSystemNameSize);
DWORD WINAPI GetCurrentDirectoryA(DWORD nBufferLength, LPSTR lpBuffer);
DWORD WINAPI GetProfileStringA(LPCSTR lpAppName, LPCSTR lpKeyName, LPCSTR lpDefault,
                               LPSTR lpReturnedString, DWORD nSize);
DWORD WINAPI GetTickCount(void);
DWORD WINAPI GetLastError(void);
HMODULE WINAPI LoadLibraryA(LPCSTR lpLibFileName);
void *WINAPI GetProcAddress(HMODULE hModule, LPCSTR lpProcName);
BOOL WINAPI FreeLibrary(HMODULE hLibModule);
VOID WINAPI OutputDebugStringA(LPCSTR lpOutputString);
BOOL WINAPI InvalidateRgn(HWND hWnd, HRGN hRgn, BOOL bErase);
BOOL WINAPI CharToOemA(LPCSTR lpszSrc, LPSTR lpszDst);

#ifdef __cplusplus
}
#endif

#endif /* _TFE_M32_WINDOWS_H */
