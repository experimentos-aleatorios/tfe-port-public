/*
 * src/hal/hal_video.c -- FMV AVI video + audio renderer for tfe-port (m32-ilp32).
 *
 * Implements WinMM MCI "LSMOVIE" commands issued by t_46d330 (AVI movies):
 *   - open AVIVideo!<path> alias LSMOVIE
 *   - window LSMOVIE handle <hwnd>
 *   - put LSMOVIE destination at <x> <y> <w> <h>
 *   - status LSMOVIE video key color
 *   - play LSMOVIE notify
 *   - stop LSMOVIE wait / close LSMOVIE
 *
 * Spawns m32/tools/tfe_avi_stream.py (64-bit GStreamer avdec_indeo5 + avdec_adpcm_ms),
 * feeds decoded 44100Hz stereo S16LE audio into hal_audio.c's FMV ring buffer,
 * and presents A/V-synced BGRx frames onto the SDL2 window from the main thread.
 */
#define _GNU_SOURCE
#include "tfe_hal.h"

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define VQ_CAP 8
#define FMV_MCI_DEV_ID 2

typedef struct VideoFrame {
    uint32_t pts_ms;
    uint32_t w;
    uint32_t h;
    uint32_t *argb;
} VideoFrame;

static pthread_mutex_t g_vmu = PTHREAD_MUTEX_INITIALIZER;
static int g_fmv_enabled = 1;
static int g_opened = 0;
static char g_avi_path[1024];

static volatile int g_playing = 0;
static volatile int g_stop_req = 0;
static volatile int g_stream_eof = 0;
static int g_notify_sent = 0;

static pid_t g_child_pid = -1;
static int g_pipe_fd = -1;
static pthread_t g_reader_thr;
static int g_reader_running = 0;

static uint32_t g_start_ms = 0;
static uint32_t g_frames_shown = 0;
static uint32_t g_vid_w = 0;
static uint32_t g_vid_h = 0;

static VideoFrame g_vq[VQ_CAP];
static int g_vq_head = 0;
static int g_vq_tail = 0;
static int g_vq_count = 0;

void tfe_video_set_fmv_enabled(int enabled) { g_fmv_enabled = enabled ? 1 : 0; }
int tfe_video_is_fmv_enabled(void) { return g_fmv_enabled; }
int tfe_video_is_playing(void) { return g_playing ? 1 : 0; }

static int read_exact(int fd, void *buf, size_t n)
{
    uint8_t *p = (uint8_t *)buf;
    while (n > 0) {
        ssize_t r = read(fd, p, n);
        if (r > 0) {
            p += (size_t)r;
            n -= (size_t)r;
        } else if (r == 0) {
            return 0;
        } else if (errno != EINTR) {
            return 0;
        }
        if (g_stop_req) return 0;
    }
    return 1;
}

static void skip_exact(int fd, size_t n)
{
    uint8_t tmp[1024];
    while (n > 0 && !g_stop_req) {
        size_t chunk = n > sizeof(tmp) ? sizeof(tmp) : n;
        if (!read_exact(fd, tmp, chunk)) break;
        n -= chunk;
    }
}

