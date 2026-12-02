#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>
#include <stdbool.h>

#define WIDTH 640
#define HEIGHT 480
#define TXCOUNT (WIDTH * HEIGHT)

// Call once after configuring clk_sys. Primes both scanline buffers.
void InitVideo(void);

void WaitForVblank(void);

#endif
