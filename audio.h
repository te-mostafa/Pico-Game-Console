#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>
#include <stdbool.h>

#define AUDIO_SAMPLE_RATE 22000u

// Call once after configuring clk_sys. The sample rate must be representable
// as a 16-bit DMA timer fraction of clk_sys.
void InitAudio(uint32_t sample_rate);

bool PlaySound(const uint16_t *samples, uint32_t sample_count);

// Start or replace the looping track alongside eight one-shot effects.
// Call on the InitAudio core. Keep the samples valid until the track is replaced.
// A null or empty buffer returns false and leaves the current track playing.
bool SetMusic(const uint16_t *samples, uint32_t sample_count);

#endif
