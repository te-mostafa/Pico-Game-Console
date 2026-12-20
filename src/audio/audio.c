#include "audio.h"
#include "audio_mixer.h"

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"

#define GPIO_AUDIO 28 // Pin 34
#define AUDIO_PWM_WRAP 255u

static int pwm_chan = -1;
static bool initialized;
static uint16_t mix_blocks[2][AUDIO_BLOCK_SAMPLES];
static unsigned playing_block;

static void __not_in_flash_func(audio_dma_handler)(void)
{
    dma_channel_acknowledge_irq0(pwm_chan);
    unsigned finished = playing_block;
    playing_block ^= 1u;
    // The trigger reloads the block transfer count. Mix while DMA plays the next block.
    dma_channel_set_read_addr(pwm_chan, mix_blocks[playing_block], true);
    AudioMixerFill(mix_blocks[finished]);
}

void InitAudio(uint32_t sample_rate)
{
    hard_assert(!initialized);
    hard_assert(sample_rate > 0 && sample_rate <= clock_get_hz(clk_sys));
    gpio_set_function(GPIO_AUDIO, GPIO_FUNC_PWM);
    int audio_pin_slice = pwm_gpio_to_slice_num(GPIO_AUDIO);

    pwm_config config = pwm_get_default_config();
    // Carrier = clk_sys / (divider * (TOP + 1)) = 492187.5 Hz at 126 MHz.
    // DMA has its own sample clock, so raising the carrier does not speed up audio.
    pwm_config_set_clkdiv_int_frac4(&config, 1, 0);
    pwm_config_set_wrap(&config, AUDIO_PWM_WRAP);
    pwm_init(audio_pin_slice, &config, true);
    pwm_set_gpio_level(GPIO_AUDIO, 128);

    pwm_chan = dma_claim_unused_channel(true);

    // Reduce sample_rate / clk_sys to an exact 16-bit DMA timer fraction.
    // At 126 MHz and 22 kHz this is 11 / 63000.
    uint timer_numerator = sample_rate;
    uint timer_denominator = clock_get_hz(clk_sys);
    uint gcd_a = timer_numerator;
    uint gcd_b = timer_denominator;

    while (gcd_b != 0) {
        uint remainder = gcd_a % gcd_b;
        gcd_a = gcd_b;
        gcd_b = remainder;
    }

    timer_numerator /= gcd_a;
    timer_denominator /= gcd_a;
    hard_assert(timer_numerator > 0 && timer_numerator <= timer_denominator);
    hard_assert(timer_numerator <= UINT16_MAX && timer_denominator <= UINT16_MAX);
    int audio_dma_timer = dma_claim_unused_timer(true);
    dma_timer_set_fraction(audio_dma_timer, timer_numerator, timer_denominator);

    dma_channel_config pwm_conf = dma_channel_get_default_config(pwm_chan);
    channel_config_set_transfer_data_size(&pwm_conf, DMA_SIZE_16);
    channel_config_set_read_increment(&pwm_conf, true);
    channel_config_set_write_increment(&pwm_conf, false);
    channel_config_set_dreq(&pwm_conf, dma_get_timer_dreq(audio_dma_timer));

    AudioMixerFill(mix_blocks[0]);
    AudioMixerFill(mix_blocks[1]);
    dma_channel_configure(
        pwm_chan,
        &pwm_conf,
        &pwm_hw->slice[audio_pin_slice].cc, // Write to PWM counter compare
        mix_blocks[0],
        dma_encode_transfer_count(AUDIO_BLOCK_SAMPLES),
        false
    );

    // Let the higher-priority video DMA interrupt preempt block mixing.
    irq_set_priority(DMA_IRQ_0, PICO_LOWEST_IRQ_PRIORITY);
    dma_channel_set_irq0_enabled(pwm_chan, true);
    irq_set_exclusive_handler(DMA_IRQ_0, audio_dma_handler);
    irq_set_enabled(DMA_IRQ_0, true);
    dma_start_channel_mask(1u << pwm_chan);
    initialized = true;
}

bool PlaySound(const uint16_t *samples, uint32_t sample_count)
{
    if (!initialized) return false;
    uint32_t saved = save_and_disable_interrupts();
    bool accepted = AudioMixerAdd(samples, sample_count);
    restore_interrupts(saved);
    return accepted;
}

bool SetMusic(const uint16_t *samples, uint32_t sample_count)
{
    if (!initialized) return false;
    uint32_t saved = save_and_disable_interrupts();
    bool accepted = AudioMixerSetMusic(samples, sample_count);
    restore_interrupts(saved);
    return accepted;
}
