/*
 * m32/compat/win32_shim.c -- Win32 IAT, MSVC CRT, and read-only game-dir file shims.
 * Compiled strictly at -m32 -std=c11 -Wall -Wextra -Werror.
 */
#define _GNU_SOURCE
#include "tfe_hal.h"
#include <windows.h>

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

static char g_game_dir[512] = "../tfe-decomp-2/game";
static char g_run_cwd[512] = "m32/build/run_cwd";
static char g_virt_cwd[512] = "";
static int g_cursor_count = 0;
static UINT g_next_msg = 0xC000;
static HWND g_main_hwnd = (HWND)(uintptr_t)0x1001u;
static HDC g_main_hdc = (HDC)(uintptr_t)0x1002u;
static DWORD g_last_err = 0;

void tfe_set_paths(const char *game_dir, const char *run_cwd)
{
    if (game_dir && game_dir[0]) {
        strncpy(g_game_dir, game_dir, sizeof(g_game_dir) - 1);
        g_game_dir[sizeof(g_game_dir) - 1] = '\0';
        tfe_audio_set_game_dir(g_game_dir);
    }
    if (run_cwd && run_cwd[0]) {
        strncpy(g_run_cwd, run_cwd, sizeof(g_run_cwd) - 1);
        g_run_cwd[sizeof(g_run_cwd) - 1] = '\0';
        mkdir(g_run_cwd, 0755);
    }
}

void tfe_stub_hit(uint32_t va, const char *kind, const char *name)
{
    /* Stub trampolines push (name, kind, va) then `call tfe_stub_hit` without a frame,
     * so slot immediately past `name` on the stack is the original caller's return address. */
    volatile uintptr_t ra_slot = (uintptr_t)&name + sizeof(void *);
    void *caller_ra = *(void *const *)ra_slot;
    tfe_debug_note_stub(va, kind, name, caller_ra);
    fprintf(stderr, "TFE_STUB_HIT: va=0x%08x kind=%s sym=%s caller=%p\n",
            va, kind ? kind : "?", name ? name : "?", caller_ra);
    fflush(stderr);
    abort();
}

/* ==================== Case-insensitive read-only-game path resolver ==================== */
static void normalize_win_path(const char *in, char *out, size_t out_sz)
{
    size_t i = 0, j = 0;
    if (in[0] && in[1] == ':') i = 2; /* strip C: / D: */
    while (in[i] == '\\' || in[i] == '/') i++;
    if (in[i] == '.' && (in[i + 1] == '\\' || in[i + 1] == '/')) i += 2;
    while (in[i] && j + 1 < out_sz) {
        char c = in[i++];
        out[j++] = (c == '\\') ? '/' : c;
    }
    out[j] = '\0';
}

static int resolve_ci_under(const char *root, const char *rel, char *out, size_t out_sz)
{
    char buf[1024];
    char cur[1024];
    char *tok, *saveptr = NULL;

    snprintf(cur, sizeof(cur), "%s", root);
    snprintf(buf, sizeof(buf), "%s", rel);
    for (tok = strtok_r(buf, "/", &saveptr); tok; tok = strtok_r(NULL, "/", &saveptr)) {
        DIR *d;
        struct dirent *de;
        int found = 0;
        if (strcmp(tok, ".") == 0) continue;
        d = opendir(cur);
        if (!d) return 0;
        while ((de = readdir(d)) != NULL) {
            if (strcasecmp(de->d_name, tok) == 0) {
                size_t cl = strlen(cur);
                snprintf(cur + cl, sizeof(cur) - cl, "/%s", de->d_name);
                found = 1;
                break;
            }
        }
        closedir(d);
        if (!found) return 0;
    }
    if (strlen(cur) + 1 > out_sz) return 0;
    strcpy(out, cur);
    return 1;
}

static void ensure_parent_dirs(const char *path)
{
    char tmp[1024];
    size_t len;
    char *p;
    if (!path) return;
    len = strlen(path);
    if (len == 0 || len >= sizeof(tmp)) return;
    memcpy(tmp, path, len + 1);
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            (void)mkdir(tmp, 0755);
            *p = '/';
        }
    }
}

