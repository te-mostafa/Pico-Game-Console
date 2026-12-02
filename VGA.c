
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/sync.h"

#include "video.h"
#include "draw.h"
#include "audio.h"
#include "gamepad.h"

#include "player_image.h"

#include "tone.h"

int main()
{
    set_sys_clock_khz(126000, true);
    
    stdio_init_all();

    Sprite demetri =
    {
        .x = 0,
        .y = 0,
        .width = 16,
        .height = 16,
        .data = player,
        .flags = FLIP_HORIZONTAL | FLIP_VERTICAL
    };

    sprites[0] = demetri;
    InitVideo();
    InitController();
    InitAudio(AUDIO_SAMPLE_RATE);

    while (true) 
    {
        PollController();
        if (IsButtonPressed(BUTTON_B)) {
            PlaySound(audio_buffer, AUDIO_SAMPLES);
        }

        int dx = IsButtonDown(BUTTON_RIGHT) - IsButtonDown(BUTTON_LEFT);
        int dy = IsButtonDown(BUTTON_DOWN) - IsButtonDown(BUTTON_UP);

        sprites[0].x += dx;
        sprites[0].y += dy;

        WaitForVblank();
    }
}
