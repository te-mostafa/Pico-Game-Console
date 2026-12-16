#ifndef AUDIO_MIXER_H
#define AUDIO_MIXER_H

#include <stdbool.h>
#include <stdint.h>

enum { AUDIO_BLOCK_SAMPLES = 16 };

bool AudioMixerAdd(const uint16_t *samples, uint32_t count);
bool AudioMixerSetMusic(const uint16_t *samples, uint32_t count);
void AudioMixerFill(uint16_t output[AUDIO_BLOCK_SAMPLES]);

#endif
