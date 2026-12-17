/*
 * src/hal/hal_audio.c -- Real-time SDL2 PCM audio renderer for tfe-port (m32-ilp32).
 *
 * Mixes three sources into a single 44100 Hz 16-bit stereo SDL2 audio output stream:
 *   1. DirectSound voices (8/16-bit mono/stereo PCM, linear resampling, volume/pan/freq/loop,
 *      independent DuplicateSoundBuffer voices sharing refcounted PCM buffers).
 *   2. Redbook CD Audio (streaming 44100 Hz 16-bit stereo WAV tracks from <game_dir>/music/trackNN.wav
 *      with auxSetVolume L/R scaling).
 *   3. FMV AVI audio stream (44100 Hz 16-bit stereo ring buffer fed by hal_video.c).
 */
#define _GNU_SOURCE
#include "tfe_hal.h"

#include <SDL.h>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIX_RATE       44100
#define MIX_CHANNELS   2
#define MIX_SAMPLES    1024
#define FMV_RING_FRAMES (44100 * 4) /* 4 seconds of stereo S16LE */
#define CD_MAX_TRACKS  32

/* ==================== Shared refcounted PCM sample block ==================== */
typedef struct PcmBlock {
    int ref;
    uint8_t *data;
    uint32_t size;
    uint32_t base_rate;
    uint16_t channels;
    uint16_t bits;
} PcmBlock;

struct TfeDsVoice {
    PcmBlock *pcm;
    uint32_t rate;       /* effective playback sample rate */
    double pos_frame;    /* current fractional source frame */
    int playing;
    int looping;
    float gain_l;
    float gain_r;
    int32_t vol_db100;
    int32_t pan_db100;
    struct TfeDsVoice *next;
    struct TfeDsVoice *prev;
};

/* ==================== CD Audio track table & stream ==================== */
typedef struct CdTrackInfo {
    int present;
    char path[768];
    uint32_t data_offset;
    uint32_t data_bytes;
    uint32_t rate;
    uint16_t channels;
    uint16_t bits;
    int length_ms;
    int start_ms;
} CdTrackInfo;

static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static SDL_AudioDeviceID g_dev = 0;
static int g_audio_inited = 0;
static int g_audio_headless = 1;
static char g_audio_game_dir[512] = "../tfe-decomp-2/game";

static TfeDsVoice *g_voices = NULL;
static uint64_t g_mixed_frames = 0;

/* CD audio state */
static int g_cd_open = 0;
static CdTrackInfo g_cd_tracks[CD_MAX_TRACKS];
static FILE *g_cd_fp = NULL;
static int g_cd_cur_track = 0;
static uint32_t g_cd_cur_off = 0;
static uint32_t g_cd_end_off = 0;
static int g_cd_playing = 0;
static int g_cd_paused = 0;
static float g_cd_vol_l = 1.0f;
static float g_cd_vol_r = 1.0f;

/* FMV audio ring buffer (44100 Hz stereo S16LE) */
static int16_t *g_fmv_ring = NULL;
static size_t g_fmv_rpos = 0;
static size_t g_fmv_wpos = 0;
static size_t g_fmv_count = 0;
static uint64_t g_fmv_played = 0;

static void update_voice_gains(TfeDsVoice *v)
{
    double vol_lin;
    double l = 1.0, r = 1.0;
    if (v->vol_db100 <= -10000) {
        vol_lin = 0.0;
    } else if (v->vol_db100 >= 0) {
        vol_lin = 1.0;
    } else {
        vol_lin = pow(10.0, (double)v->vol_db100 / 2000.0);
    }
    if (v->pan_db100 < 0) {
        int32_t p = v->pan_db100 < -10000 ? -10000 : v->pan_db100;
        r = (p <= -10000) ? 0.0 : pow(10.0, (double)p / 2000.0);
    } else if (v->pan_db100 > 0) {
        int32_t p = v->pan_db100 > 10000 ? 10000 : v->pan_db100;
        l = (p >= 10000) ? 0.0 : pow(10.0, (double)(-p) / 2000.0);
    }
    v->gain_l = (float)(vol_lin * l);
    v->gain_r = (float)(vol_lin * r);
}

