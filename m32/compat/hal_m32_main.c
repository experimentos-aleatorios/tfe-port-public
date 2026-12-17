/*
 * m32/compat/hal_m32_main.c -- Native Linux ILP32 entrypoint for tfe-port.
 */
#include "tfe_hal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern uint8_t tfe_data_seg[];
extern uint8_t tfe_rdata_seg[];

extern void __attribute__((fastcall)) t_43b080(void);
extern int16_t g_00a371da;
extern int16_t g_00a371dc;
extern uint32_t g_004c6498;
extern int32_t g_004c649c;
extern int32_t g_004c64a0;

/* Upstream WinMain (src/g27/t_45d0e0.c) */
extern int __attribute__((stdcall)) t_45d0e0(void *hInstance, int hPrevInstance, char *cmdLine, int nCmdShow);

static int run_smoke(void)
{
    uint32_t crc;
    int ok_globals;

    if (sizeof(void *) != 4) {
        fprintf(stderr, "SMOKE FAIL: expected ILP32 (sizeof(void*) == %u)\n", (unsigned)sizeof(void *));
        return 1;
    }

    tfe_data_init_all();
    tfe_reloc_init();
    tfe_run_static_ctors();

    g_00a371da = 0;
    g_00a371dc = 0;
    g_004c6498 = 0x12345678u;
    g_004c649c = -7;
    g_004c64a0 = 99;
    t_43b080();
    ok_globals = (g_00a371da == 1 && g_00a371dc == 1 &&
                  g_004c6498 == 0 && g_004c649c == 0 && g_004c64a0 == 0);
    if (!ok_globals) {
        fprintf(stderr, "SMOKE FAIL: t_43b080 globals mismatch\n");
        return 1;
    }

    if (tfe_hal_init_headless() != 0) return 1;
    crc = tfe_hal_smoke_crc();
    tfe_hal_shutdown();

    printf("SMOKE PASS: ilp32=1 ctors=13 sdl_crc=0x%08x t_43b080=ok data0=0x%02x rdata0=0x%02x\n",
           crc, (unsigned)tfe_data_seg[0], (unsigned)tfe_rdata_seg[0]);
    return 0;
}

static __attribute__((noinline)) void trigger_test_crash(void)
{
    volatile uintptr_t bad_addr = 0x00000014u;
    volatile uint32_t *bad = (volatile uint32_t *)bad_addr;
    tfe_debug_log("TEST", "triggering intentional SIGSEGV for crash/core verification");
    *bad = 0xDEADBEEFu;
}

