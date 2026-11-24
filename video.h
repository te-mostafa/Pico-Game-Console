#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>
#include <stdbool.h>

#define WIDTH 640
#define HEIGHT 480
#define TXCOUNT (WIDTH * HEIGHT)

extern uint8_t framebuffer[TXCOUNT];

extern volatile bool vblank_started;

// Call once, after configuring clk_sys and filling the framebuffer.
void InitVideo(void);

#endif
