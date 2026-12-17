/*
 * m32/compat/tfe_ps1_audio.c -- Opt-in PS1 VAGp audio restoration mod (--ps1-audio).
 *
 * Disabled by default (zero effect on vanilla retail PC.EXE behavior).
 *
 * Retail PC.EXE loads the PS1-format VAGp sound banks (MAP*.003 / MAP*.008) into RAM
 * via t_42eff0, then ignores the embedded ADPCM payload and asks t_457ae0 to open
 * ./WAV/<NAME>.WAV (falling back to Kalisto's internal dev drive G:/MUSIC/5EME/WAV/).
 * 28 of the 241 unique embedded VAGp clips (including RUBY8 "Welcome to Fhloston
 * Paradise!", WELCOME, ZORG1, _RAIN, _WIND3, OIZO, STATUE, CL_DOOR3, MANGA4..6, etc.)
 * were omitted from the retail PC CD-ROM and are therefore silently skipped.
 *
 * When --ps1-audio is enabled, whenever ./WAV/<NAME>.WAV is missing, we decode the
 * embedded PS1 SPU 4-bit ADPCM (VAGp) block already present in memory into 16-bit
 * mono PCM, upload it into a standard LIBSYS SoundObj via fn_45ec00 + fn_46b930, and
 * retain the decoded PCM in a per-slot RAM cache so post-FMV reloads (t_457d50)
 * restore it cleanly without touching disk or ../tfe-decomp-2/.
 */
#include "tfe_hal.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 0x00524928 - 0x005105b0 = 0x14378 = 300 * 0x114 + 8 */
#define TFE_PS1_AUDIO_MAX_SLOTS 300
#define TFE_PS1_AUDIO_MAX_ADPCM (4u * 1024u * 1024u)

typedef struct TfeSoundEntry {
    char     path0[0x80];  /* +0x000: "./WAV/<NAME>.WAV" */
    char     path1[0x80];  /* +0x080: "G:/MUSIC/5EME/WAV/\\VAG\\<NAME>.WAV" */
    void    *handle;       /* +0x100: SoundObj * (NULL when missing) */
    uint32_t pad104;       /* +0x104 */
    int32_t  is_loop;      /* +0x108: 1 if basename starts with '_' */
    int32_t  vol;          /* +0x10c */
    int32_t  pan;          /* +0x110 */
} TfeSoundEntry;

_Static_assert(sizeof(TfeSoundEntry) == 0x114, "TfeSoundEntry size");
_Static_assert(offsetof(TfeSoundEntry, handle) == 0x100, "TfeSoundEntry handle offset");
_Static_assert(offsetof(TfeSoundEntry, is_loop) == 0x108, "TfeSoundEntry is_loop offset");

/* Matches LIBSYS SoundObj (0x4c bytes) in t_46b290.c, t_46b360.c, t_46b930.c, t_47bf60.c. */
typedef struct TfeSoundObj {
    uint32_t sample_rate;     /* +0x00 */
    uint32_t data_bytes;      /* +0x04 */
    uint32_t pad_08;          /* +0x08 */
    uint32_t block_align;     /* +0x0c */
    uint32_t format_tag;      /* +0x10 (1 = PCM) */
    uint32_t channels;        /* +0x14 (1 = mono) */
    uint32_t pad_18;          /* +0x18 */
    uint32_t byte_rate;       /* +0x1c */
    uint32_t bits_per_sample; /* +0x20 (16) */
    void    *data_ptr;        /* +0x24: source PCM copied by fn_46b930, then cleared */
    void    *owned_raw;       /* +0x28: freed via fn_45ee00 by fn_46b930/t_46b360 (keep NULL) */
    uint32_t pad_2c;          /* +0x2c */
    uint32_t pad_30;          /* +0x30 */
    uint32_t orig_rate;       /* +0x34: snapshotted from sample_rate by t_46b290 */
    uint32_t field_38;        /* +0x38: cleared by t_46b290 */
    void    *ds_buf;          /* +0x3c: IDirectSoundBuffer * */
    uint32_t field_40;        /* +0x40 */
    int32_t  param;           /* +0x44: caller param (4) */
    uint32_t field_48;        /* +0x48 */
} TfeSoundObj;

