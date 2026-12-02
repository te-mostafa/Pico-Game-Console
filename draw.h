#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

#define MAX_SPRITES 128

#define FLIP_VERTICAL   1
#define FLIP_HORIZONTAL 2
#define ALPHA           4

#define COLOR_KEY     0xC7

typedef struct
{
    int16_t x, y;
    uint8_t width, height;
    const uint8_t* data;
    uint8_t flags;
} Sprite;

extern Sprite sprites[MAX_SPRITES];

// Copy packed 8-bit pixels to RAM. Returns NULL on failure.
// Image* LoadImage(const uint8_t* data, uint32_t size, uint32_t width);

// Fill WIDTH 8-bit pixels for row y. Called with a one-scanline deadline.
void RenderLine(uint8_t *line, unsigned int y);

// Both draw functions clip to the screen. With alpha, pixels matching key are skipped.
// void DrawImage(const Image* image, int x, int y);
// void DrawImageWithAlpha(const Image* image, int x, int y, uint8_t key);

// void DrawRect(int x, int y, uint32_t width, uint32_t height, uint8_t color);

#endif
