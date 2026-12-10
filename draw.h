#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

#define MAX_SPRITES 256

#define FLIP_VERTICAL   1
#define FLIP_HORIZONTAL 2
#define ALPHA           4
#define HOLD_BYTE       8 // Repeatedly draw first byte of data (for drawing solid rects)

#define COLOR_KEY    0xC7

typedef struct
{
    int16_t x, y;
    uint8_t width, height;
    const uint8_t* data;
    uint8_t flags;
} Sprite;

extern Sprite sprites[MAX_SPRITES];
extern int sprite_count;

// Fill WIDTH 8-bit pixels for row y. Called with a one-scanline deadline.
void RenderLine(uint8_t *line, unsigned int y);

#endif
