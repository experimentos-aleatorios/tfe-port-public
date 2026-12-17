/*
 * src/hal/hal_sdl2.c -- SDL2 video/event/timer/frame-dump HAL for tfe-port (m32-ilp32).
 */
#include "tfe_hal.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_sdl_ready = 0;
static int g_headless = 1;
static int g_scale = 1;
static int g_aspect_num = 4;
static int g_aspect_den = 3;
static int g_smooth_mode = 0;
static int g_refresh_hz = 60;
static int g_vsync_active = 0;
static uint64_t g_last_smooth_us = 0;
static double g_next_smooth_us = 0.0;
static SDL_Window *g_win = NULL;
static SDL_Renderer *g_ren = NULL;
static SDL_Texture *g_tex = NULL;
static int g_tex_w = 0;
static int g_tex_h = 0;
static int g_win_w = 0;
static int g_win_h = 0;
static uint32_t *g_argb = NULL;
static size_t g_argb_cap = 0;
static int g_last_w = 0;
static int g_last_h = 0;
static uint32_t g_last_crc = 0;
static uint32_t g_last_present_ms = 0;

static int g_max_frames = 0;
static int g_frame_count = 0;
static int g_should_quit = 0;
static int g_quit_req_count = 0;
static int g_quit_req_frame = 0;
static int g_verbose = 0;
static char g_dump_ppm[512];
static uint8_t g_dik[256];
static uint8_t g_vk[256];
static uint8_t g_dik_live[256];
static uint8_t g_vk_live[256];
static int g_input_latch = 0;
static int g_auto_enter[16];
static int g_auto_enter_n = 0;

static void *g_wndproc = NULL;
static void *g_hwnd = NULL;

typedef struct TfeTimer {
    int active;
    unsigned id;
    unsigned interval_ms;
    uint32_t next_fire_ms;
    void *proc;
    void *hwnd;
} TfeTimer;

static TfeTimer g_timers[16];

int tfe_hal_is_headless(void) { return g_headless; }

void tfe_hal_set_scale(int scale)
{
    if (scale < 1) scale = 1;
    if (scale > 6) scale = 6;
    g_scale = scale;
}

int tfe_hal_set_aspect(int num, int den)
{
    if (!((num == 4 && den == 3) || (num == 16 && den == 9))) {
        return -1;
    }
    g_aspect_num = num;
    g_aspect_den = den;
    return 0;
}

int tfe_hal_aspect_is_wide(void)
{
    return (g_aspect_num * 3) > (g_aspect_den * 4);
}

int tfe_hal_aspect_width(int height)
{
    int base_w, w;
    if (height <= 0) height = 240;
    base_w = (height * 4 + 1) / 3;
    if (!tfe_hal_aspect_is_wide()) return base_w;
    w = (height * g_aspect_num + g_aspect_den / 2) / g_aspect_den;
    w = (w + 3) & ~3;
    if (w < base_w) w = base_w;
    if (((w - base_w) & 1) != 0) w += 2;
    return w;
}

int tfe_hal_aspect_pad_x(int width, int height)
{
    int base_w;
    if (!tfe_hal_aspect_is_wide() || width <= 0 || height <= 0) return 0;
    base_w = (height * 4 + 1) / 3;
    if (width <= base_w) return 0;
    return (width - base_w) / 2;
}

void tfe_hal_set_smooth(int enabled)
{
    g_smooth_mode = enabled ? 1 : 0;
}

int tfe_hal_get_refresh_hz(void)
{
    return (g_refresh_hz > 0) ? g_refresh_hz : 60;
}

int tfe_hal_has_vsync(void)
{
    return g_vsync_active;
}

uint64_t tfe_hal_ticks_us(void)
{
    uint64_t freq, cnt;
    if (!g_sdl_ready) return 0u;
    freq = SDL_GetPerformanceFrequency();
    if (freq == 0u) return (uint64_t)SDL_GetTicks() * 1000u;
    cnt = SDL_GetPerformanceCounter();
    return (cnt / freq) * 1000000u + ((cnt % freq) * 1000000u) / freq;
}

static void refresh_display_hz(void)
{
    SDL_DisplayMode dm;
    int disp;
    if (!g_win || g_headless) return;
    disp = SDL_GetWindowDisplayIndex(g_win);
    if (disp < 0) disp = 0;
    if (SDL_GetCurrentDisplayMode(disp, &dm) == 0 && dm.refresh_rate > 0) {
        g_refresh_hz = dm.refresh_rate;
    } else if (g_refresh_hz <= 0) {
        g_refresh_hz = 60;
    }
}

