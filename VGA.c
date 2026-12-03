
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/sync.h"

#include "video.h"
#include "draw.h"
#include "audio.h"
#include "gamepad.h"

#include "player_image.h"

#include "1up.h"
#include "jump.h"

int main()
{
    set_sys_clock_khz(126000, true);
    
    stdio_init_all();

    for (int i = 0; i < 64; ++i)
    {
        sprites[sprite_count++] = (Sprite)
        {
            .x = 16 * i,
            .y = 16 * i + 8,
            .width = 16,
            .height = 16,
            .data = player,
            .flags = ALPHA
        };
    }

    InitVideo();
    InitController();
    InitAudio(AUDIO_SAMPLE_RATE);

    while (true) 
    {
        PollController();
        if (IsButtonPressed(BUTTON_B)) {
            PlaySound(oneup_buffer, 10942);
        }

        if (IsButtonPressed(BUTTON_A)) {
            PlaySound(smw_jump, 7325);
        }

        int dx = IsButtonDown(BUTTON_RIGHT) - IsButtonDown(BUTTON_LEFT);
        int dy = IsButtonDown(BUTTON_DOWN) - IsButtonDown(BUTTON_UP);

        if (IsButtonPressed(BUTTON_X)) {
            sprites[0].flags ^= FLIP_VERTICAL;
        }

        if (IsButtonPressed(BUTTON_Y)) {
            sprites[0].flags ^= FLIP_HORIZONTAL;
        }

        sprites[0].x += dx;
        sprites[0].y += dy;

        WaitForVblank();
    }
}