static int resolve_game_path(const char *win_path, int for_write, char *out, size_t out_sz)
{
    char rel[512];
    char combined[1024];
    int n;
    normalize_win_path(win_path, rel, sizeof(rel));
    if (g_virt_cwd[0]) {
        n = snprintf(combined, sizeof(combined), "%s/%s", g_virt_cwd, rel);
        if (n < 0 || (size_t)n >= sizeof(combined)) return 0;
    } else {
        snprintf(combined, sizeof(combined), "%s", rel);
    }
    if (for_write) {
        char *slash;
        if (resolve_ci_under(g_run_cwd, combined, out, out_sz)) return 1;
        slash = strrchr(combined, '/');
        if (slash && slash > combined) {
            char parent[1024];
            char resolved_parent[1024];
            size_t plen = (size_t)(slash - combined);
            if (plen < sizeof(parent)) {
                memcpy(parent, combined, plen);
                parent[plen] = '\0';
                if (resolve_ci_under(g_run_cwd, parent, resolved_parent, sizeof(resolved_parent))) {
                    n = snprintf(out, out_sz, "%s/%s", resolved_parent, slash + 1);
                    if (n < 0 || (size_t)n >= out_sz) return 0;
                    ensure_parent_dirs(out);
                    return 1;
                }
            }
        }
        n = snprintf(out, out_sz, "%s/%s", g_run_cwd, combined);
        if (n < 0 || (size_t)n >= out_sz) return 0;
        ensure_parent_dirs(out);
        return 1;
    }
    if (resolve_ci_under(g_run_cwd, combined, out, out_sz)) return 1;
    if (resolve_ci_under(g_game_dir, combined, out, out_sz)) return 1;
    if (g_virt_cwd[0] && resolve_ci_under(g_game_dir, rel, out, out_sz)) return 1;
    return 0;
}

int tfe_resolve_ro_path(const char *win_path, char *out, size_t out_sz)
{
    if (!win_path || !out || out_sz == 0) return 0;
    return resolve_game_path(win_path, 0, out, out_sz);
}

/* ==================== MSVC CRT shims ==================== */
FILE *tfe_crt_fopen(const char *path, const char *mode)
{
    char resolved[1024];
    int for_write = 0;
    char clean_mode[16];
    size_t i = 0, j = 0;
    if (!path || !mode) return NULL;
    for_write = (strchr(mode, 'w') != NULL || strchr(mode, 'a') != NULL || strchr(mode, '+') != NULL);
    while (mode[i] && j + 1 < sizeof(clean_mode)) {
        if (mode[i] != 'b' && mode[i] != 't') clean_mode[j++] = mode[i];
        i++;
    }
    clean_mode[j] = '\0';
    if (!clean_mode[0]) strcpy(clean_mode, "r");
    if (!resolve_game_path(path, for_write, resolved, sizeof(resolved))) {
        fprintf(stderr, "TFE_FS: fopen MISS '%s' (mode=%s)\n", path, mode);
        tfe_debug_log("FS", "fopen MISS '%s' (mode=%s)", path, mode);
        return NULL;
    }
    {
        FILE *fp = fopen(resolved, clean_mode);
        fprintf(stderr, "TFE_FS: fopen %s '%s' -> '%s'%s%s\n",
                for_write ? "RW" : "RO", path, resolved,
                fp ? "" : " FAIL: ", fp ? "" : strerror(errno));
        tfe_debug_log("FS", "fopen %s '%s' -> '%s'%s%s",
                      for_write ? "RW" : "RO", path, resolved,
                      fp ? "" : " FAIL: ", fp ? "" : strerror(errno));
        return fp;
    }
}

int tfe_crt_sopen(const char *path, int oflag, int shflag, ...)
{
    char resolved[1024];
    int mode = 0644;
    int posix_flags = 0;
    int for_write;
    (void)shflag;
    if (!path) return -1;
    switch (oflag & 3) {
    case 0: posix_flags = O_RDONLY; break;
    case 1: posix_flags = O_WRONLY; break;
    case 2: posix_flags = O_RDWR; break;
    default: posix_flags = O_RDONLY; break;
    }
    if (oflag & 0x0008) posix_flags |= O_APPEND;
    if (oflag & 0x0100) posix_flags |= O_CREAT;
    if (oflag & 0x0200) posix_flags |= O_TRUNC;
    if (oflag & 0x0400) posix_flags |= O_EXCL;
    for_write = ((oflag & 3) != 0 || (oflag & 0x0308) != 0);
    if (oflag & 0x0100) {
        va_list ap;
        va_start(ap, shflag);
        mode = va_arg(ap, int);
        va_end(ap);
        mode = ((mode & 0666) ? (mode & 0666) : 0644) | 0600;
    }
    if (!resolve_game_path(path, for_write, resolved, sizeof(resolved))) {
        fprintf(stderr, "TFE_FS: sopen MISS '%s' (oflag=0x%x)\n", path, oflag);
        tfe_debug_log("FS", "sopen MISS '%s' (oflag=0x%x)", path, oflag);
        return -1;
    }
    {
        int fd = open(resolved, posix_flags, mode);
        fprintf(stderr, "TFE_FS: sopen %s '%s' -> '%s'%s%s\n",
                for_write ? "RW" : "RO", path, resolved,
                fd >= 0 ? "" : " FAIL: ", fd >= 0 ? "" : strerror(errno));
        tfe_debug_log("FS", "sopen %s '%s' -> '%s'%s%s",
                      for_write ? "RW" : "RO", path, resolved,
                      fd >= 0 ? "" : " FAIL: ", fd >= 0 ? "" : strerror(errno));
        return fd;
    }
}