void tfe_hal_wait_refresh(void)
{
    double period_us;
    uint64_t now_us;
    if (g_headless || !g_sdl_ready) return;
    period_us = 1000000.0 / (double)tfe_hal_get_refresh_hz();
    now_us = tfe_hal_ticks_us();

    if (g_vsync_active) {
        /* SDL_RenderPresent already synced to vblank; guard against early return if occluded/uncomposited. */
        if (g_last_smooth_us != 0u && (double)(now_us - g_last_smooth_us) < period_us * 0.5) {
            uint64_t target = g_last_smooth_us + (uint64_t)(period_us + 0.5);
            while ((now_us = tfe_hal_ticks_us()) < target) {
                uint64_t rem = target - now_us;
                if (rem > 1500u) SDL_Delay((uint32_t)((rem - 1000u) / 1000u));
            }
        }
        g_last_smooth_us = tfe_hal_ticks_us();
        return;
    }

    if (g_next_smooth_us <= 0.0 || (double)now_us - g_next_smooth_us > period_us * 4.0) {
        g_next_smooth_us = (double)now_us + period_us;
    } else {
        while ((double)(now_us = tfe_hal_ticks_us()) < g_next_smooth_us) {
            double rem = g_next_smooth_us - (double)now_us;
            if (rem > 1500.0) SDL_Delay((uint32_t)((rem - 1000.0) / 1000.0));
        }
        g_next_smooth_us += period_us;
    }
    g_last_smooth_us = tfe_hal_ticks_us();
}

void tfe_hal_input_set_latch(int enabled)
{
    g_input_latch = enabled ? 1 : 0;
}

void tfe_hal_input_flush_latch(void)
{
    memcpy(g_dik, g_dik_live, sizeof(g_dik));
    memcpy(g_vk, g_vk_live, sizeof(g_vk));
}

void tfe_set_boot_limits(int max_frames, const char *dump_ppm_path, int verbose_log)
{
    g_max_frames = max_frames;
    g_verbose = verbose_log;
    g_dump_ppm[0] = '\0';
    if (dump_ppm_path && dump_ppm_path[0]) {
        strncpy(g_dump_ppm, dump_ppm_path, sizeof(g_dump_ppm) - 1);
        g_dump_ppm[sizeof(g_dump_ppm) - 1] = '\0';
    }
}

int tfe_should_quit(void) { return g_should_quit; }
int tfe_get_frame_count(void) { return g_frame_count; }
const uint8_t *tfe_hal_get_dik_state(void) { return g_dik; }
const uint8_t *tfe_hal_get_vk_state(void) { return g_vk; }

int tfe_hal_get_last_frame(const uint32_t **out_argb, int *out_w, int *out_h, uint32_t *out_crc)
{
    if (!g_argb || g_last_w <= 0 || g_last_h <= 0) return 0;
    if (out_argb) *out_argb = g_argb;
    if (out_w) *out_w = g_last_w;
    if (out_h) *out_h = g_last_h;
    if (out_crc) *out_crc = g_last_crc;
    return 1;
}

void tfe_hal_get_window_size(int *out_w, int *out_h)
{
    int w = 0, h = 0;
    if (g_win) SDL_GetWindowSize(g_win, &w, &h);
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

void tfe_hal_add_auto_enter(int frame)
{
    if (frame > 0 && g_auto_enter_n < (int)(sizeof(g_auto_enter) / sizeof(g_auto_enter[0]))) {
        g_auto_enter[g_auto_enter_n++] = frame;
    }
}

void tfe_hal_set_wndproc(void *wndproc, void *hwnd) { g_wndproc = wndproc; g_hwnd = hwnd; }

void tfe_hal_post_wndproc(unsigned msg, unsigned wparam, long lparam)
{
    if (g_wndproc) {
        ((long (__attribute__((stdcall)) *)(void *, unsigned, unsigned, long))g_wndproc)(
            g_hwnd, msg, wparam, lparam);
    }
}

void tfe_hal_set_timer(unsigned id, unsigned interval_ms, void *proc, void *hwnd)
{
    int i, free_slot = -1;
    uint32_t now = tfe_hal_ticks_ms();
    if (interval_ms == 0) interval_ms = 1;
    for (i = 0; i < 16; i++) {
        if (g_timers[i].active && g_timers[i].id == id) {
            free_slot = i;
            break;
        }
        if (!g_timers[i].active && free_slot < 0) free_slot = i;
    }
    if (free_slot >= 0) {
        g_timers[free_slot].active = 1;
        g_timers[free_slot].id = id;
        g_timers[free_slot].interval_ms = interval_ms;
        g_timers[free_slot].next_fire_ms = now + interval_ms;
        g_timers[free_slot].proc = proc;
        g_timers[free_slot].hwnd = hwnd ? hwnd : g_hwnd;
    }
}

void tfe_hal_kill_timer(unsigned id)
{
    int i;
    for (i = 0; i < 16; i++) {
        if (g_timers[i].active && g_timers[i].id == id) {
            g_timers[i].active = 0;
        }
    }
}

static void pump_win32_timers(void)
{
    int i;
    uint32_t now = tfe_hal_ticks_ms();
    for (i = 0; i < 16; i++) {
        if (g_timers[i].active && (int32_t)(now - g_timers[i].next_fire_ms) >= 0) {
            void *proc = g_timers[i].proc;
            void *hwnd = g_timers[i].hwnd;
            unsigned id = g_timers[i].id;
            g_timers[i].next_fire_ms = now + g_timers[i].interval_ms;
            if (proc) {
                ((void (__attribute__((stdcall)) *)(void *, unsigned, unsigned, uint32_t))proc)(
                    hwnd, 0x0113u /* WM_TIMER */, id, now);
            }
        }
    }
}

static void ensure_sdl(int headless)
{
    if (g_sdl_ready) return;
    g_headless = headless;
    if (headless) {
        SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "tfe_hal: SDL_Init failed: %s\n", SDL_GetError());
        return;
    }
    g_sdl_ready = 1;
}

