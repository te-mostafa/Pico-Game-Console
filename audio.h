#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>
#include <stdbool.h>

// Call once after configuring clk_sys. The sample rate must be representable
// as a 16-bit DMA timer fraction of clk_sys.
void InitAudio(uint32_t sample_rate);

// Play once, asynchronously. Returns false if uninitialized, busy, or empty.
// Samples are unsigned 8-bit values (0..255) stored in uint16_t elements.
// Keep the buffer in SRAM and unchanged until playback completes; direct flash
// DMA reads can stall video DMA. sample_count counts samples, not bytes.
bool PlaySound(const uint16_t *samples, uint32_t sample_count);

#endif