int tfe_crt_chdir(const char *path)
{
    if (!path) return -1;
    fprintf(stderr, "TFE_FS: chdir '%s'\n", path);
    if (strcmp(path, ".") == 0 || strcmp(path, "\\") == 0 || strcmp(path, "/") == 0) {
        g_virt_cwd[0] = '\0';
        return 0;
    }
    if (strcmp(path, "..") == 0) {
        char *sl = strrchr(g_virt_cwd, '/');
        if (sl) *sl = '\0'; else g_virt_cwd[0] = '\0';
        return 0;
    }
    normalize_win_path(path, g_virt_cwd, sizeof(g_virt_cwd));
    return 0;
}

char *tfe_crt_strupr(char *s)
{
    unsigned char *p = (unsigned char *)s;
    if (!p) return s;
    while (*p) { *p = (unsigned char)toupper(*p); p++; }
    return s;
}

int tfe_crt_isctype(int c, int mask)
{
    int out = 0;
    unsigned char uc = (unsigned char)c;
    if ((mask & 0x01) && isupper(uc)) out |= 0x01;
    if ((mask & 0x02) && islower(uc)) out |= 0x02;
    if ((mask & 0x04) && isdigit(uc)) out |= 0x04;
    if ((mask & 0x08) && isspace(uc)) out |= 0x08;
    if ((mask & 0x10) && ispunct(uc)) out |= 0x10;
    if ((mask & 0x20) && iscntrl(uc)) out |= 0x20;
    if ((mask & 0x40) && (uc == ' ')) out |= 0x40;
    if ((mask & 0x80) && isxdigit(uc)) out |= 0x80;
    return out;
}

size_t tfe_crt_msize(void *p) { return malloc_usable_size(p); }

void WINAPI tfe_crt_eh_vec_ctor(
    void *ptr, size_t size, int count,
    void (__attribute__((thiscall)) *ctor)(void *),
    void (__attribute__((thiscall)) *dtor)(void *))
{
    uint8_t *p = (uint8_t *)ptr;
    int i;
    (void)dtor;
    for (i = 0; i < count; i++) ctor(p + (size_t)i * size);
}

double tfe_crt_pow_d(double a, double b) { return pow(a, b); }
double tfe_crt_acos_d(double a) { return acos(a); }

/* ==================== KERNEL32 ==================== */
typedef struct {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    char szCSDVersion[128];
} OSVERSIONINFOA;

BOOL WINAPI GetVersionExA(OSVERSIONINFOA *info)
{
    if (!info) return FALSE;
    info->dwMajorVersion = 4;
    info->dwMinorVersion = 10;
    info->dwBuildNumber = 0x0550; /* > 0x549 -> DX 0x501 in t_475c80 */
    info->dwPlatformId = 1;       /* Win9x */
    info->szCSDVersion[0] = '\0';
    return TRUE;
}

