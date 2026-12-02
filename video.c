#include "video.h"
#include "draw.h"

#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

#include "hsync.pio.h"
#include "vsync.pio.h"
#include "rgb.pio.h"

#define GPIO_RGB_BASE 8 // Eight colour outputs: GP8 through GP15
#define GPIO_HSYNC 16 // Pin 21
#define GPIO_VSYNC 17 // Pin 22

volatile bool vblank_started = false;

static uint8_t __attribute__((aligned(4))) line_data_buffer_even[WIDTH];
static uint8_t __attribute__((aligned(4))) line_data_buffer_odd[WIDTH];
static int rgb_dma_chan;
static int render_irq;
// Negative lines consume black pixels in the tail of the vertical back porch.
static volatile int active_line = -vsync_DUMMY_LINES;
static uint32_t black_word;
static dma_channel_config pixel_config, blank_config;
static uint8_t *volatile scanning = line_data_buffer_even;
static uint8_t *volatile spare = line_data_buffer_odd;
// HEIGHT means the spare buffer has no completed row.
static volatile uint ready_line = HEIGHT;

static void __not_in_flash_func(on_render_requested)(void)
{
    uint32_t saved = save_and_disable_interrupts();
    uint y = (uint)(active_line + 1);
    if (y >= HEIGHT || ready_line == y) {
        restore_interrupts(saved);
        return;
    }

    uint8_t *target = spare;
    ready_line = HEIGHT;
    restore_interrupts(saved);

    RenderLine(target, y);
    __dmb();
    ready_line = y;
}

static void __not_in_flash_func(on_line_complete)(void)
{
    dma_channel_acknowledge_irq1(rgb_dma_chan);
    int line = active_line + 1;
    if (line == HEIGHT) {
        vblank_started = true;
        line = -vsync_DUMMY_LINES;
        dma_channel_set_config(rgb_dma_chan, &blank_config, false);
    }

    active_line = line;
    if (line < 0) {
        dma_channel_set_read_addr(rgb_dma_chan, &black_word, true);
        if (line == -1) irq_set_pending(render_irq);
        return;
    }

    if (line == 0) dma_channel_set_config(rgb_dma_chan, &pixel_config, false);

    if (ready_line == (uint)line) {
        uint8_t *finished = scanning;
        scanning = spare;
        spare = finished;
        ready_line = HEIGHT;
    }

    // Repeat the current pixels if rendering missed this line's deadline.
    dma_channel_set_read_addr(rgb_dma_chan, scanning, true);
    if (line + 1 < HEIGHT) irq_set_pending(render_irq);
}

void WaitForVblank(void)
{
    while (!vblank_started) {
        tight_loop_contents();
    }

    vblank_started = false;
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
    rgb_program_init(pio, rgb_sm, rgb_offset, GPIO_RGB_BASE, 1);

    render_irq = user_irq_claim_unused(true);
    irq_set_exclusive_handler(render_irq, on_render_requested);
    irq_set_priority(render_irq, PICO_LOWEST_IRQ_PRIORITY);
    irq_set_enabled(render_irq, true);

    rgb_dma_chan = dma_claim_unused_channel(true);
    dma_channel_config config = dma_channel_get_default_config(rgb_dma_chan);
    channel_config_set_high_priority(&config, true);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_32);
    channel_config_set_read_increment(&config, true);
    channel_config_set_write_increment(&config, false);
    channel_config_set_dreq(&config, pio_get_dreq(pio, rgb_sm, true));

    pixel_config = config;
    blank_config = config;
    channel_config_set_read_increment(&blank_config, false);
    dma_channel_configure(rgb_dma_chan, &blank_config, &pio->txf[rgb_sm],
                          &black_word, dma_encode_transfer_count(WIDTH / 4), false);

    irq_set_exclusive_handler(DMA_IRQ_1, on_line_complete);
    irq_set_priority(DMA_IRQ_1, PICO_DEFAULT_IRQ_PRIORITY);
    dma_channel_acknowledge_irq1(rgb_dma_chan);
    dma_channel_set_irq1_enabled(rgb_dma_chan, true);
    irq_set_enabled(DMA_IRQ_1, true);

    pio_sm_put_blocking(pio, hsync_sm, 655);
    pio_sm_put_blocking(pio, vsync_sm, HEIGHT + vsync_DUMMY_LINES - 1);
    pio_sm_put_blocking(pio, rgb_sm, WIDTH - 1);
    pio_enable_sm_mask_in_sync(
        pio, (1u << hsync_sm) | (1u << vsync_sm) | (1u << rgb_sm));
    dma_start_channel_mask(1u << rgb_dma_chan);
}
