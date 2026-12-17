#ifndef TFE_HAL_H
#define TFE_HAL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize extracted PC.EXE .data segment, patch relocations, run .CRT$XCU ctors. */
void tfe_data_init_all(void);
void tfe_reloc_init(void);
void tfe_run_static_ctors(void);

/* Path & runtime configuration (game_dir is strictly read-only; writes go to run_cwd). */
void tfe_set_paths(const char *game_dir, const char *run_cwd);
void tfe_set_boot_limits(int max_frames, const char *dump_ppm_path, int verbose_log);
int tfe_should_quit(void);
int tfe_get_frame_count(void);

/* Minimal HAL lifecycle & presentation. */
void tfe_hal_set_scale(int scale);
int  tfe_hal_set_aspect(int num, int den);
int  tfe_hal_aspect_is_wide(void);
int  tfe_hal_aspect_width(int height);
int  tfe_hal_aspect_pad_x(int width, int height);
void tfe_hal_set_smooth(int enabled);
int  tfe_hal_get_refresh_hz(void);
int  tfe_hal_has_vsync(void);
uint64_t tfe_hal_ticks_us(void);
void tfe_hal_wait_refresh(void);
void tfe_hal_input_set_latch(int enabled);
void tfe_hal_input_flush_latch(void);
int tfe_hal_init_headless(void);
int tfe_hal_init_video(int width, int height, int headless);
void tfe_hal_shutdown(void);
void tfe_hal_pump_events(void);
void tfe_hal_present_rgb565(const uint16_t *pixels, int width, int height, int pitch_bytes);
void tfe_hal_present_rgb555(const uint16_t *pixels, int width, int height, int pitch_bytes);
void tfe_hal_present_argb8888(const uint32_t *argb, int width, int height);
uint32_t tfe_hal_smoke_crc(void);
uint32_t tfe_hal_ticks_ms(void);
void tfe_hal_sleep_ms(uint32_t ms);
int tfe_hal_get_last_frame(const uint32_t **out_argb, int *out_w, int *out_h, uint32_t *out_crc);
void tfe_hal_get_window_size(int *out_w, int *out_h);
int tfe_hal_is_headless(void);

/* Keyboard state, WndProc messaging, and Win32 timers (hal_sdl2.c). */
const uint8_t *tfe_hal_get_dik_state(void);
const uint8_t *tfe_hal_get_vk_state(void);
void tfe_hal_add_auto_enter(int frame);
void tfe_hal_set_wndproc(void *wndproc, void *hwnd);
void tfe_hal_post_wndproc(unsigned msg, unsigned wparam, long lparam);
void tfe_hal_set_timer(unsigned id, unsigned interval_ms, void *proc, void *hwnd);
void tfe_hal_kill_timer(unsigned id);

/* Audio renderer: SDL2 44.1kHz stereo mixer + DirectSound + Redbook CD + FMV (hal_audio.c). */
int tfe_audio_init(int headless);
void tfe_audio_shutdown(void);
void tfe_audio_set_game_dir(const char *game_dir);

typedef struct TfeDsVoice TfeDsVoice;
TfeDsVoice *tfe_audio_ds_create(uint32_t size, uint32_t rate, uint16_t channels, uint16_t bits);
TfeDsVoice *tfe_audio_ds_duplicate(TfeDsVoice *orig);
void tfe_audio_ds_destroy(TfeDsVoice *v);
uint8_t *tfe_audio_ds_get_buf(TfeDsVoice *v, uint32_t *out_size);
void tfe_audio_ds_set_format(TfeDsVoice *v, uint32_t rate, uint16_t channels, uint16_t bits);
void tfe_audio_ds_play(TfeDsVoice *v, int looping);
void tfe_audio_ds_stop(TfeDsVoice *v);
void tfe_audio_ds_set_pos(TfeDsVoice *v, uint32_t byte_pos);
uint32_t tfe_audio_ds_get_pos(TfeDsVoice *v);
uint32_t tfe_audio_ds_get_status(TfeDsVoice *v);
void tfe_audio_ds_set_volume(TfeDsVoice *v, int32_t vol_db100);
void tfe_audio_ds_set_pan(TfeDsVoice *v, int32_t pan_db100);
void tfe_audio_ds_set_freq(TfeDsVoice *v, uint32_t freq_hz);
void tfe_audio_ds_lock(void);
void tfe_audio_ds_unlock(void);

int tfe_audio_cd_open(void);
void tfe_audio_cd_close(void);
int tfe_audio_cd_track_length_ms(int track);
int tfe_audio_cd_track_pos_ms(int track);
int tfe_audio_cd_play_range_ms(long from_ms, long to_ms);
void tfe_audio_cd_pause(void);
void tfe_audio_cd_stop(void);
void tfe_audio_cd_set_volume(uint16_t left, uint16_t right);

