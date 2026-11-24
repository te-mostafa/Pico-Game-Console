#include <stdlib.h>

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/sync.h"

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

        int8_t left_stick_x = GetLeftStickX();
        int8_t right_stick_x = GetRightStickX();
        // x += left_stick_x * (abs(left_stick_x) > 2);
        x += right_stick_x * (abs(right_stick_x) > 1);
        if (IsButtonDown(BUTTON_RIGHT)) x++;
        if (IsButtonDown(BUTTON_LEFT)) x--;

        int8_t left_stick_y = GetLeftStickY();
        y += -left_stick_y * (abs(left_stick_y) > 2);
        if (IsButtonDown(BUTTON_DOWN)) y++;
        if (IsButtonDown(BUTTON_UP)) y--;

        
        if (x > WIDTH + 16)
        {
            x = -16;
        }
        else if (x < -16)
        {
            x = WIDTH;
        }

        // Wait for vsync to enter front porch so we can safely draw to the framebuffer
        // and limit frame rate to 60 fps
        while (!vblank_started) {
            tight_loop_contents();
        }
        vblank_started = false;

        ClearScreen(0xEF);
        DrawImageWithAlpha(demetri, x, y, COLOR_KEY);
    }
}