static inline void read_pcm_frame(const PcmBlock *pcm, uint32_t idx, float *out_l, float *out_r)
{
    if (pcm->bits == 8) {
        if (pcm->channels == 1) {
            float s = ((float)pcm->data[idx] - 128.0f) * 256.0f;
            *out_l = s;
            *out_r = s;
        } else {
            const uint8_t *p = pcm->data + idx * 2u;
            *out_l = ((float)p[0] - 128.0f) * 256.0f;
            *out_r = ((float)p[1] - 128.0f) * 256.0f;
        }
    } else {
        const int16_t *p16 = (const int16_t *)pcm->data;
        if (pcm->channels == 1) {
            float s = (float)p16[idx];
            *out_l = s;
            *out_r = s;
        } else {
            *out_l = (float)p16[idx * 2u + 0u];
            *out_r = (float)p16[idx * 2u + 1u];
        }
    }
}

static void mix_frames_locked(int16_t *out, int nframes)
{
    int32_t accum_stack[MIX_SAMPLES * 2];
    int32_t *accum = (nframes <= MIX_SAMPLES) ? accum_stack : (int32_t *)calloc((size_t)nframes * 2u, sizeof(int32_t));
    TfeDsVoice *v;
    int i;

    if (!accum) {
        memset(out, 0, (size_t)nframes * 4u);
        return;
    }
    memset(accum, 0, (size_t)nframes * 2u * sizeof(int32_t));

    /* 1. Mix all active DirectSound voices */
    for (v = g_voices; v != NULL; v = v->next) {
        PcmBlock *pcm = v->pcm;
        uint32_t frame_bytes, total_frames;
        double step;
        if (!v->playing || !pcm || !pcm->data || pcm->size == 0) continue;
        frame_bytes = (uint32_t)(pcm->channels * (pcm->bits / 8u));
        if (frame_bytes == 0) continue;
        total_frames = pcm->size / frame_bytes;
        if (total_frames == 0) {
            v->playing = 0;
            continue;
        }
        step = (double)(v->rate ? v->rate : pcm->base_rate) / (double)MIX_RATE;
        if (step <= 0.0) step = 1.0;

        for (i = 0; i < nframes; i++) {
            uint32_t f0, f1;
            double frac;
            float l0, r0, l1, r1, l, r;

            if (v->pos_frame >= (double)total_frames) {
                if (v->looping) {
                    v->pos_frame = fmod(v->pos_frame, (double)total_frames);
                } else {
                    v->playing = 0;
                    v->pos_frame = 0.0;
                    break;
                }
            }
            f0 = (uint32_t)v->pos_frame;
            frac = v->pos_frame - (double)f0;
            f1 = f0 + 1u;
            if (f1 >= total_frames) f1 = v->looping ? 0u : (total_frames - 1u);

            read_pcm_frame(pcm, f0, &l0, &r0);
            read_pcm_frame(pcm, f1, &l1, &r1);
            l = l0 + (l1 - l0) * (float)frac;
            r = r0 + (r1 - r0) * (float)frac;

            accum[i * 2 + 0] += (int32_t)(l * v->gain_l);
            accum[i * 2 + 1] += (int32_t)(r * v->gain_r);
            v->pos_frame += step;
        }
    }

    /* 2. Mix active Redbook CD Audio stream (44100 Hz stereo S16LE) */
    if (g_cd_playing && !g_cd_paused && g_cd_fp) {
        int16_t cd_buf[MIX_SAMPLES * 2];
        int rem = nframes;
        int dst_off = 0;
        while (rem > 0 && g_cd_playing) {
            int chunk = rem > MIX_SAMPLES ? MIX_SAMPLES : rem;
            uint32_t avail_bytes = (g_cd_end_off > g_cd_cur_off) ? (g_cd_end_off - g_cd_cur_off) : 0u;
            uint32_t want_bytes = (uint32_t)chunk * 4u;
            size_t got;
            if (avail_bytes == 0u) {
                g_cd_playing = 0;
                break;
            }
            if (want_bytes > avail_bytes) want_bytes = avail_bytes;
            got = fread(cd_buf, 1, want_bytes, g_cd_fp);
            if (got < 4u) {
                g_cd_playing = 0;
                break;
            }
            g_cd_cur_off += (uint32_t)got;
            {
                int got_frames = (int)(got / 4u);
                for (i = 0; i < got_frames; i++) {
                    accum[(dst_off + i) * 2 + 0] += (int32_t)((float)cd_buf[i * 2 + 0] * g_cd_vol_l);
                    accum[(dst_off + i) * 2 + 1] += (int32_t)((float)cd_buf[i * 2 + 1] * g_cd_vol_r);
                }
                dst_off += got_frames;
                rem -= got_frames;
            }
        }
    }

    /* 3. Mix active FMV audio ring buffer (44100 Hz stereo S16LE) */
    if (g_fmv_ring && g_fmv_count > 0) {
        int take = ((size_t)nframes < g_fmv_count) ? nframes : (int)g_fmv_count;
        for (i = 0; i < take; i++) {
            accum[i * 2 + 0] += (int32_t)g_fmv_ring[g_fmv_rpos * 2 + 0];
            accum[i * 2 + 1] += (int32_t)g_fmv_ring[g_fmv_rpos * 2 + 1];
            g_fmv_rpos++;
            if (g_fmv_rpos >= FMV_RING_FRAMES) g_fmv_rpos = 0;
        }
        g_fmv_count -= (size_t)take;
        g_fmv_played += (uint64_t)take;
    }

    /* Clamp and write interleaved S16LE output */
    for (i = 0; i < nframes * 2; i++) {
        int32_t s = accum[i];
        if (s > 32767) s = 32767;
        else if (s < -32768) s = -32768;
        out[i] = (int16_t)s;
    }

    g_mixed_frames += (uint64_t)nframes;
    if (accum != accum_stack) free(accum);
}