static void *reader_thread_fn(void *arg)
{
    uint8_t hdr[20];
    uint32_t w, h, fps_n, fps_d;
    int fd = g_pipe_fd;
    (void)arg;

    if (!read_exact(fd, hdr, sizeof(hdr)) || memcmp(hdr, "TFEV", 4) != 0) {
        g_stream_eof = 1;
        return NULL;
    }
    memcpy(&w, hdr + 4, 4);
    memcpy(&h, hdr + 8, 4);
    memcpy(&fps_n, hdr + 12, 4);
    memcpy(&fps_d, hdr + 16, 4);
    if (w == 0 || h == 0 || w > 1920 || h > 1080) {
        g_stream_eof = 1;
        return NULL;
    }
    g_vid_w = w;
    g_vid_h = h;
    fprintf(stderr, "TFE_FMV: stream %ux%u @ %u/%u fps (%s)\n", w, h, fps_n, fps_d, g_avi_path);
    tfe_debug_log("FMV", "stream %ux%u %u/%u fps", w, h, fps_n, fps_d);

    while (!g_stop_req) {
        uint8_t phdr[9];
        uint8_t ptype;
        uint32_t pts_ms, plen;
        if (!read_exact(fd, phdr, sizeof(phdr))) break;
        ptype = phdr[0];
        memcpy(&pts_ms, phdr + 1, 4);
        memcpy(&plen, phdr + 5, 4);

        if (ptype == 'E') {
            break;
        } else if (ptype == 'A') {
            if (plen == 0 || plen > 2u * 1024u * 1024u) {
                skip_exact(fd, plen);
                continue;
            }
            {
                int16_t *pcm = (int16_t *)malloc(plen);
                if (!pcm) {
                    skip_exact(fd, plen);
                    continue;
                }
                if (!read_exact(fd, pcm, plen)) {
                    free(pcm);
                    break;
                }
                {
                    size_t total_fr = plen / 4u;
                    size_t off = 0;
                    while (off < total_fr && !g_stop_req) {
                        /* Throttle audio push if > 1.5s buffered */
                        if (!tfe_hal_is_headless() && tfe_audio_fmv_queued_frames() > 44100u * 3u / 2u) {
                            usleep(5000);
                            continue;
                        }
                        {
                            size_t pushed = tfe_audio_fmv_push(pcm + off * 2u, total_fr - off);
                            if (pushed == 0) {
                                if (tfe_hal_is_headless()) break;
                                usleep(5000);
                            } else {
                                off += pushed;
                            }
                        }
                    }
                }
                free(pcm);
            }
        } else if (ptype == 'V') {
            size_t expect = (size_t)w * (size_t)h * 4u;
            if (plen != expect) {
                skip_exact(fd, plen);
                continue;
            }
            {
                uint32_t *px = (uint32_t *)malloc(plen);
                if (!px) {
                    skip_exact(fd, plen);
                    continue;
                }
                if (!read_exact(fd, px, plen)) {
                    free(px);
                    break;
                }
                while (!g_stop_req) {
                    pthread_mutex_lock(&g_vmu);
                    if (g_vq_count < VQ_CAP) {
                        VideoFrame *slot = &g_vq[g_vq_tail];
                        slot->pts_ms = pts_ms;
                        slot->w = w;
                        slot->h = h;
                        slot->argb = px;
                        g_vq_tail = (g_vq_tail + 1) % VQ_CAP;
                        g_vq_count++;
                        pthread_mutex_unlock(&g_vmu);
                        px = NULL;
                        break;
                    }
                    pthread_mutex_unlock(&g_vmu);
                    usleep(5000);
                }
                free(px);
            }
        } else {
            skip_exact(fd, plen);
        }
    }

    g_stream_eof = 1;
    return NULL;
}

static int locate_decoder_script(char *out, size_t out_sz)
{
    char exe[1024];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (n > 0) {
        char *sl;
        exe[n] = '\0';
        sl = strrchr(exe, '/');
        if (sl) {
            *sl = '\0';
            if (snprintf(out, out_sz, "%s/../../m32/tools/tfe_avi_stream.py", exe) < (int)out_sz &&
                access(out, R_OK) == 0) {
                return 1;
            }
        }
    }
    if (access("m32/tools/tfe_avi_stream.py", R_OK) == 0) {
        snprintf(out, out_sz, "m32/tools/tfe_avi_stream.py");
        return 1;
    }
    return 0;
}

static void stop_playback_internal(void)
{
    int i;
    g_stop_req = 1;
    if (g_child_pid > 0) {
        kill(g_child_pid, SIGTERM);
    }
    if (g_pipe_fd >= 0) {
        close(g_pipe_fd);
        g_pipe_fd = -1;
    }
    if (g_reader_running) {
        pthread_join(g_reader_thr, NULL);
        g_reader_running = 0;
    }
    if (g_child_pid > 0) {
        int st = 0;
        waitpid(g_child_pid, &st, 0);
        g_child_pid = -1;
    }
    pthread_mutex_lock(&g_vmu);
    for (i = 0; i < VQ_CAP; i++) {
        free(g_vq[i].argb);
        g_vq[i].argb = NULL;
    }
    g_vq_head = g_vq_tail = g_vq_count = 0;
    pthread_mutex_unlock(&g_vmu);

    tfe_audio_fmv_clear();
    if (g_playing) {
        fprintf(stderr, "TFE_FMV: stopped after %u frames (%s)\n", g_frames_shown, g_avi_path);
        tfe_debug_log("FMV", "stopped frames=%u", g_frames_shown);
    }
    g_playing = 0;
    g_stream_eof = 0;
}

static int start_playback(void)
{
    char script[1024];
    int pfd[2];
    pid_t pid;

    stop_playback_internal();
    if (!g_opened || !g_avi_path[0]) return -1;
    if (!locate_decoder_script(script, sizeof(script))) {
        fprintf(stderr, "TFE_FMV: decoder script m32/tools/tfe_avi_stream.py not found\n");
        return -1;
    }
    tfe_audio_init(tfe_hal_is_headless());
    tfe_audio_fmv_clear();

    if (pipe(pfd) != 0) return -1;
    pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    if (pid == 0) {
        char *argv_exec[4];
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[0]);
        close(pfd[1]);
        argv_exec[0] = (char *)"python3";
        argv_exec[1] = script;
        argv_exec[2] = g_avi_path;
        argv_exec[3] = NULL;
        execvp("python3", argv_exec);
        _exit(127);
    }
    close(pfd[1]);

    g_child_pid = pid;
    g_pipe_fd = pfd[0];
    g_stop_req = 0;
    g_stream_eof = 0;
    g_notify_sent = 0;
    g_frames_shown = 0;
    g_start_ms = tfe_hal_ticks_ms();
    g_playing = 1;

    if (pthread_create(&g_reader_thr, NULL, reader_thread_fn, NULL) != 0) {
        stop_playback_internal();
        return -1;
    }
    g_reader_running = 1;
    return 0;
}