DWORD WINAPI GetLastError(void) { return g_last_err; }
DWORD WINAPI GetTickCount(void) { return tfe_hal_ticks_ms(); }
VOID WINAPI Sleep(DWORD ms) { tfe_hal_sleep_ms(ms); }
VOID WINAPI OutputDebugStringA(LPCSTR s) { if (s) fprintf(stderr, "TFE_DBG: %s", s); }
LPSTR WINAPI lstrcpyA(LPSTR dst, LPCSTR src) { return (dst && src) ? strcpy(dst, src) : dst; }
HANDLE WINAPI GlobalAlloc(UINT f, DWORD sz) { return (f & 0x40u) ? calloc(1, sz ? sz : 1) : malloc(sz ? sz : 1); }
LPVOID WINAPI GlobalLock(HANDLE h) { return h; }
BOOL WINAPI GlobalUnlock(HANDLE h) { (void)h; return TRUE; }
HANDLE WINAPI GlobalFree(HANDLE h) { free(h); return NULL; }
HANDLE WINAPI LocalAlloc(UINT f, DWORD sz) { return GlobalAlloc(f, sz); }
HANDLE WINAPI GetCurrentProcess(void) { return (HANDLE)(uintptr_t)0x2001u; }
HANDLE WINAPI GetCurrentThread(void) { return (HANDLE)(uintptr_t)0x2002u; }
DWORD WINAPI GetPriorityClass(HANDLE h) { (void)h; return 0x20u; }
BOOL WINAPI SetPriorityClass(HANDLE h, DWORD c) { (void)h;(void)c; return TRUE; }
int WINAPI GetThreadPriority(HANDLE h) { (void)h; return 0; }
BOOL WINAPI SetThreadPriority(HANDLE h, int p) { (void)h;(void)p; return TRUE; }
DWORD WINAPI ResumeThread(HANDLE h) { (void)h; return 1; }
DWORD WINAPI SuspendThread(HANDLE h) { (void)h; return 0; }
BOOL WINAPI ReadProcessMemory(HANDLE h, LPCVOID base, LPVOID buf, DWORD sz, LPDWORD rd) {
    (void)h; if (buf && base && sz) memcpy(buf, base, sz); if (rd) *rd = sz; return TRUE;
}

typedef struct {
    pthread_mutex_t mu;
    pthread_cond_t cv;
    long count;
    long max_count;
} TfeSem;

HANDLE WINAPI CreateSemaphoreA(LPSECURITY_ATTRIBUTES sa, LONG init, LONG max_c, LPCSTR name)
{
    TfeSem *s = (TfeSem *)calloc(1, sizeof(TfeSem));
    (void)sa; (void)name;
    pthread_mutex_init(&s->mu, NULL);
    pthread_cond_init(&s->cv, NULL);
    s->count = init;
    s->max_count = max_c;
    return s;
}

BOOL WINAPI ReleaseSemaphore(HANDLE h, LONG inc, LPLONG prev)
{
    TfeSem *s = (TfeSem *)h;
    if (!s) return FALSE;
    pthread_mutex_lock(&s->mu);
    if (prev) *prev = s->count;
    s->count += inc;
    if (s->count > s->max_count) s->count = s->max_count;
    pthread_cond_broadcast(&s->cv);
    pthread_mutex_unlock(&s->mu);
    return TRUE;
}

DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD ms)
{
    TfeSem *s = (TfeSem *)h;
    (void)ms;
    if (!s) return 0xFFFFFFFFu;
    pthread_mutex_lock(&s->mu);
    while (s->count <= 0) pthread_cond_wait(&s->cv, &s->mu);
    s->count--;
    pthread_mutex_unlock(&s->mu);
    return 0;
}

typedef struct { LPTHREAD_START_ROUTINE fn; LPVOID arg; } TfeThrArg;
static void *thr_entry(void *p) {
    TfeThrArg a = *(TfeThrArg *)p;
    free(p);
    if (a.fn) a.fn(a.arg);
    return NULL;
}

HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES sa, DWORD stk, LPTHREAD_START_ROUTINE fn,
                           LPVOID arg, DWORD fl, LPDWORD tid)
{
    pthread_t *pt = (pthread_t *)calloc(1, sizeof(pthread_t));
    TfeThrArg *a = (TfeThrArg *)calloc(1, sizeof(TfeThrArg));
    (void)sa; (void)stk; (void)fl;
    a->fn = fn; a->arg = arg;
    if (tid) *tid = 1;
    pthread_create(pt, NULL, thr_entry, a);
    pthread_detach(*pt);
    return pt;
}

DWORD WINAPI GetProfileStringA(LPCSTR app, LPCSTR key, LPCSTR def, LPSTR out, DWORD sz)
{
    const char *v = def ? def : "";
    (void)app; (void)key;
    if (out && sz > 0) {
        strncpy(out, v, sz - 1);
        out[sz - 1] = '\0';
        return (DWORD)strlen(out);
    }
    return 0;
}

DWORD WINAPI GetCurrentDirectoryA(DWORD sz, LPSTR buf)
{
    const char *s = "C:\\";
    if (buf && sz > 0) { strncpy(buf, s, sz - 1); buf[sz - 1] = '\0'; }
    return (DWORD)strlen(s);
}

DWORD WINAPI GetModuleFileNameA(HMODULE m, LPSTR buf, DWORD sz)
{
    const char *s = "C:\\PC.EXE";
    (void)m;
    if (buf && sz > 0) { strncpy(buf, s, sz - 1); buf[sz - 1] = '\0'; }
    return (DWORD)strlen(s);
}