void tfe_audio_fmv_clear(void);
size_t tfe_audio_fmv_push(const int16_t *samples, size_t stereo_frames);
size_t tfe_audio_fmv_queued_frames(void);
uint64_t tfe_audio_fmv_played_frames(void);
void tfe_audio_get_stats(uint64_t *mixed_frames, uint32_t *active_voices, int *cd_playing);
void tfe_audio_mix_silent(int stereo_frames);

/* FMV AVI video renderer (hal_video.c + m32/tools/tfe_avi_stream.py). */
void tfe_video_set_fmv_enabled(int enabled);
int tfe_video_is_fmv_enabled(void);
int tfe_video_is_playing(void);
int tfe_video_mci_command(const char *cmd, char *ret, size_t ret_sz);
void tfe_video_tick(void);
void tfe_video_shutdown(void);

/* Resolve read-only game asset path (win32_shim.c). */
int tfe_resolve_ro_path(const char *win_path, char *out, size_t out_sz);

/* Debug mode, event ring buffer, and crash/core diagnostics (m32/compat/tfe_debug.c). */
void tfe_debug_init(int enable_debug, const char *crash_dir,
                    const char *cmdline, const char *game_dir, const char *run_cwd);
void tfe_debug_log(const char *tag, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void tfe_debug_note_stub(uint32_t va, const char *kind, const char *name, void *caller_ra);
void tfe_debug_set_mode_info(int w, int h, int bpp);
int tfe_debug_is_enabled(void);
const char *tfe_debug_get_crash_dir(void);

/* Testing cheat flags (m32/compat/tfe_cheats.c). */
#define TFE_CHEAT_INVINCIBLE    (1u << 0) /* Infinite health & shield */
#define TFE_CHEAT_STAGE_SELECT  (1u << 1) /* Unlock native Stage Select / Cheat Menu (JOEL) */
#define TFE_CHEAT_WEAPONS       (1u << 2) /* All weapons unlocked + full reserve ammo */
#define TFE_CHEAT_ITEMS         (1u << 3) /* All objects / items (native FANETTE set) */
#define TFE_CHEAT_UNLIM_AMMO    (1u << 4) /* Unlimited ammo, magazines & lives (native DAVID) */
#define TFE_CHEAT_ALL           (TFE_CHEAT_INVINCIBLE | TFE_CHEAT_STAGE_SELECT | \
                                 TFE_CHEAT_WEAPONS | TFE_CHEAT_ITEMS | TFE_CHEAT_UNLIM_AMMO)

void tfe_cheats_enable(uint32_t mask);
uint32_t tfe_cheats_get_mask(void);
void tfe_cheats_set_start_stage(int stage_zero_based);
int tfe_cheats_get_start_stage(void);
void tfe_cheats_on_stage_enter(void);
void tfe_cheats_on_gameplay_tick(void);

/* Opt-in PS1 VAGp audio restoration for retail PC-missing WAVs (m32/compat/tfe_ps1_audio.c). */
void tfe_ps1_audio_set_enabled(int enabled);
int  tfe_ps1_audio_is_enabled(void);
void tfe_ps1_audio_on_missing(void *entry_ptr, const void *vag_hdr);
void tfe_ps1_audio_reload_slot(int slot_idx, void *entry_ptr);
void tfe_ps1_audio_clear_cache(void);

/* Opt-in monitor-synced 3D interpolation mod (--smooth, m32/compat/tfe_smooth.c). */
void tfe_smooth_set_enabled(int enabled);
void tfe_smooth_set_trace(int enabled);
int  tfe_smooth_is_enabled(void);
int  tfe_smooth_in_gameplay(void);
int  tfe_smooth_is_replaying(void);
void tfe_smooth_reset(void);
void tfe_smooth_begin_capture(void *panel_base);
void tfe_smooth_end_capture(void);
void tfe_smooth_record_camera_after(void);
void tfe_smooth_world_begin(void);
void tfe_smooth_world_end(int world_ok);
void tfe_smooth_reemit_push(void);
void tfe_smooth_reemit_pop(void);
void tfe_smooth_run_subframes(void *panel_base);
void tfe_smooth_run_subframes_ex(void *panel_base, uint32_t ot_tail_off);
void tfe_smooth_shutdown(void);

/* Opt-in perspective-correct software rasterizer mod (--no-jiggly, m32/semantic/s_sw_rast.c). */
void tfe_no_jiggly_set_enabled(int enabled);
int  tfe_no_jiggly_is_enabled(void);

/* Abort/log helper invoked by auto-generated unimplemented-stub trampolines. */
void tfe_stub_hit(uint32_t va, const char *kind, const char *name) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif /* TFE_HAL_H */