int tfe_hal_init_headless(void)
{
    ensure_sdl(1);
    return g_sdl_ready ? 0 : -1;
}

int tfe_hal_init_video(int width, int height, int headless)
{
    int disp_w, win_w, win_h;
    ensure_sdl(headless);
    if (!g_sdl_ready) return -1;
    if (width <= 0) width = 320;
    if (height <= 0) height = 240;
    disp_w = width;
    if (tfe_hal_aspect_is_wide()) {
        int aw = tfe_hal_aspect_width(height);
        if (aw > disp_w) disp_w = aw;
    }
    win_w = disp_w * g_scale;
    win_h = height * g_scale;

    if (!g_win) {
        char title[128];
        snprintf(title, sizeof(title),
                 tfe_debug_is_enabled() ? "The Fifth Element (tfe-port m32) [DEBUG %dx]"
                                        : "The Fifth Element (tfe-port m32) [%dx]",
                 g_scale);
        g_win = SDL_CreateWindow(
            title,
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            win_w, win_h,
            SDL_WINDOW_SHOWN);
        if (!g_win) {
            fprintf(stderr, "tfe_hal: SDL_CreateWindow failed: %s\n", SDL_GetError());
            return -1;
        }
        g_vsync_active = 0;
        refresh_display_hz();
        if (g_smooth_mode && !headless) {
            SDL_RendererInfo rinfo;
            SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
            g_ren = SDL_CreateRenderer(g_win, -1,
                                       SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
            if (g_ren && SDL_GetRendererInfo(g_ren, &rinfo) == 0) {
                g_vsync_active = (rinfo.flags & SDL_RENDERER_PRESENTVSYNC) ? 1 : 0;
            }
        }
        if (!g_ren) {
            g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);
            g_vsync_active = 0;
        }
        if (!g_ren) {
            fprintf(stderr, "tfe_hal: SDL_CreateRenderer failed: %s\n", SDL_GetError());
            return -1;
        }
        if (!headless) {
            SDL_RendererInfo rinfo;
            const char *rname = "unknown";
            int aw = 0, ah = 0;
            if (SDL_GetRendererInfo(g_ren, &rinfo) == 0 && rinfo.name) rname = rinfo.name;
            SDL_GetWindowSize(g_win, &aw, &ah);
            fprintf(stderr, "TFE_VIDEO: windowed %dx%d (fb=%dx%d scale=%dx driver=%s renderer=%s refresh=%dHz vsync=%d)\n",
                    aw, ah, width, height, g_scale,
                    SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "?",
                    rname, g_refresh_hz, g_vsync_active);
            tfe_debug_log("VIDEO", "windowed %dx%d fb=%dx%d scale=%dx renderer=%s hz=%d vsync=%d",
                          aw, ah, width, height, g_scale, rname, g_refresh_hz, g_vsync_active);
        }
        g_win_w = win_w;
        g_win_h = win_h;
    } else if (!g_headless && (win_w != g_win_w || win_h != g_win_h)) {
        SDL_SetWindowSize(g_win, win_w, win_h);
        g_win_w = win_w;
        g_win_h = win_h;
        fprintf(stderr, "TFE_VIDEO: resize window -> %dx%d (fb=%dx%d scale=%dx)\n",
                win_w, win_h, width, height, g_scale);
        tfe_debug_log("VIDEO", "resize -> %dx%d fb=%dx%d", win_w, win_h, width, height);
    }

    if (g_ren && (width != g_tex_w || height != g_tex_h)) {
        if (g_tex) SDL_DestroyTexture(g_tex);
        g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888,
                                  SDL_TEXTUREACCESS_STREAMING, width, height);
        g_tex_w = width;
        g_tex_h = height;
    }
    return 0;
}