static void sdl_audio_cb(void *userdata, Uint8 *stream, int len)
{
    int nframes = len / 4;
    (void)userdata;
    if (nframes <= 0) return;
    pthread_mutex_lock(&g_mu);
    mix_frames_locked((int16_t *)stream, nframes);
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_set_game_dir(const char *game_dir)
{
    if (game_dir && game_dir[0]) {
        strncpy(g_audio_game_dir, game_dir, sizeof(g_audio_game_dir) - 1);
        g_audio_game_dir[sizeof(g_audio_game_dir) - 1] = '\0';
    }
}

int tfe_audio_init(int headless)
{
    SDL_AudioSpec want, have;
    if (g_audio_inited) return 0;
    g_audio_headless = headless;

    if (!g_fmv_ring) {
        g_fmv_ring = (int16_t *)calloc(FMV_RING_FRAMES * 2u, sizeof(int16_t));
    }

    if (headless) {
        SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "TFE_AUDIO: SDL_InitSubSystem(AUDIO) failed: %s (continuing muted)\n",
                SDL_GetError());
        g_audio_inited = 1;
        return 0;
    }

    memset(&want, 0, sizeof(want));
    want.freq = MIX_RATE;
    want.format = AUDIO_S16LSB;
    want.channels = MIX_CHANNELS;
    want.samples = MIX_SAMPLES;
    want.callback = sdl_audio_cb;

    g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_dev == 0) {
        fprintf(stderr, "TFE_AUDIO: SDL_OpenAudioDevice failed: %s (continuing muted)\n",
                SDL_GetError());
        g_audio_inited = 1;
        return 0;
    }
    SDL_PauseAudioDevice(g_dev, 0);
    g_audio_inited = 1;
    fprintf(stderr, "TFE_AUDIO: opened %dHz %dch S16LE (buf=%u driver=%s)\n",
            have.freq, (int)have.channels, (unsigned)have.samples,
            SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
    tfe_debug_log("AUDIO", "opened %dHz %dch driver=%s",
                  have.freq, (int)have.channels,
                  SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
    return 0;
}

void tfe_audio_shutdown(void)
{
    if (g_dev != 0) {
        SDL_CloseAudioDevice(g_dev);
        g_dev = 0;
    }
    pthread_mutex_lock(&g_mu);
    if (g_cd_fp) {
        fclose(g_cd_fp);
        g_cd_fp = NULL;
    }
    g_cd_playing = 0;
    g_cd_open = 0;
    free(g_fmv_ring);
    g_fmv_ring = NULL;
    g_fmv_rpos = g_fmv_wpos = g_fmv_count = 0;
    pthread_mutex_unlock(&g_mu);
    if (g_audio_inited) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        g_audio_inited = 0;
    }
}

