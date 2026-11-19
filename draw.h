#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

typedef struct
{
    uint32_t width;
    uint32_t height;
    uint8_t* data;
} Image;

// Copy packed 8-bit pixels to RAM. Returns NULL on failure.
Image* LoadImage(const uint8_t* data, uint32_t size, uint32_t width);

void ClearScreen(uint8_t color);

// Both draw functions clip to the screen. With alpha, pixels matching key are skipped.
void DrawImage(const Image* image, int x, int y);
void DrawImageWithAlpha(const Image* image, int x, int y, uint8_t key);

// void DrawRect(int x, int y, uint32_t width, uint32_t height, uint8_t color);

#endif