DWORD WINAPI GetLogicalDriveStringsA(DWORD sz, LPSTR buf)
{
    static const char d[] = "C:\\\0D:\\\0";
    if (buf && sz >= sizeof(d)) memcpy(buf, d, sizeof(d));
    return (DWORD)(sizeof(d) - 1);
}

UINT WINAPI GetDriveTypeA(LPCSTR root)
{
    if (root && (root[0] == 'D' || root[0] == 'd')) return DRIVE_CDROM;
    return DRIVE_FIXED;
}

BOOL WINAPI GetVolumeInformationA(LPCSTR root, LPSTR vol, DWORD vsz, LPDWORD ser,
                                  LPDWORD mcl, LPDWORD fl, LPSTR fs, DWORD fsz)
{
    (void)root;
    if (vol && vsz > 0) { strncpy(vol, "FIFTHELEM", vsz - 1); vol[vsz - 1] = '\0'; }
    if (ser) *ser = 0x19980901u;
    if (mcl) *mcl = 255;
    if (fl) *fl = 0;
    if (fs && fsz > 0) { strncpy(fs, "CDFS", fsz - 1); fs[fsz - 1] = '\0'; }
    return TRUE;
}

extern int32_t WINAPI DirectDrawCreate(void *, void **, void *);
extern int32_t WINAPI DirectInputCreateA(void *, uint32_t, void **, void *);

HMODULE WINAPI LoadLibraryA(LPCSTR name)
{
    fprintf(stderr, "TFE_WIN32: LoadLibraryA('%s')\n", name ? name : "");
    if (!name) return NULL;
    if (strcasestr(name, "ddraw")) return (HMODULE)(uintptr_t)0x3001u;
    if (strcasestr(name, "dinput")) return (HMODULE)(uintptr_t)0x3002u;
    if (strcasestr(name, "glide")) return NULL; /* stay on software DirectDraw */
    return NULL;
}

void *WINAPI GetProcAddress(HMODULE mod, LPCSTR name)
{
    if (!name) return NULL;
    if (mod == (HMODULE)(uintptr_t)0x3001u && strcmp(name, "DirectDrawCreate") == 0)
        return (void *)&DirectDrawCreate;
    if (mod == (HMODULE)(uintptr_t)0x3002u && strcmp(name, "DirectInputCreateA") == 0)
        return (void *)&DirectInputCreateA;
    fprintf(stderr, "TFE_WIN32: GetProcAddress(%p, '%s') -> NULL\n", mod, name);
    return NULL;
}

BOOL WINAPI FreeLibrary(HMODULE mod) { (void)mod; return TRUE; }

/* ==================== ADVAPI32 ==================== */
LONG WINAPI RegOpenKeyExA(HKEY hk, LPCSTR sub, DWORD opt, DWORD sam, PHKEY out) {
    (void)hk;(void)sub;(void)opt;(void)sam; if (out) *out = (HKEY)(uintptr_t)0x4001u; return ERROR_SUCCESS;
}
LONG WINAPI RegCreateKeyA(HKEY hk, LPCSTR sub, PHKEY out) {
    (void)hk;(void)sub; if (out) *out = (HKEY)(uintptr_t)0x4001u; return ERROR_SUCCESS;
}
LONG WINAPI RegCloseKey(HKEY hk) { (void)hk; return ERROR_SUCCESS; }
LONG WINAPI RegFlushKey(HKEY hk) { (void)hk; return ERROR_SUCCESS; }
LONG WINAPI RegSetValueExA(HKEY hk, LPCSTR name, DWORD r, DWORD t, const BYTE *d, DWORD cb) {
    (void)hk;(void)r;(void)t;(void)d;(void)cb;
    fprintf(stderr, "TFE_REG: set '%s' (%lu B)\n", name ? name : "", cb);
    return ERROR_SUCCESS;
}
LONG WINAPI RegQueryValueExA(HKEY hk, LPCSTR name, LPDWORD r, LPDWORD t, LPBYTE d, LPDWORD cb) {
    (void)hk;(void)r;
    if (name && strcasecmp(name, "Path") == 0) {
        const char *v = "C:\\";
        DWORD len = 4;
        if (t) *t = REG_SZ;
        if (d && cb && *cb >= len) memcpy(d, v, len);
        if (cb) *cb = len;
        return ERROR_SUCCESS;
    }
    fprintf(stderr, "TFE_REG: query MISS '%s'\n", name ? name : "");
    return 2; /* ERROR_FILE_NOT_FOUND */
}

