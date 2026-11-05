#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"

#include "hsync.pio.h"
#include "vsync.pio.h"
#include "rgb.pio.h"

#include "player_image.h"

#define TARGET_FPS 60
#define FRAME_TIME_US (1000000 / TARGET_FPS)

#define WIDTH 640
#define HEIGHT 480
#define TXCOUNT 307200 // 640 * 480 pixel framebuffer
uint8_t framebuffer[TXCOUNT];
uint8_t* framebuffer_address = &framebuffer[0];

#define GPIO_RGB_BASE 8 // Eight colour outputs: GP8 through GP15

#define GPIO_HSYNC 16 // Pin 21
#define GPIO_VSYNC 17 // Pin 22

#define COLOR_KEY 0xc7

#define I2C_PORT i2c1
typedef struct
{
    uint32_t width;
    uint32_t height;
    uint8_t* data;
} Image;

void draw_image(uint8_t* framebuffer, const Image* image, int x, int y)
{
    int img_w = (int)image->width;
    int img_h = (int)image->height;

    if (x >= WIDTH || y >= HEIGHT || x + img_w <= 0 || y + img_h <= 0)
        return;

    int src_x = MAX(-x, 0);
    int src_y = MAX(-y, 0);
    int dst_x = MAX(x, 0);
    int dst_y = MAX(y, 0);

    int w = MIN(img_w - src_x, WIDTH - dst_x);
    int h = MIN(img_h - src_y, HEIGHT - dst_y);

    // for (int row = 0; row < h; row++) {
    //     memcpy(&framebuffer[(dst_y + row) * WIDTH + dst_x],
    //             &image->data[(src_y + row) * img_w + src_x],
    //             w);
    // }
    for (int row = 0; row < h; row++) {
        const uint8_t* src = &image->data[(src_y + row) * img_w + src_x];
        uint8_t* dst = &framebuffer[(dst_y + row) * WIDTH + dst_x];

        for (int col = 0; col < w; col++) {
            uint8_t p = src[col];
            if (p != COLOR_KEY)
                dst[col] = p;
        }
    }
}