void tfe_hal_shutdown(void)
{
    tfe_video_shutdown();
    tfe_audio_shutdown();
    free(g_argb); g_argb = NULL; g_argb_cap = 0;
    g_last_w = g_last_h = 0;
    if (g_tex) { SDL_DestroyTexture(g_tex); g_tex = NULL; }
    if (g_ren) { SDL_DestroyRenderer(g_ren); g_ren = NULL; }
    if (g_win) { SDL_DestroyWindow(g_win); g_win = NULL; }
    g_tex_w = g_tex_h = 0;
    g_win_w = g_win_h = 0;
    if (g_sdl_ready) {
        SDL_Quit();
        g_sdl_ready = 0;
    }
}

static int sdl_scancode_to_dik(SDL_Scancode sc)
{
    switch (sc) {
    case SDL_SCANCODE_ESCAPE:     return 0x01;
    case SDL_SCANCODE_1:          return 0x02;
    case SDL_SCANCODE_2:          return 0x03;
    case SDL_SCANCODE_3:          return 0x04;
    case SDL_SCANCODE_4:          return 0x05;
    case SDL_SCANCODE_5:          return 0x06;
    case SDL_SCANCODE_6:          return 0x07;
    case SDL_SCANCODE_7:          return 0x08;
    case SDL_SCANCODE_8:          return 0x09;
    case SDL_SCANCODE_9:          return 0x0A;
    case SDL_SCANCODE_0:          return 0x0B;
    case SDL_SCANCODE_MINUS:      return 0x0C;
    case SDL_SCANCODE_EQUALS:     return 0x0D;
    case SDL_SCANCODE_BACKSPACE:  return 0x0E;
    case SDL_SCANCODE_TAB:        return 0x0F;
    case SDL_SCANCODE_Q:          return 0x10;
    case SDL_SCANCODE_W:          return 0x11;
    case SDL_SCANCODE_E:          return 0x12;
    case SDL_SCANCODE_R:          return 0x13;
    case SDL_SCANCODE_T:          return 0x14;
    case SDL_SCANCODE_Y:          return 0x15;
    case SDL_SCANCODE_U:          return 0x16;
    case SDL_SCANCODE_I:          return 0x17;
    case SDL_SCANCODE_O:          return 0x18;
    case SDL_SCANCODE_P:          return 0x19;
    case SDL_SCANCODE_LEFTBRACKET:  return 0x1A;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1B;
    case SDL_SCANCODE_RETURN:     return 0x1C;
    case SDL_SCANCODE_LCTRL:      return 0x1D;
    case SDL_SCANCODE_A:          return 0x1E;
    case SDL_SCANCODE_S:          return 0x1F;
    case SDL_SCANCODE_D:          return 0x20;
    case SDL_SCANCODE_F:          return 0x21;
    case SDL_SCANCODE_G:          return 0x22;
    case SDL_SCANCODE_H:          return 0x23;
    case SDL_SCANCODE_J:          return 0x24;
    case SDL_SCANCODE_K:          return 0x25;
    case SDL_SCANCODE_L:          return 0x26;
    case SDL_SCANCODE_SEMICOLON:  return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;
    case SDL_SCANCODE_GRAVE:      return 0x29;
    case SDL_SCANCODE_LSHIFT:     return 0x2A;
    case SDL_SCANCODE_BACKSLASH:  return 0x2B;
    case SDL_SCANCODE_Z:          return 0x2C;
    case SDL_SCANCODE_X:          return 0x2D;
    case SDL_SCANCODE_C:          return 0x2E;
    case SDL_SCANCODE_V:          return 0x2F;
    case SDL_SCANCODE_B:          return 0x30;
    case SDL_SCANCODE_N:          return 0x31;
    case SDL_SCANCODE_M:          return 0x32;
    case SDL_SCANCODE_COMMA:      return 0x33;
    case SDL_SCANCODE_PERIOD:     return 0x34;
    case SDL_SCANCODE_SLASH:      return 0x35;
    case SDL_SCANCODE_RSHIFT:     return 0x36;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_LALT:       return 0x38;
    case SDL_SCANCODE_SPACE:      return 0x39;
    case SDL_SCANCODE_CAPSLOCK:   return 0x3A;
    case SDL_SCANCODE_F1:         return 0x3B;
    case SDL_SCANCODE_F2:         return 0x3C;
    case SDL_SCANCODE_F3:         return 0x3D;
    case SDL_SCANCODE_F4:         return 0x3E;
    case SDL_SCANCODE_F5:         return 0x3F;
    case SDL_SCANCODE_F6:         return 0x40;
    case SDL_SCANCODE_F7:         return 0x41;
    case SDL_SCANCODE_F8:         return 0x42;
    case SDL_SCANCODE_F9:         return 0x43;
    case SDL_SCANCODE_F10:        return 0x44;
    case SDL_SCANCODE_KP_7:       return 0x47;
    case SDL_SCANCODE_KP_8:       return 0x48;
    case SDL_SCANCODE_KP_9:       return 0x49;
    case SDL_SCANCODE_KP_MINUS:   return 0x4A;
    case SDL_SCANCODE_KP_4:       return 0x4B;
    case SDL_SCANCODE_KP_5:       return 0x4C;
    case SDL_SCANCODE_KP_6:       return 0x4D;
    case SDL_SCANCODE_KP_PLUS:    return 0x4E;
    case SDL_SCANCODE_KP_1:       return 0x4F;
    case SDL_SCANCODE_KP_2:       return 0x50;
    case SDL_SCANCODE_KP_3:       return 0x51;
    case SDL_SCANCODE_KP_0:       return 0x52;
    case SDL_SCANCODE_KP_PERIOD:  return 0x53;
    case SDL_SCANCODE_F11:        return 0x57;
    case SDL_SCANCODE_F12:        return 0x58;
    case SDL_SCANCODE_KP_ENTER:   return 0x9C;
    case SDL_SCANCODE_RCTRL:      return 0x9D;
    case SDL_SCANCODE_KP_DIVIDE:  return 0xB5;
    case SDL_SCANCODE_RALT:       return 0xB8;
    case SDL_SCANCODE_HOME:       return 0xC7;
    case SDL_SCANCODE_UP:         return 0xC8;
    case SDL_SCANCODE_PAGEUP:     return 0xC9;
    case SDL_SCANCODE_LEFT:       return 0xCB;
    case SDL_SCANCODE_RIGHT:      return 0xCD;
    case SDL_SCANCODE_END:        return 0xCF;
    case SDL_SCANCODE_DOWN:       return 0xD0;
    case SDL_SCANCODE_PAGEDOWN:   return 0xD1;
    case SDL_SCANCODE_INSERT:     return 0xD2;
    case SDL_SCANCODE_DELETE:     return 0xD3;
    default: return -1;
    }
}

