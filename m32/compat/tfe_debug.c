/*
 * m32/compat/tfe_debug.c -- Crash/core diagnostics & event ring buffer for tfe-port (m32-ilp32).
 *
 * Mirrors guimo-5th-port diagnostic crash handling and extends it for PE/m32 debugging:
 *   - Enables core dumps (RLIMIT_CORE up to 256 MiB + PR_SET_DUMPABLE) in --debug mode.
 *   - Installs SA_SIGINFO + SA_ONSTACK handlers for SIGSEGV/SIGABRT/SIGFPE/SIGILL/SIGBUS/SIGTRAP
 *     and SIGUSR1 (live non-fatal snapshot).
 *   - Records a lock-free 256-entry ring buffer of recent FS/Win32/DDraw/MCI/input/frame events.
 *   - On crash, writes a self-contained bundle into crash_dir:
 *       crash_report.txt  (signal, si_addr, stub info, x86 registers, backtrace, EBP chain,
 *                          code bytes around EIP, stack dwords, recent event ring buffer)
 *       last_frame.ppm    (last rendered framebuffer)
 *       maps.txt          (/proc/self/maps)
 *     then restores SIG_DFL and re-raises the signal so the kernel writes a real core dump.
 */
#define _GNU_SOURCE
#include "tfe_hal.h"

#include <errno.h>
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/ucontext.h>
#include <time.h>
#include <unistd.h>

#define RING_CAP      256
#define RING_LINE_LEN 192
#define CORE_CAP_BYTES (256u * 1024u * 1024u)

static int g_dbg_enabled = 0;
static char g_crash_dir[512] = "m32/build/crashes";
static char g_cmdline[256] = "";
static char g_game_dir[256] = "";
static char g_run_cwd[256] = "";
static int g_mode_w = 0;
static int g_mode_h = 0;
static int g_mode_bpp = 0;
static pid_t g_pid = 0;

static char g_ring[RING_CAP][RING_LINE_LEN];
static volatile uint32_t g_ring_seq = 0;

static volatile int g_stub_recorded = 0;
static uint32_t g_stub_va = 0;
static char g_stub_kind[64];
static char g_stub_name[128];
static uintptr_t g_stub_caller = 0;

static uint8_t g_altstack_buf[65536];
static volatile sig_atomic_t g_in_handler = 0;
static volatile sig_atomic_t g_usr1_seq = 0;

int tfe_debug_is_enabled(void) { return g_dbg_enabled; }
const char *tfe_debug_get_crash_dir(void) { return g_crash_dir; }

void tfe_debug_set_mode_info(int w, int h, int bpp)
{
    g_mode_w = w;
    g_mode_h = h;
    g_mode_bpp = bpp;
}

void tfe_debug_log(const char *tag, const char *fmt, ...)
{
    uint32_t seq;
    char *slot;
    int off;
    va_list ap;

    if (!g_dbg_enabled) return;
    seq = __sync_fetch_and_add(&g_ring_seq, 1u);
    slot = g_ring[seq % RING_CAP];

    off = snprintf(slot, RING_LINE_LEN, "[t=%ums f=%d %s] ",
                   (unsigned)tfe_hal_ticks_ms(), tfe_get_frame_count(),
                   tag ? tag : "LOG");
    if (off < 0) off = 0;
    if (off >= RING_LINE_LEN - 1) {
        slot[RING_LINE_LEN - 1] = '\0';
        return;
    }
    va_start(ap, fmt);
    vsnprintf(slot + off, (size_t)(RING_LINE_LEN - off), fmt, ap);
    va_end(ap);
    slot[RING_LINE_LEN - 1] = '\0';
}

void tfe_debug_note_stub(uint32_t va, const char *kind, const char *name, void *caller_ra)
{
    g_stub_va = va;
    g_stub_caller = (uintptr_t)caller_ra;
    snprintf(g_stub_kind, sizeof(g_stub_kind), "%s", kind ? kind : "?");
    snprintf(g_stub_name, sizeof(g_stub_name), "%s", name ? name : "?");
    g_stub_recorded = 1;
    tfe_debug_log("STUB", "va=0x%08x kind=%s sym=%s caller=0x%08x",
                  va, g_stub_kind, g_stub_name, (unsigned)g_stub_caller);
}

/* ==================== Async-signal-safe I/O helpers ==================== */
static void wr_all(int fd, const void *buf, size_t len)
{
    const uint8_t *p = (const uint8_t *)buf;
    while (len > 0) {
        ssize_t n = write(fd, p, len);
        if (n <= 0) break;
        p += (size_t)n;
        len -= (size_t)n;
    }
}