int main(int argc, char **argv)
{
    int i;
    int do_boot = 0;
    int headless = 1;
    int fmv_mode = -1; /* -1 = auto (on when windowed, off when headless), 0 = off, 1 = on */
    int debug_mode = 0;
    int test_crash = 0;
    int scale = 1;
    int aspect_num = 4;
    int aspect_den = 3;
    int max_frames = 0;
    int verbose = 0;
    int ps1_audio = 0;
    int smooth = 0;
    int no_jiggly = 0;
    int keep_log = 0;
    uint32_t cheat_mask = 0;
    int start_stage = -1;
    const char *game_dir = "../tfe-decomp-2/game";
    const char *run_cwd = "m32/build/run_cwd";
    const char *dump_ppm = NULL;
    const char *crash_dir = NULL;
    char cmdline[512] = "-PC";

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--smoke") == 0) return run_smoke();
        if (strcmp(argv[i], "--boot") == 0 || strcmp(argv[i], "--play") == 0) {
            do_boot = 1;
            if (strcmp(argv[i], "--play") == 0) headless = 0;
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        } else if (strcmp(argv[i], "--windowed") == 0) {
            headless = 0;
        } else if (strcmp(argv[i], "--play-fmv") == 0) {
            fmv_mode = 1;
        } else if (strcmp(argv[i], "--no-fmv") == 0) {
            fmv_mode = 0;
        } else if (strcmp(argv[i], "--ps1-audio") == 0) {
            ps1_audio = 1;
        } else if (strcmp(argv[i], "--smooth") == 0) {
            smooth = 1;
        } else if (strcmp(argv[i], "--no-jiggly") == 0) {
            no_jiggly = 1;
        } else if (strcmp(argv[i], "--keep-log") == 0) {
            keep_log = 1;
        } else if (strcmp(argv[i], "--debug") == 0) {
            debug_mode = 1;
        } else if (strcmp(argv[i], "--test-crash") == 0) {
            test_crash = 1;
            debug_mode = 1;
            do_boot = 1;
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            scale = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--aspect") == 0) {
            int an = 0, ad = 0;
            char extra = '\0';
            if (i + 1 >= argc ||
                sscanf(argv[i + 1], "%d:%d%c", &an, &ad, &extra) != 2 ||
                tfe_hal_set_aspect(an, ad) != 0) {
                fprintf(stderr, "ERROR: invalid --aspect value '%s' (expected 4:3 or 16:9)\n",
                        (i + 1 < argc) ? argv[i + 1] : "");
                return 2;
            }
            aspect_num = an;
            aspect_den = ad;
            i++;
        } else if (strcmp(argv[i], "--crash-dir") == 0 && i + 1 < argc) {
            crash_dir = argv[++i];
        } else if (strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "--game-dir") == 0 && i + 1 < argc) {
            game_dir = argv[++i];
        } else if (strcmp(argv[i], "--run-cwd") == 0 && i + 1 < argc) {
            run_cwd = argv[++i];
        } else if (strcmp(argv[i], "--max-frames") == 0 && i + 1 < argc) {
            max_frames = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 1 < argc) {
            dump_ppm = argv[++i];
        } else if (strcmp(argv[i], "--auto-enter") == 0 && i + 1 < argc) {
            tfe_hal_add_auto_enter(atoi(argv[++i]));
        } else if (strcmp(argv[i], "--cheats") == 0) {
            cheat_mask |= TFE_CHEAT_ALL;
        } else if (strcmp(argv[i], "--invincible") == 0) {
            cheat_mask |= TFE_CHEAT_INVINCIBLE;
        } else if (strcmp(argv[i], "--stage-select") == 0) {
            cheat_mask |= TFE_CHEAT_STAGE_SELECT;
        } else if (strcmp(argv[i], "--weapons") == 0) {
            cheat_mask |= (TFE_CHEAT_WEAPONS | TFE_CHEAT_UNLIM_AMMO);
        } else if (strcmp(argv[i], "--items") == 0) {
            cheat_mask |= TFE_CHEAT_ITEMS;
        } else if (strcmp(argv[i], "--stage") == 0 && i + 1 < argc) {
            int st = atoi(argv[++i]);
            if (st < 1 || st > 16) {
                fprintf(stderr, "ERROR: invalid --stage value '%d' (expected 1..16)\n", st);
                return 2;
            }
            start_stage = st - 1;
            cheat_mask |= TFE_CHEAT_STAGE_SELECT;
        } else if (strcmp(argv[i], "--cmdline") == 0 && i + 1 < argc) {
            strncpy(cmdline, argv[++i], sizeof(cmdline) - 1);
            cmdline[sizeof(cmdline) - 1] = '\0';
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("tfe (m32-ilp32)\n"
                   "Usage: %s --smoke | --play | --boot [options]\n"
                   "  --play               Launch windowed game (1x native resolution by default)\n"
                   "  --boot               Boot game (headless by default; add --windowed for window)\n"
                   "  --windowed           Run with SDL2 window\n"
                   "  --headless           Run with SDL2 dummy video driver\n"
                   "  --scale <1..6>       Integer window scale factor (default: 1 = 1x)\n"
                   "  --aspect <4:3|16:9>  Aspect ratio (default: 4:3 = 320x240; 16:9 = 428x240\n"
                   "                       Hor+ 3D expansion with centered 4:3 menus, HUD & FMVs)\n"
                   "  --play-fmv           Enable FMV AVI video/audio playback (default in --play)\n"
                   "  --no-fmv             Skip FMV AVI cutscenes (default in --headless)\n"
                   "  --ps1-audio          Mod: restore PC-missing SFX from embedded PS1 VAGp banks\n"
                   "  --smooth             Mod: interpolate 3D frames to monitor refresh rate\n"
                   "                       (keeps authentic 23.8 Hz / 42 ms gameplay simulation)\n"
                   "  --no-jiggly          Mod: perspective-correct textures (fixes PS1-style affine warping)\n"
                   "  --debug              Enable core dumps, event ring buffer, and crash bundle\n"
                   "  --keep-log           Emit compact --smooth anomaly diagnostics (with run_debug.py,\n"
                   "                       also keeps console.log on clean exit)\n"
                   "  --crash-dir <dir>    Directory for crash report, last_frame.ppm, maps.txt\n"
                   "  --cheats             Testing mode: infinite health/shield, stage select menu,\n"
                   "                       all items, all weapons, unlimited ammo & lives\n"
                   "  --invincible         Testing mode: infinite health & energy shield\n"
                   "  --stage-select       Testing mode: unlock native Stage Select / Cheat Menu\n"
                   "  --stage <1..16>      Testing mode: pre-select starting stage 1..16 in Cheat Menu\n"
                   "  --weapons            Testing mode: start with all weapons & unlimited ammo\n"
                   "  --items              Testing mode: start with all items/objects\n"
                   "  --verbose            Log every rendered frame\n"
                   "  --max-frames <N>     Stop cleanly after N frames\n"
                   "  --dump-frame <path>  Write rendered frame PPM\n"
                   "  --auto-enter <N>     Inject Enter key at frame N (repeatable)\n"
                   "  --game-dir <dir>     Read-only PC.EXE game directory\n"
                   "  --run-cwd <dir>      Writable runtime directory\n"
                   "  --cmdline <str>      Windows command line passed to WinMain (default: -PC)\n",
                   argv[0]);
            return 0;
        }
    }

    if (!do_boot) {
        fprintf(stderr, "tfe: specify --smoke, --play, or --boot (see --help)\n");
        return 2;
    }

    tfe_set_paths(game_dir, run_cwd);
    tfe_set_boot_limits(max_frames, dump_ppm, verbose);
    tfe_hal_set_scale(scale);
    tfe_hal_set_aspect(aspect_num, aspect_den);
    if (smooth && !headless) {
        tfe_hal_set_smooth(1);
        tfe_smooth_set_enabled(1);
        if (keep_log) {
            tfe_smooth_set_trace(1);
        }
    }
    tfe_video_set_fmv_enabled((fmv_mode >= 0) ? fmv_mode : (!headless));
    if (ps1_audio) {
        tfe_ps1_audio_set_enabled(1);
    }
    if (no_jiggly) {
        tfe_no_jiggly_set_enabled(1);
    }
    tfe_debug_init(debug_mode, crash_dir, cmdline, game_dir, run_cwd);
    if (tfe_hal_aspect_is_wide()) {
        int aw = tfe_hal_aspect_width(240);
        int px = tfe_hal_aspect_pad_x(aw, 240);
        fprintf(stderr, "TFE_ASPECT: enabled (%d:%d, fb=%dx240, pad_x=%d)\n",
                aspect_num, aspect_den, aw, px);
        tfe_debug_log("ASPECT", "%d:%d fb=%dx240 pad_x=%d", aspect_num, aspect_den, aw, px);
    }
    if (ps1_audio) {
        fprintf(stderr, "TFE_PS1_AUDIO: enabled (decoding retail PC-missing SFX from embedded VAGp banks)\n");
        tfe_debug_log("PS1_AUDIO", "enabled");
    }
    if (no_jiggly) {
        fprintf(stderr, "TFE_NO_JIGGLY: enabled (perspective-correct software rasterizer, detail=High)\n");
        tfe_debug_log("NO_JIGGLY", "enabled");
    }
    if (smooth) {
        if (headless) {
            fprintf(stderr, "TFE_SMOOTH: ignored in --headless mode\n");
        } else {
            fprintf(stderr, "TFE_SMOOTH: enabled (fixed 42ms sim tick, interpolating 3D frames to monitor refresh%s)\n",
                    keep_log ? ", diag trace on" : "");
            tfe_debug_log("SMOOTH", "enabled trace=%d", keep_log);
        }
    }
    if (cheat_mask != 0) {
        tfe_cheats_enable(cheat_mask);
        if (start_stage >= 0)
            tfe_cheats_set_start_stage(start_stage);
        fprintf(stderr,
                "TFE_CHEATS: testing mode active (mask=0x%02x:%s%s%s%s%s",
                cheat_mask,
                (cheat_mask & TFE_CHEAT_INVINCIBLE)   ? " invincible"   : "",
                (cheat_mask & TFE_CHEAT_STAGE_SELECT) ? " stage-select" : "",
                (cheat_mask & TFE_CHEAT_WEAPONS)      ? " all-weapons"  : "",
                (cheat_mask & TFE_CHEAT_ITEMS)        ? " all-items"    : "",
                (cheat_mask & TFE_CHEAT_UNLIM_AMMO)   ? " unlim-ammo"   : "");
        if (start_stage >= 0)
            fprintf(stderr, " start-stage=%d", start_stage + 1);
        fprintf(stderr, ")\n");
        tfe_debug_log("CHEAT", "testing mode enabled mask=0x%02x start_stage=%d",
                      cheat_mask, start_stage + 1);
    }

    /* Start at 320x240 (or aspect-widened 428x240); resizes automatically on resolution change. */
    if (tfe_hal_init_video(tfe_hal_aspect_width(240), 240, headless) != 0) return 1;
    tfe_audio_init(headless);

    tfe_data_init_all();
    tfe_reloc_init();
    fprintf(stderr, "TFE_BOOT: running 13 .CRT$XCU static ctors...\n");
    tfe_run_static_ctors();

    if (test_crash) {
        uint16_t test_fb[320 * 240];
        memset(test_fb, 0x3A, sizeof(test_fb));
        tfe_hal_present_rgb565(test_fb, 320, 240, 320 * 2);
        trigger_test_crash();
    }

    fprintf(stderr, "TFE_BOOT: calling WinMain(t_45d0e0, cmdLine='%s')...\n", cmdline);
    i = t_45d0e0((void *)(uintptr_t)0x00400000u, 0, cmdline, 1);
    fprintf(stderr, "TFE_BOOT: WinMain returned %d (frames=%d)\n", i, tfe_get_frame_count());
    tfe_smooth_shutdown();
    tfe_ps1_audio_clear_cache();
    tfe_hal_shutdown();
    return 0;
}
