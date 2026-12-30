#include "audio3d.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define FT_SAMPLE_RATE 48000
#define FT_MAX_VOICES  16

typedef struct SfxVoice {
    atomic_int active;
    int kind;
    float time_sec;
    float dur_sec;
    uint32_t rng;
} SfxVoice;

typedef struct AudioState {
    int ready;
    atomic_int muted;
    SDL_AudioStream *stream;
    SfxVoice voices[FT_MAX_VOICES];
    float hum_phase1;
    float hum_phase2;
    uint32_t hum_rng;
    float hum_lp;
} AudioState;

static AudioState g_audio;

static float fast_noise(uint32_t *s) {
    *s = (*s) * 1664525u + 1013904223u;
    return ((float)((*s) >> 9) / 4194304.0f) - 1.0f;
}

static void SDLCALL audio_cb(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount) {
    (void)total_amount;
    AudioState *a = (AudioState *)userdata;
    if (!a || additional_amount <= 0) return;

    int frames = additional_amount / (int)sizeof(float);
    if (frames <= 0) return;
    if (frames > 2048) frames = 2048;

    float buf[2048];
    int muted = atomic_load(&a->muted);
    const float dt = 1.0f / (float)FT_SAMPLE_RATE;

    for (int i = 0; i < frames; i++) {
        float sample = 0.0f;

        if (!muted) {
            /* Subtle warm industrial ambient hum (55Hz + 110Hz + softly filtered air) */
            a->hum_phase1 += 55.0f * dt;
            if (a->hum_phase1 >= 1.0f) a->hum_phase1 -= 1.0f;
            a->hum_phase2 += 110.2f * dt;
            if (a->hum_phase2 >= 1.0f) a->hum_phase2 -= 1.0f;
            float n = fast_noise(&a->hum_rng);
            a->hum_lp = a->hum_lp * 0.985f + n * 0.015f;
            sample += (sinf(a->hum_phase1 * (float)(2.0 * M_PI)) * 0.55f +
                       sinf(a->hum_phase2 * (float)(2.0 * M_PI)) * 0.25f +
                       a->hum_lp * 0.8f) * 0.022f;
        }

        for (int v = 0; v < FT_MAX_VOICES; v++) {
            if (!atomic_load(&a->voices[v].active)) continue;
            SfxVoice *vo = &a->voices[v];
            float t = vo->time_sec;
            vo->time_sec += dt;
            if (t >= vo->dur_sec) {
                atomic_store(&vo->active, 0);
                continue;
            }
            if (muted) continue;

            float env = 0.0f;
            float s = 0.0f;
            if (vo->kind == FT_SFX_PLACE) {
                /* Weighty metallic clank + resonant steel ping */
                float e_thump = expf(-t * 28.0f);
                float e_ring  = expf(-t * 15.0f);
                float e_noise = expf(-t * 85.0f);
                float f_thump = 128.0f - 52.0f * (1.0f - e_thump);
                float thump = sinf(2.0f * (float)M_PI * f_thump * t) * e_thump * 0.42f;
                float ring  = (sinf(2.0f * (float)M_PI * 520.0f * t) * 0.55f +
                               sinf(2.0f * (float)M_PI * 785.0f * t) * 0.35f) * e_ring * 0.14f;
                float clack = fast_noise(&vo->rng) * e_noise * 0.25f;
                s = thump + ring + clack;
                env = 1.0f;
            } else if (vo->kind == FT_SFX_REMOVE) {
                /* Damped mechanical wrench thud */
                float e = expf(-t * 24.0f);
                float f = 145.0f * expf(-t * 7.0f) + 50.0f;
                float thud = sinf(2.0f * (float)M_PI * f * t) * e * 0.36f;
                float clack = fast_noise(&vo->rng) * expf(-t * 60.0f) * 0.18f;
                s = thud + clack;
                env = 1.0f;
            } else {
                /* Crisp relay tick */
                float e = expf(-t * 130.0f);
                s = (sinf(2.0f * (float)M_PI * 1680.0f * t) * 0.6f +
                     sinf(2.0f * (float)M_PI * 3120.0f * t) * 0.4f) * e * 0.20f;
                env = 1.0f;
            }
            sample += s * env;
        }

        if (sample > 0.85f) sample = 0.85f;
        if (sample < -0.85f) sample = -0.85f;
        buf[i] = sample;
    }

    SDL_PutAudioStreamData(stream, buf, frames * (int)sizeof(float));
}

void ft_audio_init(int enable_audio) {
    memset(&g_audio, 0, sizeof(g_audio));
    g_audio.hum_rng = 0x12345678u;
    atomic_store(&g_audio.muted, 0);
    if (!enable_audio) return;

    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = FT_SAMPLE_RATE;

    g_audio.stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &spec,
        audio_cb,
        &g_audio
    );
    if (!g_audio.stream) {
        return; /* Gracefully run silent when no audio device exists */
    }
    SDL_ResumeAudioStreamDevice(g_audio.stream);
    g_audio.ready = 1;
}

void ft_audio_shutdown(void) {
    if (g_audio.stream) {
        SDL_DestroyAudioStream(g_audio.stream);
        g_audio.stream = NULL;
    }
    g_audio.ready = 0;
}

void ft_audio_sfx(int kind) {
    if (!g_audio.ready) return;
    for (int i = 0; i < FT_MAX_VOICES; i++) {
        int expected = 0;
        if (atomic_compare_exchange_strong(&g_audio.voices[i].active, &expected, 2)) {
            g_audio.voices[i].kind = kind;
            g_audio.voices[i].time_sec = 0.0f;
            g_audio.voices[i].dur_sec = (kind == FT_SFX_CLICK) ? 0.045f : 0.24f;
            g_audio.voices[i].rng = 0x9E3779B9u ^ (uint32_t)(i * 7919 + kind * 131);
            atomic_store(&g_audio.voices[i].active, 1);
            return;
        }
    }
}

void ft_audio_set_muted(int muted) {
    atomic_store(&g_audio.muted, muted ? 1 : 0);
}
