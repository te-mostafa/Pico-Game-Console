#include "draw.h"
#include "video.h"

#include "pico/stdlib.h"
#include <string.h>

Sprite sprites[MAX_SPRITES];
uint8_t cell_colors[GRID_ROWS][GRID_COLS];

int sprite_count;

static inline void __not_in_flash_func(RenderGrid)(uint8_t *line, unsigned int y)
{
    unsigned int gy = (int)y - GRID_Y; if (gy >= GRID_ROWS * CELL_PITCH) return;

    if (gy % CELL_PITCH == 0) return;

    const uint8_t* row = cell_colors[gy / CELL_PITCH];

    for (int c = 0; c < GRID_COLS; ++c) {
        uint8_t color = row[c];
        uint8_t *dst = line + GRID_X + c * CELL_PITCH;
        memset(dst, color, CELL_PITCH - 1);
    }
}

void __not_in_flash_func(RenderLine)(uint8_t *line, unsigned int y)
{
    memset(line, 0x00, WIDTH);

    RenderGrid(line, y);

    int n = MIN(sprite_count, MAX_SPRITES);

    for (int i = 0; i < n; i++) {
        const Sprite* s = &sprites[i];

        unsigned int sy = y - s->y; if (sy >= s->height) continue;

        if (s->flags & FLIP_VERTICAL) {
            sy = s->height - sy - 1;
        }

        int x0 = MAX(s->x, 0);
        int x1 = MIN(s->x + s->width, WIDTH);
        if (x0 >= x1) continue;

        if (s->flags & HOLD_BYTE) {
            uint8_t color = s->data[0];
            if (!(s->flags & ALPHA) || color != COLOR_KEY){
                memset(line + x0, color, x1 - x0);
            }
            continue;
        }

        unsigned stride = s->stride ? s->stride : s->width;
        const uint8_t *sprite_row = s->data + (sy) * stride;
        uint8_t slow_copy_flags = FLIP_HORIZONTAL | ALPHA;
    
        if (!(s->flags & slow_copy_flags)) {
            memcpy(line + x0, sprite_row, x1 - x0);
        } else {
            for (int x = x0; x < x1; ++x) {
                int sx = x - s->x;

                if (s->flags & FLIP_HORIZONTAL){
                    sx = s->width - sx - 1;
                }

                uint8_t pixel = sprite_row[sx];

                if ((s->flags & ALPHA) && (pixel == COLOR_KEY)){
                    continue;
                }

                line[x] = pixel;
            }
        }
    }
}

