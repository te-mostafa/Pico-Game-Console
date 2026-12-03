#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>
#include <stdbool.h>

#define AUDIO_SAMPLE_RATE 22050u

// Call once after configuring clk_sys. The sample rate must be representable
// as a 16-bit DMA timer fraction of clk_sys.
void InitAudio(uint32_t sample_rate);

// From the InitAudio core, add a voice at the configured sample rate. Supply
// unsigned 0..255 PCM stored in uint16_t elements (128 is silence). Keep the
// buffer valid and unchanged through playback. Returns false for invalid input,
// before initialization, or if all eight mixer slots are occupied.
bool PlaySound(const uint16_t *samples, uint32_t sample_count);

#endif