_Static_assert(sizeof(TfeSoundObj) == 0x4c, "TfeSoundObj size");
_Static_assert(offsetof(TfeSoundObj, block_align) == 0x0c, "TfeSoundObj block_align offset");
_Static_assert(offsetof(TfeSoundObj, format_tag) == 0x10, "TfeSoundObj format_tag offset");
_Static_assert(offsetof(TfeSoundObj, channels) == 0x14, "TfeSoundObj channels offset");
_Static_assert(offsetof(TfeSoundObj, byte_rate) == 0x1c, "TfeSoundObj byte_rate offset");
_Static_assert(offsetof(TfeSoundObj, bits_per_sample) == 0x20, "TfeSoundObj bits offset");
_Static_assert(offsetof(TfeSoundObj, data_ptr) == 0x24, "TfeSoundObj data_ptr offset");
_Static_assert(offsetof(TfeSoundObj, owned_raw) == 0x28, "TfeSoundObj owned_raw offset");
_Static_assert(offsetof(TfeSoundObj, orig_rate) == 0x34, "TfeSoundObj orig_rate offset");
_Static_assert(offsetof(TfeSoundObj, ds_buf) == 0x3c, "TfeSoundObj ds_buf offset");
_Static_assert(offsetof(TfeSoundObj, param) == 0x44, "TfeSoundObj param offset");

extern TfeSoundEntry g_005105b0[];
extern int32_t       g_005349f4;
extern int32_t       g_004b6ae0;
extern int32_t       g_00a86734;
extern int32_t       g_00a89300;
extern const char    g_004b7eb4[];
extern const char    g_004b7ee8[];

extern int32_t      __attribute__((cdecl))    fn_45b2b0(int32_t a, const char *b, const char *c);
extern void        *__attribute__((fastcall)) fn_45ec00(uint32_t size);
extern void         __attribute__((fastcall)) fn_45ee00(void *p);
extern TfeSoundObj *__attribute__((fastcall)) fn_46b930(TfeSoundObj *self, int32_t param);

typedef struct TfeVagCacheSlot {
    int16_t *pcm;
    uint32_t frames;
    uint32_t sample_rate;
    char     name[17];
    char     path0[0x80];
} TfeVagCacheSlot;

static int             g_ps1_audio_enabled = 0;
static TfeVagCacheSlot g_vag_cache[TFE_PS1_AUDIO_MAX_SLOTS];

void tfe_ps1_audio_set_enabled(int enabled)
{
    g_ps1_audio_enabled = enabled ? 1 : 0;
}

int tfe_ps1_audio_is_enabled(void)
{
    return g_ps1_audio_enabled;
}

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static void free_cache_slot(int slot_idx)
{
    free(g_vag_cache[slot_idx].pcm);
    memset(&g_vag_cache[slot_idx], 0, sizeof(g_vag_cache[slot_idx]));
}

void tfe_ps1_audio_clear_cache(void)
{
    int i;
    for (i = 0; i < TFE_PS1_AUDIO_MAX_SLOTS; i++) {
        if (g_vag_cache[i].pcm != NULL) {
            free_cache_slot(i);
        }
    }
}