static int sdl_scancode_to_vk(SDL_Scancode sc)
{
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return 'A' + (sc - SDL_SCANCODE_A);
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return '1' + (sc - SDL_SCANCODE_1);
    if (sc == SDL_SCANCODE_0) return '0';
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12) return 0x70 + (sc - SDL_SCANCODE_F1);
    switch (sc) {
    case SDL_SCANCODE_BACKSPACE: return 0x08;
    case SDL_SCANCODE_TAB:       return 0x09;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:  return 0x0D;
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT:    return 0x10;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL:     return 0x11;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT:      return 0x12;
    case SDL_SCANCODE_PAUSE:     return 0x13;
    case SDL_SCANCODE_CAPSLOCK:  return 0x14;
    case SDL_SCANCODE_ESCAPE:    return 0x1B;
    case SDL_SCANCODE_SPACE:     return 0x20;
    case SDL_SCANCODE_PAGEUP:    return 0x21;
    case SDL_SCANCODE_PAGEDOWN:  return 0x22;
    case SDL_SCANCODE_END:       return 0x23;
    case SDL_SCANCODE_HOME:      return 0x24;
    case SDL_SCANCODE_LEFT:      return 0x25;
    case SDL_SCANCODE_UP:        return 0x26;
    case SDL_SCANCODE_RIGHT:     return 0x27;
    case SDL_SCANCODE_DOWN:      return 0x28;
    case SDL_SCANCODE_INSERT:    return 0x2D;
    case SDL_SCANCODE_DELETE:    return 0x2E;
    case SDL_SCANCODE_KP_0:      return 0x60;
    case SDL_SCANCODE_KP_1:      return 0x61;
    case SDL_SCANCODE_KP_2:      return 0x62;
    case SDL_SCANCODE_KP_3:      return 0x63;
    case SDL_SCANCODE_KP_4:      return 0x64;
    case SDL_SCANCODE_KP_5:      return 0x65;
    case SDL_SCANCODE_KP_6:      return 0x66;
    case SDL_SCANCODE_KP_7:      return 0x67;
    case SDL_SCANCODE_KP_8:      return 0x68;
    case SDL_SCANCODE_KP_9:      return 0x69;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x6A;
    case SDL_SCANCODE_KP_PLUS:   return 0x6B;
    case SDL_SCANCODE_KP_MINUS:  return 0x6D;
    case SDL_SCANCODE_KP_PERIOD: return 0x6E;
    case SDL_SCANCODE_KP_DIVIDE: return 0x6F;
    case SDL_SCANCODE_SEMICOLON: return 0xBA;
    case SDL_SCANCODE_EQUALS:    return 0xBB;
    case SDL_SCANCODE_COMMA:     return 0xBC;
    case SDL_SCANCODE_MINUS:     return 0xBD;
    case SDL_SCANCODE_PERIOD:    return 0xBE;
    case SDL_SCANCODE_SLASH:     return 0xBF;
    case SDL_SCANCODE_GRAVE:     return 0xC0;
    case SDL_SCANCODE_LEFTBRACKET:  return 0xDB;
    case SDL_SCANCODE_BACKSLASH:    return 0xDC;
    case SDL_SCANCODE_RIGHTBRACKET: return 0xDD;
    case SDL_SCANCODE_APOSTROPHE:   return 0xDE;
    default: return -1;
    }
}