/* ==================== GDI32 ==================== */
BOOL WINAPI DeleteObject(HANDLE o) { (void)o; return TRUE; }
int WINAPI GetDeviceCaps(HDC hdc, int idx) { (void)hdc; return (idx == 12 /* BITSPIXEL */) ? 16 : 0; }
UINT WINAPI GetSystemPaletteEntries(HDC hdc, UINT st, UINT cnt, void *pe) {
    (void)hdc;(void)st;(void)cnt;(void)pe; return 0;
}
HRGN WINAPI CreateRectRgn(int a, int b, int c, int d) { (void)a;(void)b;(void)c;(void)d; return (HRGN)(uintptr_t)0x5001u; }
DWORD WINAPI GetRegionData(HRGN r, DWORD cnt, void *buf) { (void)r;(void)cnt; if (buf) memset(buf, 0, cnt); return 32; }

/* ==================== USER32 ==================== */
HICON WINAPI LoadIconA(HINSTANCE h, LPCSTR n) { (void)h;(void)n; return (HICON)(uintptr_t)0x6001u; }
HCURSOR WINAPI LoadCursorA(HINSTANCE h, LPCSTR n) { (void)h;(void)n; return (HCURSOR)(uintptr_t)0x6002u; }
ATOM WINAPI RegisterClassA(const WNDCLASSA *wc) {
    if (wc && wc->lpfnWndProc) tfe_hal_set_wndproc((void *)wc->lpfnWndProc, g_main_hwnd);
    return 1;
}
HWND WINAPI CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR title, DWORD st, int x, int y,
                            int w, int h, HWND par, HMENU m, HINSTANCE hi, LPVOID lp) {
    (void)ex;(void)cls;(void)st;(void)x;(void)y;(void)par;(void)m;(void)hi;(void)lp;
    fprintf(stderr, "TFE_WIN32: CreateWindowExA('%s', %dx%d)\n", title ? title : "", w, h);
    return g_main_hwnd;
}
BOOL WINAPI ShowWindow(HWND h, int c) { (void)h;(void)c; return TRUE; }
BOOL WINAPI UpdateWindow(HWND h) { (void)h; return TRUE; }
BOOL WINAPI SetFocus(HWND h) { (void)h; return TRUE; }
BOOL WINAPI DestroyWindow(HWND h) { (void)h; return TRUE; }
BOOL WINAPI SetWindowPos(HWND h, HWND a, int x, int y, int cx, int cy, UINT f) {
    (void)h;(void)a;(void)x;(void)y;(void)cx;(void)cy;(void)f; return TRUE;
}
LONG WINAPI SetWindowLongA(HWND h, int i, LONG v) { (void)h;(void)i; return v; }
HDC WINAPI GetDC(HWND h) { (void)h; return g_main_hdc; }
int WINAPI ReleaseDC(HWND h, HDC d) { (void)h;(void)d; return 1; }
int WINAPI GetSystemMetrics(int idx) { return (idx == SM_CXSCREEN) ? 640 : (idx == SM_CYSCREEN ? 480 : 0); }
UINT WINAPI RegisterWindowMessageA(LPCSTR s) { (void)s; return g_next_msg++; }
VOID WINAPI PostQuitMessage(int code) { (void)code; fprintf(stderr, "TFE_WIN32: PostQuitMessage(%d)\n", code); exit(code); }
LRESULT WINAPI DefWindowProcA(HWND h, UINT m, WPARAM w, LPARAM l) { (void)h;(void)m;(void)w;(void)l; return 0; }
HDC WINAPI BeginPaint(HWND h, PAINTSTRUCT *ps) { (void)h; if (ps) memset(ps, 0, sizeof(*ps)); return g_main_hdc; }
BOOL WINAPI EndPaint(HWND h, const PAINTSTRUCT *ps) { (void)h;(void)ps; return TRUE; }
BOOL WINAPI PeekMessageA(LPMSG m, HWND h, UINT lo, UINT hi, UINT rm) {
    (void)m;(void)h;(void)lo;(void)hi;(void)rm;
    tfe_hal_pump_events();
    return FALSE;
}
int WINAPI TranslateAcceleratorA(HWND h, HACCEL a, LPMSG m) { (void)h;(void)a;(void)m; return 0; }
BOOL WINAPI TranslateMessage(const MSG *m) { (void)m; return FALSE; }
LRESULT WINAPI DispatchMessageA(const MSG *m) { (void)m; return 0; }
HACCEL WINAPI CreateAcceleratorTableA(LPACCEL p, int c) { (void)p;(void)c; return (HACCEL)(uintptr_t)0x6003u; }
int WINAPI ShowCursor(BOOL show) { return show ? ++g_cursor_count : --g_cursor_count; }
int WINAPI MessageBoxA(HWND h, LPCSTR text, LPCSTR cap, UINT t) {
    (void)h;(void)t;
    fprintf(stderr, "TFE_MSGBOX: [%s] %s\n", cap ? cap : "", text ? text : "");
    tfe_debug_log("MSGBOX", "[%s] %s", cap ? cap : "", text ? text : "");
    return 1; /* IDOK */
}
UINT WINAPI SetTimer(HWND h, UINT id, UINT el, TIMERPROC p) {
    UINT tid = id ? id : 1u;
    tfe_hal_set_timer(tid, el, (void *)p, h);
    return tid;
}
BOOL WINAPI KillTimer(HWND h, UINT id) {
    (void)h;
    tfe_hal_kill_timer(id);
    return TRUE;
}
HWND WINAPI CreateDialogParamA(HINSTANCE h, LPCSTR t, HWND p, void *f, LPARAM l) {
    (void)h;(void)t;(void)p;(void)f;(void)l; return NULL;
}
int WINAPI GetWindowTextA(HWND h, LPSTR b, int c) { (void)h; if (b && c > 0) b[0] = '\0'; return 0; }
int WINAPI GetClassNameA(HWND h, LPSTR b, int c) { (void)h; if (b && c > 0) b[0] = '\0'; return 0; }
BOOL WINAPI InvalidateRgn(HWND h, HRGN r, BOOL e) { (void)h;(void)r;(void)e; return TRUE; }
BOOL WINAPI ValidateRgn(HWND h, HRGN r) { (void)h;(void)r; return TRUE; }
int WINAPI GetUpdateRgn(HWND h, HRGN r, BOOL e) { (void)h;(void)r;(void)e; return 1; }
BOOL WINAPI GetUpdateRect(HWND h, LPRECT r, BOOL e) { (void)h;(void)e; if (r) memset(r, 0, sizeof(*r)); return FALSE; }
BOOL WINAPI CharToOemA(LPCSTR s, LPSTR d) { if (s && d) strcpy(d, s); return TRUE; }