/* Decode standard PS1 SPU 4-bit ADPCM blocks (16 bytes -> 28 S16LE mono samples). */
static int16_t *decode_vag_adpcm(const uint8_t *adpcm, uint32_t adpcm_bytes,
                                 int is_loop, uint32_t *out_frames)
{
    static const int32_t k_f0[5] = { 0, 60, 115, 98, 122 };
    static const int32_t k_f1[5] = { 0, 0, -52, -55, -60 };
    uint32_t nblocks = adpcm_bytes / 16u;
    uint32_t cap_frames = nblocks * 28u;
    int16_t *pcm;
    int32_t s1 = 0;
    int32_t s2 = 0;
    uint32_t frames = 0;
    uint32_t loop_start = 0;
    int has_loop_start = 0;
    uint32_t bi;

    *out_frames = 0;
    if (nblocks == 0 || cap_frames / 28u != nblocks)
        return NULL;

    pcm = (int16_t *)malloc((size_t)cap_frames * sizeof(int16_t));
    if (!pcm)
        return NULL;

    for (bi = 0; bi < nblocks; bi++) {
        const uint8_t *blk = adpcm + (size_t)bi * 16u;
        uint8_t pf = blk[0];
        uint8_t flags = blk[1];
        int shift = (int)(pf & 0x0fu);
        int pred = (int)((pf >> 4) & 0x0fu);
        int j;

        if (shift > 12) shift = 9;
        if (pred > 4) pred = 0;
        if (flags == 7u) break; /* silent end-of-stream marker */

        if (flags == 6u && !has_loop_start) {
            loop_start = frames;
            has_loop_start = 1;
        }

        for (j = 0; j < 14; j++) {
            uint8_t byte = blk[2 + j];
            int nibs[2];
            int k;
            nibs[0] = (int)(byte & 0x0fu);
            nibs[1] = (int)((byte >> 4) & 0x0fu);
            for (k = 0; k < 2; k++) {
                int32_t snib = (nibs[k] >= 8) ? (nibs[k] - 16) : nibs[k];
                int32_t sample = ((snib * 4096) >> shift) +
                                 ((s1 * k_f0[pred] + s2 * k_f1[pred] + 32) >> 6);
                if (sample > 32767) sample = 32767;
                else if (sample < -32768) sample = -32768;
                s2 = s1;
                s1 = sample;
                pcm[frames++] = (int16_t)sample;
            }
        }

        if ((flags & 1u) != 0u) break; /* 1 = one-shot end, 3 = loop end */
    }

    /* Trim Sony VAG silent lead-in block before loop start (flags == 6) so loops stay seamless. */
    if (is_loop && has_loop_start && loop_start > 0 && loop_start < frames) {
        int all_zero = 1;
        uint32_t i;
        for (i = 0; i < loop_start; i++) {
            if (pcm[i] != 0) {
                all_zero = 0;
                break;
            }
        }
        if (all_zero) {
            frames -= loop_start;
            memmove(pcm, pcm + loop_start, (size_t)frames * sizeof(int16_t));
        }
    }

    if (frames == 0) {
        free(pcm);
        return NULL;
    }

    *out_frames = frames;
    return pcm;
}

static TfeSoundObj *create_sound_obj_from_pcm(int16_t *pcm, uint32_t frames, uint32_t sample_rate)
{
    TfeSoundObj *s;
    uint32_t data_bytes = frames * 2u;

    if (g_00a89300 != 0) {
        if (fn_45b2b0(8, g_004b7eb4, g_004b7ee8) == 0)
            return NULL;
    }
    if (g_004b6ae0 == 4 || data_bytes == 0)
        return NULL;

    s = (TfeSoundObj *)fn_45ec00((uint32_t)sizeof(TfeSoundObj));
    if (!s)
        return NULL;
    memset(s, 0, sizeof(*s));

    s->sample_rate = sample_rate;
    s->data_bytes = data_bytes;
    s->block_align = 2u;
    s->format_tag = 1u; /* WAVE_FORMAT_PCM */
    s->channels = 1u;
    s->byte_rate = sample_rate * 2u;
    s->bits_per_sample = 16u;
    s->data_ptr = pcm;
    s->owned_raw = NULL; /* PCM stays owned by g_vag_cache[] across FMV reloads */
    s->param = 4;

    if (fn_46b930(s, 4) == NULL) {
        fn_45ee00(s);
        return NULL;
    }

    s->field_38 = 0u;
    s->orig_rate = s->sample_rate;
    g_00a86734++;
    return s;
}