void tfe_hal_pump_events(void)
{
    SDL_Event ev;
    int i, auto_ret = 0;
    if (!g_sdl_ready) return;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            g_should_quit = 1;
            g_quit_req_count++;
            if (g_quit_req_count == 1) g_quit_req_frame = g_frame_count;
            tfe_debug_log("INPUT", "SDL_QUIT #%d", g_quit_req_count);
            if (g_wndproc && g_quit_req_count == 1) {
                ((long (__attribute__((stdcall)) *)(void *, unsigned, unsigned, long))g_wndproc)(
                    g_hwnd, 0x0010 /* WM_CLOSE */, 0, 0);
            } else {
                fprintf(stderr, "TFE_HAL: window closed by user (frames=%d)\n", g_frame_count);
                fflush(stderr);
                tfe_hal_shutdown();
                exit(0);
            }
        } else if (ev.type == SDL_WINDOWEVENT) {
            if (ev.window.event == SDL_WINDOWEVENT_MOVED ||
                ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                refresh_display_hz();
            }
        } else if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
            int dik = sdl_scancode_to_dik(ev.key.keysym.scancode);
            int vk = sdl_scancode_to_vk(ev.key.keysym.scancode);
            uint8_t st = (ev.type == SDL_KEYDOWN) ? 0x80u : 0u;
            if (dik >= 0 && dik < 256) {
                g_dik_live[dik] = st;
                if (st || !g_input_latch) g_dik[dik] = st;
            }
            if (vk >= 0 && vk < 256) {
                g_vk_live[vk] = st;
                if (st || !g_input_latch) g_vk[vk] = st;
            }
            if (!ev.key.repeat) {
                tfe_debug_log("KEY", "%s sc=%d (%s) vk=0x%02x dik=0x%02x",
                              (ev.type == SDL_KEYDOWN) ? "DN" : "UP",
                              (int)ev.key.keysym.scancode,
                              SDL_GetScancodeName(ev.key.keysym.scancode),
                              vk >= 0 ? vk : 0, dik >= 0 ? dik : 0);
            }
        }
    }
    if (g_quit_req_count > 0 && g_frame_count - g_quit_req_frame > 30) {
        fprintf(stderr, "TFE_HAL: clean exit after WM_CLOSE (frames=%d)\n", g_frame_count);
        fflush(stderr);
        tfe_hal_shutdown();
        exit(0);
    }
    if (g_auto_enter_n > 0) {
        for (i = 0; i < g_auto_enter_n; i++) {
            if (g_frame_count >= g_auto_enter[i] && g_frame_count < g_auto_enter[i] + 3) {
                auto_ret = 1;
                break;
            }
        }
        uint8_t st = auto_ret ? 0x80u : 0u;
        g_vk_live[0x0D] = st;
        g_dik_live[0x1C] = st;
        if (st || !g_input_latch) {
            g_vk[0x0D] = st;
            g_dik[0x1C] = st;
        }
    }
    pump_win32_timers();
    tfe_video_tick();
}