/* ==================== WINMM ==================== */
/* Report 2 aux devices (slot 0 = AuxIn, slot 1 = CD Audio) because t_457a60 skips device index 0. */
UINT WINAPI auxGetNumDevs(void) { return 2; }
MMRESULT WINAPI auxGetDevCapsA(UINT id, LPAUXCAPSA c, UINT cb) {
    AUXCAPSA tmp;
    if (id >= 2 || !c) return 2; /* MMSYSERR_BADDEVICEID */
    memset(&tmp, 0, sizeof(tmp));
    tmp.wMid = 1;
    tmp.wPid = (WORD)(id + 1);
    tmp.vDriverVersion = 0x0100u;
    if (id == 1) {
        strcpy(tmp.szPname, "TFE Virtual CD Audio");
        tmp.wTechnology = AUXCAPS_CDAUDIO;
        tmp.dwSupport = AUXCAPS_VOLUME | AUXCAPS_LRVOLUME;
    } else {
        strcpy(tmp.szPname, "TFE Aux Line");
        tmp.wTechnology = AUXCAPS_AUXIN;
        tmp.dwSupport = 0;
    }
    memcpy(c, &tmp, cb < sizeof(tmp) ? cb : sizeof(tmp));
    return 0;
}
MMRESULT WINAPI auxSetVolume(UINT id, DWORD v) {
    if (id == 1) {
        uint16_t left = (uint16_t)(v & 0xFFFFu);
        uint16_t right = (uint16_t)((v >> 16) & 0xFFFFu);
        if (right == 0 && left != 0) right = left;
        tfe_audio_cd_set_volume(left, right);
    }
    return 0;
}
MCIERROR WINAPI mciSendStringA(LPCSTR cmd, LPSTR ret, UINT rlen, HWND cb) {
    (void)cb;
    if (ret && rlen > 0) ret[0] = '\0';
    if (!cmd) return 257;

    /* ---- Redbook CD Audio (cdaudio) ---- */
    if (strcasestr(cmd, "cdaudio") != NULL) {
        int trk = 0;
        long from_ms = 0, to_ms = 0;
        if (strncasecmp(cmd, "open cdaudio", 12) == 0) {
            tfe_audio_init(tfe_hal_is_headless());
            if (tfe_audio_cd_open() == 0) {
                if (ret && rlen > 0) snprintf(ret, rlen, "1");
                return 0;
            }
            return 257;
        }
        if (strncasecmp(cmd, "set cdaudio", 11) == 0) {
            return 0;
        }
        if (sscanf(cmd, "status cdaudio length track %d", &trk) == 1) {
            int len = tfe_audio_cd_track_length_ms(trk);
            if (len > 0) {
                if (ret && rlen > 0) snprintf(ret, rlen, "%d", len);
                return 0;
            }
            return 257;
        }
        if (sscanf(cmd, "status cdaudio position track %d", &trk) == 1) {
            int pos = tfe_audio_cd_track_pos_ms(trk);
            if (pos >= 0) {
                if (ret && rlen > 0) snprintf(ret, rlen, "%d", pos);
                return 0;
            }
            return 257;
        }
        if (sscanf(cmd, "play cdaudio from %ld to %ld", &from_ms, &to_ms) >= 1) {
            return (tfe_audio_cd_play_range_ms(from_ms, to_ms) == 0) ? 0 : 257;
        }
        if (strncasecmp(cmd, "pause cdaudio", 13) == 0) {
            tfe_audio_cd_pause();
            return 0;
        }
        if (strncasecmp(cmd, "stop cdaudio", 12) == 0) {
            tfe_audio_cd_stop();
            return 0;
        }
        if (strncasecmp(cmd, "close cdaudio", 13) == 0) {
            tfe_audio_cd_close();
            return 0;
        }
    }

    /* ---- FMV Movie Player (LSMOVIE / AVIVideo) ---- */
    if (strcasestr(cmd, "LSMOVIE") != NULL || strcasestr(cmd, "AVIVideo") != NULL) {
        return (MCIERROR)tfe_video_mci_command(cmd, ret, rlen);
    }

    fprintf(stderr, "TFE_MCI: '%s' -> unsupported\n", cmd);
    tfe_debug_log("MCI", "'%s' -> unsupported", cmd);
    return 257; /* MCIERR_INVALID_DEVICE_ID */
}
MMRESULT WINAPI joyGetPosEx(UINT id, LPJOYINFOEX j) { (void)id;(void)j; return 165; /* JOYERR_PARMS / unplugged */ }
MMRESULT WINAPI joyConfigChanged(DWORD f) { (void)f; return 0; }
MMRESULT WINAPI joyGetDevCapsA(UINT id, LPJOYCAPSA c, UINT cb) { (void)id;(void)c;(void)cb; return 165; }