static void wr_str(int fd, const char *s)
{
    if (!s) return;
    wr_all(fd, s, strlen(s));
}

static void wr_hex32(int fd, uint32_t v)
{
    static const char hx[] = "0123456789abcdef";
    char b[10];
    int i;
    b[0] = '0';
    b[1] = 'x';
    for (i = 0; i < 8; i++) {
        b[9 - i] = hx[v & 0xFu];
        v >>= 4;
    }
    wr_all(fd, b, 10);
}

static void wr_hex8(int fd, uint8_t v)
{
    static const char hx[] = "0123456789abcdef";
    char b[2];
    b[0] = hx[(v >> 4) & 0xFu];
    b[1] = hx[v & 0xFu];
    wr_all(fd, b, 2);
}

static void wr_uint(int fd, uint32_t v)
{
    char b[16];
    int i = 0;
    if (v == 0) {
        wr_all(fd, "0", 1);
        return;
    }
    while (v > 0 && i < (int)sizeof(b)) {
        b[i++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    while (i > 0) {
        wr_all(fd, &b[--i], 1);
    }
}

static void wr_int(int fd, int32_t v)
{
    if (v < 0) {
        wr_all(fd, "-", 1);
        wr_uint(fd, (uint32_t)(-(int64_t)v));
    } else {
        wr_uint(fd, (uint32_t)v);
    }
}

static const char *sig_name(int sig)
{
    switch (sig) {
    case SIGSEGV: return "SIGSEGV";
    case SIGABRT: return "SIGABRT";
    case SIGFPE:  return "SIGFPE";
    case SIGILL:  return "SIGILL";
    case SIGBUS:  return "SIGBUS";
    case SIGTRAP: return "SIGTRAP";
    case SIGUSR1: return "SIGUSR1";
    default:      return "UNKNOWN";
    }
}

/* Kernel-verified safe memory copy (returns bytes copied, 0 if unmapped). */
static size_t safe_read_mem(const void *src, void *dst, size_t len)
{
    int pfd[2];
    ssize_t w, r;
    if (!src || !dst || len == 0 || len > 512) return 0;
    if (pipe(pfd) != 0) return 0;
    w = write(pfd[1], src, len);
    if (w > 0) {
        r = read(pfd[0], dst, (size_t)w);
        if (r < 0) r = 0;
    } else {
        r = 0;
    }
    close(pfd[0]);
    close(pfd[1]);
    return (size_t)r;
}

static void copy_proc_maps(const char *out_path)
{
    int in_fd = open("/proc/self/maps", O_RDONLY);
    int out_fd;
    char buf[1024];
    ssize_t n;
    if (in_fd < 0) return;
    out_fd = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out_fd < 0) {
        close(in_fd);
        return;
    }
    while ((n = read(in_fd, buf, sizeof(buf))) > 0) {
        wr_all(out_fd, buf, (size_t)n);
    }
    close(out_fd);
    close(in_fd);
}

static void dump_last_frame_ppm_safe(const char *out_path)
{
    const uint32_t *argb = NULL;
    int w = 0, h = 0, x, y;
    uint32_t crc = 0;
    int fd;
    uint8_t rowbuf[1024 * 3];

    if (!tfe_hal_get_last_frame(&argb, &w, &h, &crc)) return;
    if (!argb || w <= 0 || h <= 0 || w > 1024 || h > 1024) return;

    fd = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;
    wr_str(fd, "P6\n");
    wr_uint(fd, (uint32_t)w);
    wr_str(fd, " ");
    wr_uint(fd, (uint32_t)h);
    wr_str(fd, "\n255\n");
    for (y = 0; y < h; y++) {
        const uint32_t *src = argb + (size_t)y * (size_t)w;
        for (x = 0; x < w; x++) {
            uint32_t p = src[x];
            rowbuf[x * 3 + 0] = (uint8_t)((p >> 16) & 0xFFu);
            rowbuf[x * 3 + 1] = (uint8_t)((p >> 8) & 0xFFu);
            rowbuf[x * 3 + 2] = (uint8_t)(p & 0xFFu);
        }
        wr_all(fd, rowbuf, (size_t)w * 3u);
    }
    close(fd);
}

static void write_report_to_fd(int fd, int sig, const siginfo_t *si, const ucontext_t *uc)
{
    void *bt[48];
    int nbt;
    const uint32_t *argb = NULL;
    int fw = 0, fh = 0, ww = 0, wh = 0;
    uint32_t fcrc = 0;
    uint32_t eip = 0, esp = 0, ebp = 0;

    wr_str(fd, "=== TFE M32 CRASH / DIAGNOSTIC REPORT ===\n");
    wr_str(fd, "signal: "); wr_str(fd, sig_name(sig));
    wr_str(fd, " ("); wr_int(fd, sig); wr_str(fd, ")");
    if (si) {
        wr_str(fd, " si_code="); wr_int(fd, si->si_code);
        wr_str(fd, " si_addr="); wr_hex32(fd, (uint32_t)(uintptr_t)si->si_addr);
    }
    wr_str(fd, " pid="); wr_int(fd, (int32_t)g_pid); wr_str(fd, "\n");

    if (g_stub_recorded) {
        wr_str(fd, "STUB_HIT: va="); wr_hex32(fd, g_stub_va);
        wr_str(fd, " kind="); wr_str(fd, g_stub_kind);
        wr_str(fd, " sym="); wr_str(fd, g_stub_name);
        wr_str(fd, " caller="); wr_hex32(fd, (uint32_t)g_stub_caller);
        wr_str(fd, "\n");
    }

    wr_str(fd, "cmdline: "); wr_str(fd, g_cmdline); wr_str(fd, "\n");
    wr_str(fd, "game_dir: "); wr_str(fd, g_game_dir);
    wr_str(fd, "  run_cwd: "); wr_str(fd, g_run_cwd); wr_str(fd, "\n");
    tfe_hal_get_window_size(&ww, &wh);
    wr_str(fd, "frames="); wr_int(fd, tfe_get_frame_count());
    wr_str(fd, " ddraw_mode="); wr_int(fd, g_mode_w); wr_str(fd, "x"); wr_int(fd, g_mode_h);
    wr_str(fd, "x"); wr_int(fd, g_mode_bpp);
    wr_str(fd, " window="); wr_int(fd, ww); wr_str(fd, "x"); wr_int(fd, wh);
    if (tfe_hal_get_last_frame(&argb, &fw, &fh, &fcrc)) {
        wr_str(fd, " last_fb="); wr_int(fd, fw); wr_str(fd, "x"); wr_int(fd, fh);
        wr_str(fd, " crc="); wr_hex32(fd, fcrc);
    }
    wr_str(fd, "\n");

#if defined(__i386__)
    if (uc) {
        const greg_t *r = uc->uc_mcontext.gregs;
        eip = (uint32_t)r[REG_EIP];
        esp = (uint32_t)r[REG_ESP];
        ebp = (uint32_t)r[REG_EBP];
        wr_str(fd, "\n--- x86 Registers ---\n");
        wr_str(fd, "EIP="); wr_hex32(fd, eip);
        wr_str(fd, "  ESP="); wr_hex32(fd, esp);
        wr_str(fd, "  EBP="); wr_hex32(fd, ebp);
        wr_str(fd, "  EFL="); wr_hex32(fd, (uint32_t)r[REG_EFL]); wr_str(fd, "\n");
        wr_str(fd, "EAX="); wr_hex32(fd, (uint32_t)r[REG_EAX]);
        wr_str(fd, "  EBX="); wr_hex32(fd, (uint32_t)r[REG_EBX]);
        wr_str(fd, "  ECX="); wr_hex32(fd, (uint32_t)r[REG_ECX]);
        wr_str(fd, "  EDX="); wr_hex32(fd, (uint32_t)r[REG_EDX]); wr_str(fd, "\n");
        wr_str(fd, "ESI="); wr_hex32(fd, (uint32_t)r[REG_ESI]);
        wr_str(fd, "  EDI="); wr_hex32(fd, (uint32_t)r[REG_EDI]);
        wr_str(fd, "  ERR="); wr_hex32(fd, (uint32_t)r[REG_ERR]);
        wr_str(fd, "  TRAP="); wr_hex32(fd, (uint32_t)r[REG_TRAPNO]); wr_str(fd, "\n");
        wr_str(fd, "CR2="); wr_hex32(fd, (uint32_t)uc->uc_mcontext.cr2); wr_str(fd, "\n");
    }
#endif

    wr_str(fd, "\n--- Backtrace (glibc) ---\n");
    nbt = backtrace(bt, 48);
    if (nbt > 0) backtrace_symbols_fd(bt, nbt, fd);

    if (ebp != 0) {
        uint32_t cur = ebp;
        int depth;
        wr_str(fd, "\n--- EBP Frame Chain ---\n");
        for (depth = 0; depth < 32 && cur >= 0x10000u && (cur & 3u) == 0; depth++) {
            uint32_t frame[2];
            if (safe_read_mem((const void *)(uintptr_t)cur, frame, sizeof(frame)) != sizeof(frame))
                break;
            wr_str(fd, "  #"); wr_uint(fd, (uint32_t)depth);
            wr_str(fd, " ebp="); wr_hex32(fd, cur);
            wr_str(fd, " ret="); wr_hex32(fd, frame[1]); wr_str(fd, "\n");
            if (frame[0] <= cur || frame[0] - cur > 0x100000u) break;
            cur = frame[0];
        }
    }

    if (eip >= 0x10000u) {
        uint8_t code[64];
        uint32_t start = (eip >= 16u) ? (eip - 16u) : eip;
        size_t got = safe_read_mem((const void *)(uintptr_t)start, code, sizeof(code));
        if (got > 0) {
            size_t i;
            wr_str(fd, "\n--- Code Bytes around EIP (start=");
            wr_hex32(fd, start);
            wr_str(fd, ", EIP offset +");
            wr_uint(fd, eip - start);
            wr_str(fd, ") ---\n");
            for (i = 0; i < got; i++) {
                if ((i & 15u) == 0) {
                    wr_hex32(fd, start + (uint32_t)i);
                    wr_str(fd, ": ");
                }
                wr_hex8(fd, code[i]);
                wr_str(fd, ((i & 15u) == 15u || i + 1 == got) ? "\n" : " ");
            }
        }
    }

    if (esp >= 0x10000u) {
        uint32_t stk[48];
        size_t got = safe_read_mem((const void *)(uintptr_t)esp, stk, sizeof(stk)) / 4u;
        if (got > 0) {
            size_t i;
            wr_str(fd, "\n--- Stack Dwords at ESP ---\n");
            for (i = 0; i < got; i++) {
                if ((i & 3u) == 0) {
                    wr_hex32(fd, esp + (uint32_t)(i * 4u));
                    wr_str(fd, ": ");
                }
                wr_hex32(fd, stk[i]);
                wr_str(fd, ((i & 3u) == 3u || i + 1 == got) ? "\n" : " ");
            }
        }
    }

    if (g_dbg_enabled) {
        uint32_t total = g_ring_seq;
        uint32_t count = total < RING_CAP ? total : RING_CAP;
        uint32_t start = total - count;
        uint32_t i;
        wr_str(fd, "\n--- Recent Event Ring Buffer (");
        wr_uint(fd, count);
        wr_str(fd, " entries, total=");
        wr_uint(fd, total);
        wr_str(fd, ") ---\n");
        for (i = 0; i < count; i++) {
            const char *line = g_ring[(start + i) % RING_CAP];
            if (line[0]) {
                wr_str(fd, line);
                wr_str(fd, "\n");
            }
        }
    }
}

static void concat_path(char *out, size_t out_sz, const char *dir, const char *leaf)
{
    size_t dl = strlen(dir);
    size_t ll = strlen(leaf);
    if (dl + 1 + ll + 1 > out_sz) {
        out[0] = '\0';
        return;
    }
    memcpy(out, dir, dl);
    out[dl] = '/';
    memcpy(out + dl + 1, leaf, ll);
    out[dl + 1 + ll] = '\0';
}

static void tfe_diag_signal(int sig, siginfo_t *si, void *uc_v)
{
    const ucontext_t *uc = (const ucontext_t *)uc_v;
    int is_fatal = (sig != SIGUSR1);
    char path[640];

    if (g_in_handler) {
        if (is_fatal) {
            signal(sig, SIG_DFL);
            raise(sig);
        }
        return;
    }
    g_in_handler = 1;

    /* Always write summary + backtrace to stderr. */
    wr_str(STDERR_FILENO, "\n");
    write_report_to_fd(STDERR_FILENO, sig, si, uc);

    /* Write crash/snapshot bundle to crash_dir when debug mode is enabled (or SIGUSR1). */
    if (g_dbg_enabled && g_crash_dir[0]) {
        int rfd;
        mkdir(g_crash_dir, 0755);

        if (is_fatal) {
            concat_path(path, sizeof(path), g_crash_dir, "crash_report.txt");
        } else {
            char leaf[48];
            int seq = (int)++g_usr1_seq;
            snprintf(leaf, sizeof(leaf), "snapshot_%d.txt", seq);
            concat_path(path, sizeof(path), g_crash_dir, leaf);
        }
        if (path[0]) {
            rfd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (rfd >= 0) {
                write_report_to_fd(rfd, sig, si, uc);
                fsync(rfd);
                close(rfd);
            }
        }

        concat_path(path, sizeof(path), g_crash_dir, "last_frame.ppm");
        if (path[0]) dump_last_frame_ppm_safe(path);

        concat_path(path, sizeof(path), g_crash_dir, "maps.txt");
        if (path[0]) copy_proc_maps(path);

        wr_str(STDERR_FILENO, "TFE_CRASH_DIR: ");
        wr_str(STDERR_FILENO, g_crash_dir);
        wr_str(STDERR_FILENO, "\n");
    }

    if (is_fatal) {
        /* Restore default action so kernel dumps core (RLIMIT_CORE raised in tfe_debug_init).
         * For synchronous hardware faults, returning re-executes the exact faulting instruction
         * with SIG_DFL so the core dump captures Frame #0 and exact registers at the crash site. */
        signal(sig, SIG_DFL);
        if (sig == SIGSEGV || sig == SIGFPE || sig == SIGILL || sig == SIGBUS) {
            return;
        }
        raise(sig);
    }
    g_in_handler = 0;
}

static void mkdir_p(const char *path)
{
    char tmp[512];
    char *p;
    if (!path || !path[0]) return;
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

void tfe_debug_init(int enable_debug, const char *crash_dir,
                    const char *cmdline, const char *game_dir, const char *run_cwd)
{
    stack_t ss;
    struct sigaction sa;
    int sigs[] = { SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS, SIGTRAP, SIGUSR1 };
    size_t i;

    g_dbg_enabled = enable_debug ? 1 : 0;
    g_pid = getpid();
    snprintf(g_cmdline, sizeof(g_cmdline), "%s", cmdline ? cmdline : "");
    snprintf(g_game_dir, sizeof(g_game_dir), "%s", game_dir ? game_dir : "");
    snprintf(g_run_cwd, sizeof(g_run_cwd), "%s", run_cwd ? run_cwd : "");

    if (g_dbg_enabled) {
        struct rlimit rl;
        if (crash_dir && crash_dir[0]) {
            char parent[512];
            char *sl;
            snprintf(g_crash_dir, sizeof(g_crash_dir), "%s", crash_dir);
            snprintf(parent, sizeof(parent), "%s", g_crash_dir);
            sl = strrchr(parent, '/');
            if (sl && sl != parent) {
                *sl = '\0';
                mkdir_p(parent);
            }
        } else {
            time_t now = time(NULL);
            struct tm tm_now;
            char ts[32];
            mkdir_p("m32/build/crashes");
            if (localtime_r(&now, &tm_now)) {
                strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", &tm_now);
            } else {
                snprintf(ts, sizeof(ts), "%lu", (unsigned long)now);
            }
            snprintf(g_crash_dir, sizeof(g_crash_dir),
                     "m32/build/crashes/crash_%s_pid%d", ts, (int)g_pid);
        }

        /* Enable core dumps up to CORE_CAP_BYTES (256 MiB) so root FS cannot be filled. */
        prctl(PR_SET_DUMPABLE, 1, 0, 0, 0);
        if (getrlimit(RLIMIT_CORE, &rl) == 0) {
            rlim_t target = (rlim_t)CORE_CAP_BYTES;
            if (rl.rlim_max != RLIM_INFINITY && target > rl.rlim_max) target = rl.rlim_max;
            if (rl.rlim_cur < target) {
                rl.rlim_cur = target;
                setrlimit(RLIMIT_CORE, &rl);
            }
        }
        fprintf(stderr, "TFE_DEBUG: enabled pid=%d core_cap=%uMB crash_dir='%s'\n",
                (int)g_pid, (unsigned)(CORE_CAP_BYTES / (1024u * 1024u)), g_crash_dir);
        tfe_debug_log("INIT", "debug enabled pid=%d cmdline='%s'", (int)g_pid, g_cmdline);
    }

    memset(&ss, 0, sizeof(ss));
    ss.ss_sp = g_altstack_buf;
    ss.ss_size = sizeof(g_altstack_buf);
    sigaltstack(&ss, NULL);

    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = tfe_diag_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        sigaction(sigs[i], &sa, NULL);
    }
}
