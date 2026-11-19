#include <stdlib.h>

#include "pico/stdlib.h"
#include "hardware/clocks.h"

#include "video.h"
#include "draw.h"
#include "audio.h"
#include "gamepad.h"

#include "player_image.h"

#include "tone.h"

#define TARGET_FPS 60
#define FRAME_TIME_US (1000000 / TARGET_FPS)

#define COLOR_KEY 0xc7

int main()
{
    ClearScreen(0xFF);
    Image *demetri = LoadImage(player, sizeof(player), 16);
    set_sys_clock_khz(126000, true);
    
    stdio_init_all();

    InitVideo();
    InitController();
    InitAudio(AUDIO_SAMPLE_RATE);

    uint32_t next_frame_time = time_us_32();
    int x = 0;
    int y = 0;
    while (true) 
    {
        // 1. Read input
        // 2. Update game / simulation logic
        // 3. Trigger DMA / non-blocking draw to screen

        PollController();
        if (IsButtonPressed(BUTTON_B)) {
            PlaySound(audio_buffer, AUDIO_SAMPLES);
        }

        ClearScreen(0xFF);

        int8_t left_stick_x = GetLeftStickX();
        x += left_stick_x * (abs(left_stick_x) > 2);
        if (IsButtonDown(BUTTON_RIGHT)) x++;
        if (IsButtonDown(BUTTON_LEFT)) x--;

        int8_t left_stick_y = GetLeftStickY();
        y += -left_stick_y * (abs(left_stick_y) > 2);
        if (IsButtonDown(BUTTON_DOWN)) y++;
        if (IsButtonDown(BUTTON_UP)) y--;

        DrawImageWithAlpha(demetri, x, y, COLOR_KEY);

        if (x > WIDTH + 16)
        {
            x = -16;
        }
        else if (x < -16)
        {
            x = WIDTH;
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
