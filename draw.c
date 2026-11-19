#include "draw.h"
#include "video.h"

#include "pico/stdlib.h"
#include <stdlib.h>
#include <string.h>

void ClearScreen(uint8_t color)
{
    memset(framebuffer, color, sizeof(framebuffer));
}

Image* LoadImage(const uint8_t* data, uint32_t size, uint32_t width)
{
    if (!data || width == 0 || size < width) return NULL;

    Image* img = malloc(sizeof(Image));
    if (!img) return NULL;

    img->data = malloc(size);
    if (!img->data) {
        free(img);
        return NULL;
    }

    memcpy(img->data, data, size);
    img->width = width;
    img->height = size / width;
    return img;
}

void DrawImage(const Image* image, int x, int y)
{
    if (!image || !image->data) return;

    int img_w = (int)image->width;
    int img_h = (int)image->height;

    if (img_w <= 0 || img_h <= 0 || x >= WIDTH || y >= HEIGHT || x <= -img_w || y <= -img_h)
        return;

    int src_x = MAX(-x, 0);
    int src_y = MAX(-y, 0);
    int dst_x = MAX(x, 0);
    int dst_y = MAX(y, 0);

    int w = MIN(img_w - src_x, WIDTH - dst_x);
    int h = MIN(img_h - src_y, HEIGHT - dst_y);

    for (int row = 0; row < h; row++) {
        memcpy(&framebuffer[(dst_y + row) * WIDTH + dst_x],
                &image->data[(size_t)(src_y + row) * img_w + src_x],
                w);
    }
}

void DrawImageWithAlpha(const Image* image, int x, int y, uint8_t key)
{
    if (!image || !image->data) return;

    int img_w = (int)image->width;
    int img_h = (int)image->height;

    if (img_w <= 0 || img_h <= 0 || x >= WIDTH || y >= HEIGHT || x <= -img_w || y <= -img_h)
        return;

    int src_x = MAX(-x, 0);
    int src_y = MAX(-y, 0);
    int dst_x = MAX(x, 0);
    int dst_y = MAX(y, 0);

    int w = MIN(img_w - src_x, WIDTH - dst_x);
    int h = MIN(img_h - src_y, HEIGHT - dst_y);

    for (int row = 0; row < h; row++) {
        const uint8_t* src = &image->data[(size_t)(src_y + row) * img_w + src_x];
        uint8_t* dst = &framebuffer[(dst_y + row) * WIDTH + dst_x];

        for (int col = 0; col < w; col++) {
            uint8_t p = src[col];
            if (p != key)
                dst[col] = p;
        }
    }
}