void tfe_ps1_audio_on_missing(void *entry_ptr, const void *vag_hdr)
{
    const uint8_t *hdr = (const uint8_t *)vag_hdr;
    TfeSoundEntry *entry = (TfeSoundEntry *)entry_ptr;
    uintptr_t base = (uintptr_t)g_005105b0;
    uintptr_t cur = (uintptr_t)entry_ptr;
    uintptr_t diff;
    int slot_idx;
    uint32_t adpcm_size;
    uint32_t sample_rate;
    uint32_t frames = 0;
    int16_t *pcm;
    char name[17];
    TfeSoundObj *obj;

    if (!g_ps1_audio_enabled || !entry || !hdr)
        return;
    if (entry->handle != NULL)
        return;
    if (cur < base)
        return;
    diff = cur - base;
    if ((diff % sizeof(TfeSoundEntry)) != 0u)
        return;
    slot_idx = (int)(diff / sizeof(TfeSoundEntry));
    if (slot_idx < 0 || slot_idx >= TFE_PS1_AUDIO_MAX_SLOTS)
        return;

    if (memcmp(hdr, "VAGp", 4) != 0)
        return;

    adpcm_size = read_le32(hdr + 0x0c);
    sample_rate = read_be32(hdr + 0x10);
    if (adpcm_size < 16u || (adpcm_size % 16u) != 0u || adpcm_size > TFE_PS1_AUDIO_MAX_ADPCM)
        return;
    if (sample_rate < 100u || sample_rate > 192000u)
        return;

    memcpy(name, hdr + 0x20, 16);
    name[16] = '\0';

    pcm = decode_vag_adpcm(hdr + 0x30, adpcm_size, name[0] == '_', &frames);
    if (!pcm)
        return;

    free_cache_slot(slot_idx);
    g_vag_cache[slot_idx].pcm = pcm;
    g_vag_cache[slot_idx].frames = frames;
    g_vag_cache[slot_idx].sample_rate = sample_rate;
    memcpy(g_vag_cache[slot_idx].name, name, sizeof(name));
    memcpy(g_vag_cache[slot_idx].path0, entry->path0, sizeof(g_vag_cache[slot_idx].path0));
    g_vag_cache[slot_idx].path0[sizeof(g_vag_cache[slot_idx].path0) - 1] = '\0';

    obj = create_sound_obj_from_pcm(pcm, frames, sample_rate);
    if (obj != NULL) {
        entry->handle = obj;
        g_005349f4++;
        fprintf(stderr, "TFE_PS1_AUDIO: restored '%s' from VAGp (slot=%d rate=%uHz frames=%u %.2fs%s)\n",
                name, slot_idx, sample_rate, frames, (double)frames / (double)sample_rate,
                (name[0] == '_') ? " loop" : "");
        tfe_debug_log("PS1_AUDIO", "restored %s slot=%d rate=%u frames=%u",
                      name, slot_idx, sample_rate, frames);
    }
}

void tfe_ps1_audio_reload_slot(int slot_idx, void *entry_ptr)
{
    TfeSoundEntry *entry = (TfeSoundEntry *)entry_ptr;
    TfeVagCacheSlot *cs;
    TfeSoundObj *obj;

    if (!g_ps1_audio_enabled || !entry)
        return;
    if (slot_idx < 0 || slot_idx >= TFE_PS1_AUDIO_MAX_SLOTS)
        return;
    if (entry->handle != NULL)
        return;

    cs = &g_vag_cache[slot_idx];
    if (cs->pcm == NULL || cs->frames == 0)
        return;
    if (strncmp(entry->path0, cs->path0, sizeof(entry->path0) - 1) != 0)
        return;

    obj = create_sound_obj_from_pcm(cs->pcm, cs->frames, cs->sample_rate);
    if (obj != NULL) {
        entry->handle = obj;
        g_005349f4++;
        tfe_debug_log("PS1_AUDIO", "reloaded %s slot=%d rate=%u frames=%u",
                      cs->name, slot_idx, cs->sample_rate, cs->frames);
    }
}
