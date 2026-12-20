#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>
#include <stdbool.h>

#define AUDIO_SAMPLE_RATE 22000u

// Call once after configuring clk_sys. The sample rate must be representable
// as a 16-bit DMA timer fraction of clk_sys.
void InitAudio(uint32_t sample_rate);

// Add sound to audio mixer voices.
// Returns false if the mixer is full or audio system is uninitialized.
bool PlaySound(const uint16_t *samples, uint32_t sample_count);

// Start or replace the looping track alongside one-shot effects.
// A null or empty buffer returns false and leaves the current track playing.
bool SetMusic(const uint16_t *samples, uint32_t sample_count);

#endif
