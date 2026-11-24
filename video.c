#include "video.h"

#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"

#include "hsync.pio.h"
#include "vsync.pio.h"
#include "rgb.pio.h"

#define GPIO_RGB_BASE 8 // Eight colour outputs: GP8 through GP15
#define GPIO_HSYNC 16 // Pin 21
#define GPIO_VSYNC 17 // Pin 22

uint8_t framebuffer[TXCOUNT];
// DMA reads this pointer again at each frame boundary; it must outlive InitVideo.
static uint8_t *framebuffer_address = framebuffer;

volatile bool vblank_started = false;

void __isr on_vblank_irq() {
    pio_interrupt_clear(pio0, 2);
    vblank_started = true;
}


void InitVideo(void)
{
    static const float vga_freq = 25200000;
    PIO pio = pio0;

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

    // Stream the framebuffer to the RGB PIO FIFO, then restart its read address.
    dma_channel_config c0 = dma_channel_get_default_config(rgb_chan_0);
    channel_config_set_high_priority(&c0, true);
    channel_config_set_transfer_data_size(&c0, DMA_SIZE_8);
    channel_config_set_read_increment(&c0, true);
    channel_config_set_write_increment(&c0, false);
    channel_config_set_dreq(&c0, pio_get_dreq(pio, rgb_sm, true));
    channel_config_set_chain_to(&c0, rgb_chan_1);
    dma_channel_configure(
        rgb_chan_0, &c0, &pio->txf[rgb_sm], framebuffer,
        dma_encode_transfer_count(TXCOUNT), false);

    dma_channel_config c1 = dma_channel_get_default_config(rgb_chan_1);
    channel_config_set_high_priority(&c1, true);
    channel_config_set_transfer_data_size(&c1, DMA_SIZE_32);
    channel_config_set_read_increment(&c1, false);
    channel_config_set_write_increment(&c1, false);
    channel_config_set_chain_to(&c1, rgb_chan_0);
    dma_channel_configure(
        rgb_chan_1, &c1, &dma_hw->ch[rgb_chan_0].read_addr,
        &framebuffer_address, dma_encode_transfer_count(1), false);

    pio_set_irq0_source_enabled(pio0, pis_interrupt2, true);
    irq_set_exclusive_handler(PIO0_IRQ_0, on_vblank_irq);
    irq_set_enabled(PIO0_IRQ_0, true);

    pio_sm_put_blocking(pio, hsync_sm, 655);
    pio_sm_put_blocking(pio, vsync_sm, HEIGHT - 1);
    pio_sm_put_blocking(pio, rgb_sm, WIDTH - 1);
    pio_enable_sm_mask_in_sync(
        pio, (1u << hsync_sm) | (1u << vsync_sm) | (1u << rgb_sm));
    dma_start_channel_mask(1u << rgb_chan_0);
}
