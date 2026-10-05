#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"

#include "hsync.pio.h"
#include "vsync.pio.h"
#include "rgb.pio.h"

#define GPIO_RED_0  2 // Pin 4
#define GPIO_RED_1  3 // Pin 5
#define GPIO_RED_2  4 // Pin 6

#define GPIO_HSYNC 16 // Pin 21
#define GPIO_VSYNC 17 // Pin 22

int main()
{
    static const float vga_freq = 25000000;
    PIO pio = pio0;

    stdio_init_all();

    uint hsync_sm = 0;
    uint vsync_sm = 1;
    uint rgb_sm  = 2;
    pio_sm_claim(pio, hsync_sm);
    pio_sm_claim(pio, vsync_sm);
    pio_sm_claim(pio, rgb_sm);

    float div = (float)clock_get_hz(clk_sys) / vga_freq;

    uint hsync_offset = pio_add_program(pio, &hsync_program);
    uint vsync_offset = pio_add_program(pio, &vsync_program);
    uint rgb_offset   = pio_add_program(pio, &rgb_program);

    hsync_program_init(pio, hsync_sm, hsync_offset, GPIO_HSYNC, div);
    vsync_program_init(pio, vsync_sm, vsync_offset, GPIO_VSYNC, div);
    rgb_program_init(pio, rgb_sm, rgb_offset, GPIO_RED_0, div);

    // 640 active + 16 front porch cycles - 1
    pio_sm_put_blocking(pio, hsync_sm, 655);
    // 480 active cycles - 1
    pio_sm_put_blocking(pio, vsync_sm, 479);
    pio_sm_put_blocking(pio, rgb_sm, 639);

    pio_enable_sm_mask_in_sync(pio, (1u << hsync_sm) | (1u << vsync_sm) | (1u << rgb_sm));

}