void tfe_video_tick(void)
{
    VideoFrame fr;
    int have = 0;
    int done = 0;

    if (!g_playing) return;

    pthread_mutex_lock(&g_vmu);
    if (g_vq_count > 0) {
        uint64_t a_played = tfe_audio_fmv_played_frames();
        uint32_t now_ms;
        if (g_frames_shown == 0) {
            /* Anchor wall clock to the first decoded frame arrival (ignores helper startup latency). */
            g_start_ms = tfe_hal_ticks_ms();
        }
        if (!tfe_hal_is_headless() && a_played > 0) {
            now_ms = (uint32_t)((a_played * 1000ull) / 44100ull);
        } else {
            now_ms = tfe_hal_ticks_ms() - g_start_ms;
        }
        if (tfe_hal_is_headless() || g_vq[g_vq_head].pts_ms <= now_ms + 8u) {
            fr = g_vq[g_vq_head];
            g_vq[g_vq_head].argb = NULL;
            g_vq_head = (g_vq_head + 1) % VQ_CAP;
            g_vq_count--;
            have = 1;
            /* Drop late frames if we fell behind (>120ms) while keeping latest */
            while (!tfe_hal_is_headless() && g_vq_count > 0 && g_vq[g_vq_head].pts_ms + 120u < now_ms) {
                free(fr.argb);
                fr = g_vq[g_vq_head];
                g_vq[g_vq_head].argb = NULL;
                g_vq_head = (g_vq_head + 1) % VQ_CAP;
                g_vq_count--;
            }
        }
    } else if (g_stream_eof && (tfe_hal_is_headless() || tfe_audio_fmv_queued_frames() == 0)) {
        done = 1;
    }
    pthread_mutex_unlock(&g_vmu);

    if (have && fr.argb) {
        g_frames_shown++;
        tfe_hal_present_argb8888(fr.argb, (int)fr.w, (int)fr.h);
        free(fr.argb);
    } else if (done && !g_notify_sent) {
        g_notify_sent = 1;
        stop_playback_internal();
        tfe_hal_post_wndproc(0x03B9u /* MM_MCINOTIFY */, 1u /* MCI_NOTIFY_SUCCESSFUL */, FMV_MCI_DEV_ID);
    }
}

void tfe_video_shutdown(void)
{
    stop_playback_internal();
    g_opened = 0;
    g_avi_path[0] = '\0';
}

int tfe_video_mci_command(const char *cmd, char *ret, size_t ret_sz)
{
    if (!cmd) return 257;
    if (ret && ret_sz > 0) ret[0] = '\0';

    if (strncasecmp(cmd, "open ", 5) == 0) {
        const char *bang = strchr(cmd, '!');
        const char *alias = strcasestr(cmd, " alias ");
        char raw_path[512];
        char resolved[1024];
        size_t len;

        if (!g_fmv_enabled) {
            fprintf(stderr, "TFE_FMV: skipped (disabled): '%s'\n", cmd);
            return 257;
        }
        if (!bang || !alias || alias <= bang + 1) return 257;
        len = (size_t)(alias - (bang + 1));
        if (len >= sizeof(raw_path)) len = sizeof(raw_path) - 1;
        memcpy(raw_path, bang + 1, len);
        raw_path[len] = '\0';

        if (!tfe_resolve_ro_path(raw_path, resolved, sizeof(resolved))) {
            fprintf(stderr, "TFE_FMV: file not found: '%s'\n", raw_path);
            return 257;
        }
        stop_playback_internal();
        snprintf(g_avi_path, sizeof(g_avi_path), "%s", resolved);
        g_opened = 1;
        if (ret && ret_sz > 0) snprintf(ret, ret_sz, "%d", FMV_MCI_DEV_ID);
        fprintf(stderr, "TFE_FMV: opened '%s'\n", g_avi_path);
        tfe_debug_log("FMV", "open '%s'", g_avi_path);
        return 0;
    }

    if (strncasecmp(cmd, "window ", 7) == 0 || strncasecmp(cmd, "put ", 4) == 0) {
        return g_opened ? 0 : 257;
    }

    if (strcasestr(cmd, "video key color") != NULL) {
        if (ret && ret_sz > 0) snprintf(ret, ret_sz, "0");
        return g_opened ? 0 : 257;
    }

    if (strncasecmp(cmd, "play ", 5) == 0) {
        if (!g_opened) return 257;
        return (start_playback() == 0) ? 0 : 257;
    }

    if (strncasecmp(cmd, "stop ", 5) == 0) {
        stop_playback_internal();
        return 0;
    }

    if (strncasecmp(cmd, "close ", 6) == 0) {
        stop_playback_internal();
        g_opened = 0;
        g_avi_path[0] = '\0';
        return 0;
    }

    return 257;
}