static void dump_ppm(const uint32_t *argb, int w, int h)
{
    FILE *fp = fopen(g_dump_ppm, "wb");
    int i;
    if (!fp) return;
    fprintf(fp, "P6\n%d %d\n255\n", w, h);
    for (i = 0; i < w * h; i++) {
        uint8_t rgb[3];
        rgb[0] = (uint8_t)((argb[i] >> 16) & 0xFFu);
        rgb[1] = (uint8_t)((argb[i] >> 8) & 0xFFu);
        rgb[2] = (uint8_t)(argb[i] & 0xFFu);
        fwrite(rgb, 1, 3, fp);
    }
    fclose(fp);
}

static void finish_present(int w, int h, uint32_t nonzero, uint32_t crc)
{
    g_frame_count++;
    if (g_verbose || g_frame_count <= 3 || g_frame_count == g_max_frames) {
        fprintf(stderr, "TFE_FRAME: #%d %dx%d nonzero_px=%u crc=0x%08x\n",
                g_frame_count, w, h, nonzero, crc);
    }
    if (g_frame_count <= 5 || (g_frame_count % 60) == 0) {
        tfe_debug_log("FRAME", "#%d %dx%d nonzero=%u crc=0x%08x",
                      g_frame_count, w, h, nonzero, crc);
    }
    if (g_dump_ppm[0] && (g_frame_count == g_max_frames || (g_max_frames == 0 && g_frame_count == 1) || nonzero > 0)) {
        dump_ppm(g_argb, w, h);
    }
    if (g_max_frames > 0 && g_frame_count >= g_max_frames) {
        fprintf(stderr, "TFE_BOOT_DONE: reached max_frames=%d (last %dx%d nonzero=%u crc=0x%08x)\n",
                g_max_frames, w, h, nonzero, crc);
        fflush(stderr);
        tfe_hal_shutdown();
        exit(0);
    }
}

static void present_16bit(const uint16_t *pixels, int w, int h, int pitch_bytes, int is_555)
{
    int x, y;
    size_t need;
    uint32_t nonzero = 0;
    uint32_t crc = 0x811c9dc5u;

    if (!pixels || w <= 0 || h <= 0) return;
    if (pitch_bytes <= 0) pitch_bytes = w * 2;
    need = (size_t)w * (size_t)h;
    if (need > g_argb_cap) {
        free(g_argb);
        g_argb = (uint32_t *)malloc(need * sizeof(uint32_t));
        g_argb_cap = g_argb ? need : 0;
    }
    if (!g_argb) return;

    for (y = 0; y < h; y++) {
        const uint16_t *row = (const uint16_t *)((const uint8_t *)pixels + (size_t)y * (size_t)pitch_bytes);
        uint32_t *dst = g_argb + (size_t)y * (size_t)w;
        for (x = 0; x < w; x++) {
            uint16_t p = row[x];
            uint32_t r, g, b;
            if (is_555) {
                r = ((p >> 10) & 0x1Fu) * 255u / 31u;
                g = ((p >> 5) & 0x1Fu) * 255u / 31u;
                b = (p & 0x1Fu) * 255u / 31u;
            } else {
                r = ((p >> 11) & 0x1Fu) * 255u / 31u;
                g = ((p >> 5) & 0x3Fu) * 255u / 63u;
                b = (p & 0x1Fu) * 255u / 31u;
            }
            dst[x] = 0xFF000000u | (r << 16) | (g << 8) | b;
            if (p != 0) nonzero++;
            crc ^= p;
            crc *= 0x01000193u;
        }
    }
    g_last_w = w;
    g_last_h = h;
    g_last_crc = crc;

    if (g_ren) {
        if (w != g_tex_w || h != g_tex_h) {
            tfe_hal_init_video(w, h, g_headless);
        }
        if (g_tex) {
            SDL_Rect dst_rect;
            int ow = 0, oh = 0;
            int dw = w * g_scale;
            int dh = h * g_scale;

            SDL_UpdateTexture(g_tex, NULL, g_argb, w * 4);
            SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
            SDL_RenderClear(g_ren);

            /* Render at exact integer scale (1x by default), centered if WM forces a larger window. */
            if (SDL_GetRendererOutputSize(g_ren, &ow, &oh) == 0 && ow > 0 && oh > 0) {
                if (ow >= dw && oh >= dh) {
                    dst_rect.x = (ow - dw) / 2;
                    dst_rect.y = (oh - dh) / 2;
                    dst_rect.w = dw;
                    dst_rect.h = dh;
                    SDL_RenderCopy(g_ren, g_tex, NULL, &dst_rect);
                } else {
                    SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
                }
            } else {
                SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
            }
            SDL_RenderPresent(g_ren);
        }
    }

    if (!g_headless && g_sdl_ready && !g_smooth_mode) {
        uint32_t now = SDL_GetTicks();
        if (g_last_present_ms != 0) {
            uint32_t elapsed = now - g_last_present_ms;
            if (elapsed < 16u) SDL_Delay(16u - elapsed);
        }
        g_last_present_ms = SDL_GetTicks();
    }

    finish_present(w, h, nonzero, crc);
}