/* ==================== DirectSound Voice API ==================== */
void tfe_audio_ds_lock(void) { pthread_mutex_lock(&g_mu); }
void tfe_audio_ds_unlock(void) { pthread_mutex_unlock(&g_mu); }

static void link_voice_locked(TfeDsVoice *v)
{
    v->prev = NULL;
    v->next = g_voices;
    if (g_voices) g_voices->prev = v;
    g_voices = v;
}

static void unlink_voice_locked(TfeDsVoice *v)
{
    if (v->prev) v->prev->next = v->next;
    else if (g_voices == v) g_voices = v->next;
    if (v->next) v->next->prev = v->prev;
    v->prev = v->next = NULL;
}

TfeDsVoice *tfe_audio_ds_create(uint32_t size, uint32_t rate, uint16_t channels, uint16_t bits)
{
    PcmBlock *pcm;
    TfeDsVoice *v;

    if (size == 0) size = 65536u;
    if (rate == 0) rate = 22050u;
    if (channels != 1 && channels != 2) channels = 1;
    if (bits != 8 && bits != 16) bits = 16;

    pcm = (PcmBlock *)calloc(1, sizeof(PcmBlock));
    v = (TfeDsVoice *)calloc(1, sizeof(TfeDsVoice));
    if (!pcm || !v) {
        free(pcm);
        free(v);
        return NULL;
    }
    pcm->ref = 1;
    pcm->data = (uint8_t *)calloc(1, size);
    if (!pcm->data) {
        free(pcm);
        free(v);
        return NULL;
    }
    pcm->size = size;
    pcm->base_rate = rate;
    pcm->channels = channels;
    pcm->bits = bits;

    v->pcm = pcm;
    v->rate = rate;
    v->vol_db100 = 0;
    v->pan_db100 = 0;
    update_voice_gains(v);

    pthread_mutex_lock(&g_mu);
    link_voice_locked(v);
    pthread_mutex_unlock(&g_mu);
    return v;
}

TfeDsVoice *tfe_audio_ds_duplicate(TfeDsVoice *orig)
{
    TfeDsVoice *v;
    if (!orig) return NULL;
    v = (TfeDsVoice *)calloc(1, sizeof(TfeDsVoice));
    if (!v) return NULL;

    pthread_mutex_lock(&g_mu);
    v->pcm = orig->pcm;
    if (v->pcm) v->pcm->ref++;
    v->rate = orig->rate;
    v->vol_db100 = orig->vol_db100;
    v->pan_db100 = orig->pan_db100;
    update_voice_gains(v);
    link_voice_locked(v);
    pthread_mutex_unlock(&g_mu);
    return v;
}

void tfe_audio_ds_destroy(TfeDsVoice *v)
{
    PcmBlock *pcm_to_free = NULL;
    if (!v) return;
    pthread_mutex_lock(&g_mu);
    unlink_voice_locked(v);
    if (v->pcm && --v->pcm->ref <= 0) {
        pcm_to_free = v->pcm;
    }
    pthread_mutex_unlock(&g_mu);
    if (pcm_to_free) {
        free(pcm_to_free->data);
        free(pcm_to_free);
    }
    free(v);
}

uint8_t *tfe_audio_ds_get_buf(TfeDsVoice *v, uint32_t *out_size)
{
    if (!v || !v->pcm) {
        if (out_size) *out_size = 0;
        return NULL;
    }
    if (out_size) *out_size = v->pcm->size;
    return v->pcm->data;
}

