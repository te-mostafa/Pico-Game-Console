#include "audio_mixer.h"

#include "pico/stdlib.h"

typedef struct {
    const uint16_t *next;
    uint32_t remaining;
} Voice;

typedef struct {
    const uint16_t *samples;
    uint32_t count;
    uint32_t position;
} Song;

enum { VOICE_COUNT = 8 };
static Voice voices[VOICE_COUNT];
static Song music;

bool AudioMixerSetMusic(const uint16_t *samples, uint32_t count)
{
    if (!samples || !count) return false;
    music = (Song){.samples = samples, .count = count};
    return true;
}

bool AudioMixerAdd(const uint16_t *samples, uint32_t count)
{
    if (!samples || !count) return false;
    for (unsigned i = 0; i < VOICE_COUNT; ++i) {
        if (voices[i].remaining == 0) {
            voices[i] = (Voice){samples, count};
            return true;
        }
    }
    return false;
}

void AudioMixerFill(uint16_t output[AUDIO_BLOCK_SAMPLES])
{
    int sum[AUDIO_BLOCK_SAMPLES] = {0};
    if (music.count) {
        for (unsigned j = 0; j < AUDIO_BLOCK_SAMPLES; ++j) {
            sum[j] = (int)music.samples[music.position++] - 128;
            if (music.position == music.count) music.position = 0;
        }
    }

    for (unsigned i = 0; i < VOICE_COUNT; ++i) {
        Voice *voice = &voices[i];
        unsigned n = MIN(voice->remaining, AUDIO_BLOCK_SAMPLES);
        for (unsigned j = 0; j < n; ++j) {
            sum[j] += (int)*voice->next++ - 128;
        }
        voice->remaining -= n;
    }

    for (unsigned j = 0; j < AUDIO_BLOCK_SAMPLES; ++j) {
        int level = sum[j] + 128;
        if (level < 0) level = 0;
        if (level > 255) level = 255;
        output[j] = (uint16_t)level;
    }
}