void tfe_hal_present_rgb565(const uint16_t *pixels, int w, int h, int pitch_bytes)
{
    present_16bit(pixels, w, h, pitch_bytes, 0);
}

void tfe_hal_present_rgb555(const uint16_t *pixels, int w, int h, int pitch_bytes)
{
    present_16bit(pixels, w, h, pitch_bytes, 1);
}

void tfe_hal_present_argb8888(const uint32_t *argb, int w, int h)
{
    size_t need, i;
    uint32_t nonzero = 0;
    uint32_t crc = 0x811c9dc5u;

    if (!argb || w <= 0 || h <= 0) return;
    need = (size_t)w * (size_t)h;
    if (need > g_argb_cap) {
        free(g_argb);
        g_argb = (uint32_t *)malloc(need * sizeof(uint32_t));
        g_argb_cap = g_argb ? need : 0;
    }
    if (!g_argb) return;

    for (i = 0; i < need; i++) {
        uint32_t px = argb[i] | 0xFF000000u;
        g_argb[i] = px;
        if ((px & 0x00FFFFFFu) != 0) nonzero++;
        crc ^= px;
        crc *= 0x01000193u;
    }
    g_last_w = w;
    g_last_h = h;
    g_last_crc = crc;

    if (g_ren) {
        if (w != g_tex_w || h != g_tex_h) {
            if (g_win && tfe_hal_aspect_is_wide() && w * g_scale <= g_win_w && h * g_scale <= g_win_h) {
                /* Keep widescreen window steady while pillar/letterboxing narrower FMV frames. */
                if (g_tex) SDL_DestroyTexture(g_tex);
                g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888,
                                          SDL_TEXTUREACCESS_STREAMING, w, h);
                g_tex_w = w;
                g_tex_h = h;
            } else {
                tfe_hal_init_video(w, h, g_headless);
            }
        }
        if (g_tex) {
            SDL_Rect dst_rect;
            int ow = 0, oh = 0;
            int dw = w * g_scale;
            int dh = h * g_scale;

            SDL_UpdateTexture(g_tex, NULL, g_argb, w * 4);
            SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
            SDL_RenderClear(g_ren);
            if (SDL_GetRendererOutputSize(g_ren, &ow, &oh) == 0 && ow > 0 && oh > 0) {
                if (ow >= dw && oh >= dh) {
                    dst_rect.x = (ow - dw) / 2;
                    dst_rect.y = (oh - dh) / 2;
                    dst_rect.w = dw;
                    dst_rect.h = dh;
                    SDL_RenderCopy(g_ren, g_tex, NULL, &dst_rect);
                } else {
                    SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
                }
            } else {
                SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
            }
            SDL_RenderPresent(g_ren);
        }
    }
    finish_present(w, h, nonzero, crc);
}

uint32_t tfe_hal_smoke_crc(void)
{
    SDL_version v;
    uint32_t h = 0x811c9dc5u;
    uint8_t bytes[4];
    int i;
    SDL_GetVersion(&v);
    bytes[0] = v.major;
    bytes[1] = v.minor;
    bytes[2] = v.patch;
    bytes[3] = (uint8_t)sizeof(void *);
    for (i = 0; i < 4; i++) {
        h ^= bytes[i];
        h *= 0x01000193u;
    }
    return h;
}

uint32_t tfe_hal_ticks_ms(void)
{
    return g_sdl_ready ? SDL_GetTicks() : 0u;
}

void tfe_hal_sleep_ms(uint32_t ms)
{
    if (!g_sdl_ready) return;
    if (tfe_video_is_playing()) {
        /* Slice long waits (like t_46d330's Sleep(100)) so 25fps FMV frames & ESC/SPACE skip stay responsive. */
        uint32_t rem = g_headless ? (ms > 10 ? 10 : ms) : ms;
        while (rem > 0 && tfe_video_is_playing()) {
            uint32_t step = rem > 10 ? 10 : rem;
            tfe_hal_pump_events();
            if (!tfe_video_is_playing()) break;
            if ((tfe_hal_get_vk_state()[0x1B] & 0x80u) || (tfe_hal_get_vk_state()[0x20] & 0x80u))
                break;
            SDL_Delay(step);
            rem -= step;
        }
        return;
    }
    if (g_headless && ms > 20) ms = 1; /* keep headless boot snappy */
    SDL_Delay(ms);
}