void tfe_audio_ds_set_format(TfeDsVoice *v, uint32_t rate, uint16_t channels, uint16_t bits)
{
    if (!v || !v->pcm) return;
    pthread_mutex_lock(&g_mu);
    if (rate >= 100 && rate <= 192000) {
        v->pcm->base_rate = rate;
        v->rate = rate;
    }
    if (channels == 1 || channels == 2) v->pcm->channels = channels;
    if (bits == 8 || bits == 16) v->pcm->bits = bits;
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_ds_play(TfeDsVoice *v, int looping)
{
    if (!v) return;
    pthread_mutex_lock(&g_mu);
    v->looping = looping ? 1 : 0;
    v->playing = 1;
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_ds_stop(TfeDsVoice *v)
{
    if (!v) return;
    pthread_mutex_lock(&g_mu);
    v->playing = 0;
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_ds_set_pos(TfeDsVoice *v, uint32_t byte_pos)
{
    uint32_t fb;
    if (!v || !v->pcm) return;
    pthread_mutex_lock(&g_mu);
    fb = (uint32_t)(v->pcm->channels * (v->pcm->bits / 8u));
    if (fb > 0 && v->pcm->size > 0) {
        byte_pos %= v->pcm->size;
        v->pos_frame = (double)(byte_pos / fb);
    } else {
        v->pos_frame = 0.0;
    }
    pthread_mutex_unlock(&g_mu);
}

uint32_t tfe_audio_ds_get_pos(TfeDsVoice *v)
{
    uint32_t pos = 0;
    if (!v || !v->pcm) return 0;
    pthread_mutex_lock(&g_mu);
    {
        uint32_t fb = (uint32_t)(v->pcm->channels * (v->pcm->bits / 8u));
        pos = (uint32_t)v->pos_frame * fb;
        if (v->pcm->size > 0) pos %= v->pcm->size;
    }
    pthread_mutex_unlock(&g_mu);
    return pos;
}

uint32_t tfe_audio_ds_get_status(TfeDsVoice *v)
{
    uint32_t st = 0;
    if (!v) return 0;
    pthread_mutex_lock(&g_mu);
    if (v->playing) {
        st = 1u | (v->looping ? 4u : 0u);
    }
    pthread_mutex_unlock(&g_mu);
    return st;
}

void tfe_audio_ds_set_volume(TfeDsVoice *v, int32_t vol_db100)
{
    if (!v) return;
    pthread_mutex_lock(&g_mu);
    v->vol_db100 = vol_db100;
    update_voice_gains(v);
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_ds_set_pan(TfeDsVoice *v, int32_t pan_db100)
{
    if (!v) return;
    pthread_mutex_lock(&g_mu);
    v->pan_db100 = pan_db100;
    update_voice_gains(v);
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_ds_set_freq(TfeDsVoice *v, uint32_t freq_hz)
{
    if (!v || !v->pcm) return;
    pthread_mutex_lock(&g_mu);
    if (freq_hz == 0) v->rate = v->pcm->base_rate;
    else if (freq_hz >= 100 && freq_hz <= 192000) v->rate = freq_hz;
    pthread_mutex_unlock(&g_mu);
}

/* ==================== Redbook CD Audio (music/trackNN.wav) ==================== */
static int parse_wav_file(const char *path, CdTrackInfo *ti)
{
    FILE *fp = fopen(path, "rb");
    uint8_t hdr[12];
    uint32_t rate = 44100, data_off = 0, data_bytes = 0;
    uint16_t ch = 2, bits = 16;

    if (!fp) return 0;
    if (fread(hdr, 1, 12, fp) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
        fclose(fp);
        return 0;
    }
    while (1) {
        uint8_t chdr[8];
        uint32_t csz;
        if (fread(chdr, 1, 8, fp) != 8) break;
        csz = (uint32_t)chdr[4] | ((uint32_t)chdr[5] << 8) | ((uint32_t)chdr[6] << 16) | ((uint32_t)chdr[7] << 24);
        if (memcmp(chdr, "fmt ", 4) == 0 && csz >= 16) {
            uint8_t fmt[16];
            if (fread(fmt, 1, 16, fp) == 16) {
                ch = (uint16_t)(fmt[2] | (fmt[3] << 8));
                rate = (uint32_t)fmt[4] | ((uint32_t)fmt[5] << 8) | ((uint32_t)fmt[6] << 16) | ((uint32_t)fmt[7] << 24);
                bits = (uint16_t)(fmt[14] | (fmt[15] << 8));
            }
            if (csz > 16) fseek(fp, (long)(csz - 16), SEEK_CUR);
        } else if (memcmp(chdr, "data", 4) == 0) {
            data_off = (uint32_t)ftell(fp);
            data_bytes = csz;
            break;
        } else {
            fseek(fp, (long)((csz + 1u) & ~1u), SEEK_CUR);
        }
    }
    fclose(fp);
    if (data_bytes == 0 || rate == 0 || ch == 0 || bits == 0) return 0;

    memset(ti, 0, sizeof(*ti));
    ti->present = 1;
    snprintf(ti->path, sizeof(ti->path), "%s", path);
    ti->data_offset = data_off;
    ti->data_bytes = data_bytes;
    ti->rate = rate;
    ti->channels = ch;
    ti->bits = bits;
    ti->length_ms = (int)(((uint64_t)data_bytes * 1000ull) / ((uint64_t)rate * (uint64_t)ch * (uint64_t)(bits / 8u)));
    return 1;
}

int tfe_audio_cd_open(void)
{
    int t, found = 0;
    int cur_ms = 10000; /* Track 1 (data) virtual span: 0..10000 ms */

    pthread_mutex_lock(&g_mu);
    memset(g_cd_tracks, 0, sizeof(g_cd_tracks));
    for (t = 2; t < CD_MAX_TRACKS; t++) {
        char cand[768];
        int n = snprintf(cand, sizeof(cand), "%s/music/track%02d.wav", g_audio_game_dir, t);
        if (n > 0 && (size_t)n < sizeof(cand) && parse_wav_file(cand, &g_cd_tracks[t])) {
            g_cd_tracks[t].start_ms = cur_ms;
            cur_ms += g_cd_tracks[t].length_ms + 2000; /* 2s Redbook pregap */
            found++;
        }
    }
    g_cd_open = (found > 0);
    pthread_mutex_unlock(&g_mu);

    if (found > 0) {
        fprintf(stderr, "TFE_CD: opened virtual Redbook CD (%d tracks in %s/music)\n",
                found, g_audio_game_dir);
        tfe_debug_log("CD", "opened %d tracks", found);
    }
    return found > 0 ? 0 : -1;
}

void tfe_audio_cd_close(void)
{
    pthread_mutex_lock(&g_mu);
    if (g_cd_fp) {
        fclose(g_cd_fp);
        g_cd_fp = NULL;
    }
    g_cd_playing = 0;
    g_cd_paused = 0;
    g_cd_open = 0;
    pthread_mutex_unlock(&g_mu);
}

int tfe_audio_cd_track_length_ms(int track)
{
    if (!g_cd_open || track < 0 || track >= CD_MAX_TRACKS || !g_cd_tracks[track].present)
        return -1;
    return g_cd_tracks[track].length_ms;
}

int tfe_audio_cd_track_pos_ms(int track)
{
    if (!g_cd_open || track < 0 || track >= CD_MAX_TRACKS || !g_cd_tracks[track].present)
        return -1;
    return g_cd_tracks[track].start_ms;
}

int tfe_audio_cd_play_range_ms(long from_ms, long to_ms)
{
    int t, best = -1;
    FILE *fp;
    uint32_t start_off, end_off;

    if (!g_cd_open) return -1;
    for (t = 2; t < CD_MAX_TRACKS; t++) {
        if (!g_cd_tracks[t].present) continue;
        if (from_ms >= g_cd_tracks[t].start_ms &&
            from_ms < g_cd_tracks[t].start_ms + g_cd_tracks[t].length_ms) {
            best = t;
            break;
        }
    }
    if (best < 0) return -1;

    fp = fopen(g_cd_tracks[best].path, "rb");
    if (!fp) return -1;

    {
        uint64_t bps = (uint64_t)g_cd_tracks[best].rate * (uint64_t)g_cd_tracks[best].channels *
                       (uint64_t)(g_cd_tracks[best].bits / 8u);
        long rel_from = from_ms - g_cd_tracks[best].start_ms;
        long rel_to = (to_ms > from_ms) ? (to_ms - g_cd_tracks[best].start_ms) : g_cd_tracks[best].length_ms;
        if (rel_from < 0) rel_from = 0;
        if (rel_to > g_cd_tracks[best].length_ms) rel_to = g_cd_tracks[best].length_ms;
        start_off = (uint32_t)(((uint64_t)rel_from * bps) / 1000ull) & ~3u;
        end_off = (uint32_t)(((uint64_t)rel_to * bps) / 1000ull) & ~3u;
        if (end_off > g_cd_tracks[best].data_bytes) end_off = g_cd_tracks[best].data_bytes;
        fseek(fp, (long)(g_cd_tracks[best].data_offset + start_off), SEEK_SET);
    }

    pthread_mutex_lock(&g_mu);
    if (g_cd_fp) fclose(g_cd_fp);
    g_cd_fp = fp;
    g_cd_cur_track = best;
    g_cd_cur_off = start_off;
    g_cd_end_off = end_off;
    g_cd_playing = 1;
    g_cd_paused = 0;
    pthread_mutex_unlock(&g_mu);

    fprintf(stderr, "TFE_CD: playing track %d (%s, %d ms)\n",
            best, g_cd_tracks[best].path, g_cd_tracks[best].length_ms);
    tfe_debug_log("CD", "play track=%d from=%ld to=%ld", best, from_ms, to_ms);
    return 0;
}

void tfe_audio_cd_pause(void)
{
    pthread_mutex_lock(&g_mu);
    g_cd_paused = 1;
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_cd_stop(void)
{
    pthread_mutex_lock(&g_mu);
    g_cd_playing = 0;
    g_cd_paused = 0;
    if (g_cd_fp) {
        fclose(g_cd_fp);
        g_cd_fp = NULL;
    }
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_cd_set_volume(uint16_t left, uint16_t right)
{
    pthread_mutex_lock(&g_mu);
    g_cd_vol_l = (float)left / 65535.0f;
    g_cd_vol_r = (float)right / 65535.0f;
    pthread_mutex_unlock(&g_mu);
    tfe_debug_log("CD", "volume L=%u R=%u", (unsigned)left, (unsigned)right);
}

/* ==================== FMV Audio Ring Buffer ==================== */
void tfe_audio_fmv_clear(void)
{
    pthread_mutex_lock(&g_mu);
    g_fmv_rpos = 0;
    g_fmv_wpos = 0;
    g_fmv_count = 0;
    g_fmv_played = 0;
    pthread_mutex_unlock(&g_mu);
}

size_t tfe_audio_fmv_push(const int16_t *samples, size_t stereo_frames)
{
    size_t pushed = 0;
    if (!samples || stereo_frames == 0) return 0;
    pthread_mutex_lock(&g_mu);
    if (g_fmv_ring) {
        size_t space = FMV_RING_FRAMES - g_fmv_count;
        size_t take = stereo_frames < space ? stereo_frames : space;
        size_t i;
        for (i = 0; i < take; i++) {
            g_fmv_ring[g_fmv_wpos * 2 + 0] = samples[i * 2 + 0];
            g_fmv_ring[g_fmv_wpos * 2 + 1] = samples[i * 2 + 1];
            g_fmv_wpos++;
            if (g_fmv_wpos >= FMV_RING_FRAMES) g_fmv_wpos = 0;
        }
        g_fmv_count += take;
        pushed = take;
    }
    pthread_mutex_unlock(&g_mu);
    return pushed;
}

size_t tfe_audio_fmv_queued_frames(void)
{
    size_t c;
    pthread_mutex_lock(&g_mu);
    c = g_fmv_count;
    pthread_mutex_unlock(&g_mu);
    return c;
}

uint64_t tfe_audio_fmv_played_frames(void)
{
    uint64_t p;
    pthread_mutex_lock(&g_mu);
    p = g_fmv_played;
    pthread_mutex_unlock(&g_mu);
    return p;
}

void tfe_audio_get_stats(uint64_t *mixed_frames, uint32_t *active_voices, int *cd_playing)
{
    uint32_t act = 0;
    TfeDsVoice *v;
    pthread_mutex_lock(&g_mu);
    for (v = g_voices; v != NULL; v = v->next) {
        if (v->playing) act++;
    }
    if (mixed_frames) *mixed_frames = g_mixed_frames;
    if (active_voices) *active_voices = act;
    if (cd_playing) *cd_playing = g_cd_playing;
    pthread_mutex_unlock(&g_mu);
}

void tfe_audio_mix_silent(int stereo_frames)
{
    int16_t scratch[MIX_SAMPLES * 2];
    if (stereo_frames <= 0) return;
    pthread_mutex_lock(&g_mu);
    while (stereo_frames > 0) {
        int chunk = stereo_frames > MIX_SAMPLES ? MIX_SAMPLES : stereo_frames;
        mix_frames_locked(scratch, chunk);
        stereo_frames -= chunk;
    }
    pthread_mutex_unlock(&g_mu);
}
