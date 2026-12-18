#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

#define MAX_SPRITES 256

#define FLIP_VERTICAL   1
#define FLIP_HORIZONTAL 2
#define ALPHA           4
#define HOLD_BYTE       8 // Repeatedly draw first byte of data (for drawing solid rects)

#define COLOR_KEY    0xC7

enum
{
    GRID_COLS = 10,
    GRID_ROWS = 20,
    GRID_X = 200,
    GRID_Y = 50,
    CELL_PITCH = 18
};

typedef struct
{
    int16_t x, y;
    uint8_t width, height;
    const uint8_t* data;
    uint8_t flags;
    uint16_t stride;
} Sprite;

extern Sprite sprites[MAX_SPRITES];
extern uint8_t cell_colors[GRID_ROWS][GRID_COLS];
extern int sprite_count;

// Fill WIDTH 8-bit pixels for row y. Called with a one-scanline deadline.
void RenderLine(uint8_t *line, unsigned int y);

#endif