/* ==================== Additional IAT-called KERNEL32 / USER32 ==================== */
HANDLE WINAPI FindResourceA(HMODULE m, LPCSTR name, LPCSTR type) { (void)m;(void)name;(void)type; return NULL; }
HANDLE WINAPI LoadResource(HMODULE m, HANDLE r) { (void)m;(void)r; return NULL; }
LPVOID WINAPI LockResource(HANDLE h) { (void)h; return NULL; }
BOOL WINAPI FreeResource(HANDLE h) { (void)h; return FALSE; }
HANDLE WINAPI LocalFree(HANDLE h) { free(h); return NULL; }
WORD WINAPI GetSystemDefaultLangID(void) { return 0x0409u; /* EN-US */ }
VOID WINAPI ExitProcess(UINT code) { fprintf(stderr, "TFE_WIN32: ExitProcess(%u)\n", code); exit((int)code); }
BOOL WINAPI TerminateProcess(HANDLE h, UINT code) { (void)h; fprintf(stderr, "TFE_WIN32: TerminateProcess(%u)\n", code); exit((int)code); }
BOOL WINAPI SetWindowTextA(HWND h, LPCSTR t) { (void)h;(void)t; return TRUE; }
BOOL WINAPI ClientToScreen(HWND h, LPPOINT pt) { (void)h;(void)pt; return TRUE; }
BOOL WINAPI MessageBeep(UINT type) { (void)type; return TRUE; }
BOOL WINAPI GetKeyboardState(LPBYTE ks) {
    tfe_hal_pump_events();
    if (ks) memcpy(ks, tfe_hal_get_vk_state(), 256);
    return TRUE;
}
BOOL WINAPI EnumWindows(void *cb, LPARAM lp) { (void)cb;(void)lp; return TRUE; }
BOOL WINAPI DestroyAcceleratorTable(HACCEL a) { (void)a; return TRUE; }