Image* load_image(const uint8_t* data, uint32_t size, uint32_t width)
{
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

void init_controller()
{
    i2c_init(I2C_PORT, 400000);
    gpio_set_function(2, GPIO_FUNC_I2C);
    gpio_set_function(3, GPIO_FUNC_I2C);
    gpio_pull_up(2);
    gpio_pull_up(3);

    // Give controller time to wake up
    sleep_ms(100);

    uint8_t init1[2] = {0xF0, 0x55};
    uint8_t init2[2] = {0xFB, 0x00};

    i2c_write_blocking(I2C_PORT, 0x52, init1, 2, false);
    sleep_ms(10);
    i2c_write_blocking(I2C_PORT, 0x52, init2, 2, false);
    sleep_ms(10);
}

int main()
{
    memset(framebuffer, 0xFF, TXCOUNT);
    Image* demetri = load_image(player, sizeof(player), 16);
    draw_image(framebuffer, demetri, 320, 240);
    draw_image(framebuffer, demetri, -4, 200);
    draw_image(framebuffer, demetri, 100, -5);
    draw_image(framebuffer, demetri, 420, 69);
    draw_image(framebuffer, demetri, 67, 309);
    draw_image(framebuffer, demetri, 504, 430);
    draw_image(framebuffer, demetri, 635, 410);
    draw_image(framebuffer, demetri, 600, 470);
    set_sys_clock_khz(126000, true);
    
    static const float vga_freq = 25200000;
    PIO pio = pio0;
    
    stdio_init_all();

    init_controller();

    uint32_t next_frame_time = time_us_32();

    uint hsync_offset = pio_add_program(pio, &hsync_program);
    uint vsync_offset = pio_add_program(pio, &vsync_program);
    uint rgb_offset   = pio_add_program(pio, &rgb_program);

    uint hsync_sm = 0;
    uint vsync_sm = 1;
    uint rgb_sm  = 2;
    pio_sm_claim(pio, hsync_sm);
    pio_sm_claim(pio, vsync_sm);
    pio_sm_claim(pio, rgb_sm);

    float div = (float)clock_get_hz(clk_sys) / vga_freq;

    hsync_program_init(pio, hsync_sm, hsync_offset, GPIO_HSYNC, div);
    vsync_program_init(pio, vsync_sm, vsync_offset, GPIO_VSYNC, div);
    rgb_program_init(pio, rgb_sm, rgb_offset, GPIO_RGB_BASE, div / 2.0f);

    int rgb_chan_0 = dma_claim_unused_channel(true);
    int rgb_chan_1 = dma_claim_unused_channel(true);

    // Channel Zero (sends color data to PIO VGA machine)
    dma_channel_config c0 = dma_channel_get_default_config(rgb_chan_0);  // default configs
    channel_config_set_transfer_data_size(&c0, DMA_SIZE_8);              // 8-bit txfers
    channel_config_set_read_increment(&c0, true);                        // yes read incrementing
    channel_config_set_write_increment(&c0, false);                      // no write incrementing
    channel_config_set_dreq(&c0, pio_get_dreq(pio, rgb_sm, true));
    channel_config_set_chain_to(&c0, rgb_chan_1);                        // chain to other channel

    dma_channel_configure(
        rgb_chan_0,                 // Channel to be configured
        &c0,                        // The configuration we just created
        &pio->txf[rgb_sm],          // write address (RGB PIO TX FIFO)
        framebuffer,                // The initial read address (pixel color array)
        dma_encode_transfer_count(TXCOUNT), // One byte per active pixel.
        false                       // Don't start immediately.
    );

    // Channel One (reconfigures the first channel)
    dma_channel_config c1 = dma_channel_get_default_config(rgb_chan_1);   // default configs
    channel_config_set_transfer_data_size(&c1, DMA_SIZE_32);              // 32-bit txfers
    channel_config_set_read_increment(&c1, false);                        // no read incrementing
    channel_config_set_write_increment(&c1, false);                       // no write incrementing
    channel_config_set_chain_to(&c1, rgb_chan_0);                         // chain to other channel

    dma_channel_configure(
        rgb_chan_1,                         // Channel to be configured
        &c1,                                // The configuration we just created
        &dma_hw->ch[rgb_chan_0].read_addr,  // Write address (channel 0 read address)
        &framebuffer_address,               // Read address (POINTER TO AN ADDRESS)
        dma_encode_transfer_count(1),       // One 32-bit pointer transfer.
        false                               // Don't start immediately.
    );

    pio_sm_put_blocking(pio, hsync_sm, 655);
    pio_sm_put_blocking(pio, vsync_sm, 479);
    pio_sm_put_blocking(pio, rgb_sm, 639);

    pio_enable_sm_mask_in_sync(pio, ((1u << hsync_sm) | (1u << vsync_sm) | (1u << rgb_sm)));

    dma_start_channel_mask((1u << rgb_chan_0)) ;

    int x = 0;
    while (true) {
        uint32_t start_time = time_us_32();

        // 1. Read input
        // 2. Update game / simulation logic
        // 3. Trigger DMA / non-blocking draw to screen

        uint8_t cmd = 0x00;
        uint8_t input[6] = {};

        i2c_write_blocking(I2C_PORT, 0x52, &cmd, 1, false);
        sleep_us(200);
        int n = i2c_read_blocking(I2C_PORT, 0x52, input, 6, false);
        
        if (n == 6) {
            if (!(input[4] & 0x80)) x++;   // D-pad right
            if (!(input[5] & 0x02)) x--;   // D-pad left
        }

        draw_image(framebuffer, demetri, x, 350);
        if (x > 656)
        {
            x = -16;
        }
        // Calculate time spent and wait out the remainder of the 16.67ms frame budget
        next_frame_time += FRAME_TIME_US;
        int32_t sleep_time = next_frame_time - time_us_32();
        
        if (sleep_time > 0) {
            sleep_us(sleep_time);
        } else {
            // We missed the 60 FPS deadline; reset timing baseline
            next_frame_time = time_us_32();
        }
        // tight_loop_contents();
    }
}
