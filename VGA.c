#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"

#include "hsync.pio.h"
#include "vsync.pio.h"
#include "rgb.pio.h"

#define TXCOUNT 307200 // 640 * 480 pixel framebuffer
uint8_t framebuffer[TXCOUNT];
uint8_t* framebuffer_address = &framebuffer[0];

#define GPIO_RGB_BASE 8 // Eight colour outputs: GP8 through GP15

#define GPIO_HSYNC 16 // Pin 21
#define GPIO_VSYNC 17 // Pin 22

int main()
{
    uint8_t color = 0x2e;
    memset(framebuffer, color, TXCOUNT);
    set_sys_clock_khz(126000, true);
    static const float vga_freq = 25200000;
    PIO pio = pio0;

    stdio_init_all();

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
    // RGB uses two instructions per pixel (OUT and JMP).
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
        dma_encode_transfer_count(1),        // One 32-bit pointer transfer.
        false                               // Don't start immediately.
    );


    pio_sm_put_blocking(pio, hsync_sm, 655);
    // 480 active cycles - 1
    pio_sm_put_blocking(pio, vsync_sm, 479);
    pio_sm_put_blocking(pio, rgb_sm, 639);

    pio_enable_sm_mask_in_sync(pio, ((1u << hsync_sm) | (1u << vsync_sm) | (1u << rgb_sm)));

    dma_start_channel_mask((1u << rgb_chan_0)) ;

    while (true) {
        // sleep_ms(1000);
        // color++;
        // if (color >= 0xFF)
        // {
        //     color = 0;
        // }
        // memset(framebuffer, color, TXCOUNT);
        tight_loop_contents();
    }
}
