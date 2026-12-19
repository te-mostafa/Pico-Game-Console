
#include <string.h>

#include "pico/stdlib.h"
#include "pico/rand.h"
#include "hardware/clocks.h"
#include "hardware/sync.h"

#include "video/video.h"
#include "draw.h"
#include "audio/audio.h"
#include "gamepad/gamepad.h"

#include "font.h"

#include "beep.h"
#include "hit.h"
#include "lineclear.h"
#include "music.h"

_Static_assert(GRID_ROWS * GRID_COLS <= MAX_SPRITES, "Grid exceeds sprite capacity");

// Index 0 is the empty board. Indices 1-7 are the piece IDs.
static const uint8_t colors[] = {0x49, 0xF2, 0x3F, 0x72, 0x0F, 0xC5, 0x27, 0x80};
static uint8_t grid[GRID_ROWS][GRID_COLS];
static uint8_t shuffled_pieces[] = {0, 1, 2, 3, 4, 5, 6};
enum { GLYPH_W = 12, GLYPH_H = 18, FONT_WIDTH = 120, COLS = FONT_WIDTH / GLYPH_W, SCORE_DIGITS = 6 };
static Sprite *score_digits;

const int tetrominoes[7][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0},  // I
    {0, 0, 0, 0, 0, 2, 2, 0, 0, 2, 2, 0, 0, 0, 0, 0},  // O
    {0, 0, 0, 0, 0, 0, 3, 3, 0, 3, 3, 0, 0, 0, 0, 0},  // S
    {0, 0, 0, 0, 4, 4, 0, 0, 0, 4, 4, 0, 0, 0, 0, 0},  // Z
    {0, 0, 0, 0, 0, 5, 0, 0, 5, 5, 5, 0, 0, 0, 0, 0},  // T
    {0, 0, 0, 0, 6, 0, 0, 0, 6, 6, 6, 0, 0, 0, 0, 0},  // L
    {0, 0, 0, 0, 0, 0, 0, 7, 0, 7, 7, 7, 0, 0, 0, 0}   // J
};

#define BASE_SPEED 500

uint32_t score = 0;
uint32_t speed = BASE_SPEED;
bool gameOver = false;
int currTetrominoIdx;
int tetrominoCounter = 0;
int currRotation = 0;
int currX;
int currY = 0;

bool validPos(int tetromino, int rotation, int posX, int posY);
int rotate(int x, int y, int rotation);
void reset_game();

static void draw_score_text(void)
{
    uint32_t value = score;
    for (int i = SCORE_DIGITS - 1; i >= 0; --i) {
        score_digits[i].data = font + (value % 10) * GLYPH_W;
        value /= 10;
    }
}

static void draw_game_over(void)
{
    const char label[] = "GAME OVER";

    for (int i = 0; label[i]; i++) {

        int letter = label[i];
        letter = (letter == ' ') ? 26 : letter - 'A';
        int srcX = (letter % COLS) * GLYPH_W;
        int srcY = (1 + letter / COLS) * GLYPH_H;
        sprites[sprite_count++] = (Sprite){
            .x = 230 + i * GLYPH_W,
            .y = 200,
            .width = GLYPH_W,
            .height = GLYPH_H,
            .data = font + srcY * FONT_WIDTH + srcX,
            .stride = FONT_WIDTH,
        };
    }

    const char label2[] = "PRESS B TO RESTART";

    for (int i = 0; label2[i]; i++) {

        int letter = label2[i];
        letter = (letter == ' ') ? 26 : letter - 'A';
        int srcX = (letter % COLS) * GLYPH_W;
        int srcY = (1 + letter / COLS) * GLYPH_H;
        sprites[sprite_count++] = (Sprite){
            .x = 180 + i * GLYPH_W,
            .y = 300,
            .width = GLYPH_W,
            .height = GLYPH_H,
            .data = font + srcY * FONT_WIDTH + srcX,
            .stride = FONT_WIDTH,
        };
    }
}

static void init_score(void)
{
    memset(sprites, sprite_count, sizeof(sprites[0]));
    sprite_count = 0;
    const char label[] = "SCORE";

    for (int i = 0; label[i]; ++i) {
        // The first row holds digits
        int letter = label[i] - 'A';
        int srcX = (letter % COLS) * GLYPH_W;
        int srcY = (1 + letter / COLS) * GLYPH_H;
        sprites[sprite_count++] = (Sprite){
            .x = 435 + i * GLYPH_W,
            .y = 300,
            .width = GLYPH_W,
            .height = GLYPH_H,
            .data = font + srcY * FONT_WIDTH + srcX,
            .stride = FONT_WIDTH,
        };
    }

    score_digits = &sprites[sprite_count];
    for (int i = 0; i < SCORE_DIGITS; ++i) {
        sprites[sprite_count++] = (Sprite){
            .x = 435 + i * GLYPH_W,
            .y = 318,
            .width = GLYPH_W,
            .height = GLYPH_H,
            .data = font,
            .flags = ALPHA,
            .stride = FONT_WIDTH,
        };
    }

    draw_score_text();
}

static void draw_grid(void)
{
    for (int y = 0; y < GRID_ROWS; ++y)
        for (int x = 0; x < GRID_COLS; ++x)
            cell_colors[y][x] = colors[grid[y][x]];

    if (gameOver) return;
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            int id = tetrominoes[currTetrominoIdx][rotate(x, y, currRotation)];
            if (id) cell_colors[currY + y][currX + x] = colors[id];
        }
    }
}

void shuffle_list()
{
    for (int i = 6; i > 0; i--) {
        int j = get_rand_32() % (i + 1);
        int temp = shuffled_pieces[j];
        shuffled_pieces[j] = shuffled_pieces[i];
        shuffled_pieces[i] = temp;
    }
}

void newTetromino() {

    if (tetrominoCounter >= 7) {
        tetrominoCounter = 0;
        shuffle_list();
    }
    
    currTetrominoIdx = shuffled_pieces[tetrominoCounter];
    tetrominoCounter++;
    currRotation = 0;
    currX = (GRID_COLS - 4) / 2;
    currY = 0;
    gameOver = !validPos(currTetrominoIdx, currRotation, currX, currY);
}

bool validPos(int tetromino, int rotation, int posX, int posY) {
    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            int index = rotate(x, y, rotation);
            if (tetrominoes[tetromino][index] == 0) {
                continue;
            }

            int arenaX = x + posX;
            int arenaY = y + posY;
            if (arenaX < 0 || arenaX >= GRID_COLS || arenaY < 0 || arenaY >= GRID_ROWS) {
                return false;
            }

            if (grid[arenaY][arenaX] != 0) {
                return false;
            }
        }
    }

    return true;
}

int rotate(int x, int y, int rotation) {
    switch (rotation % 4) {
    case 0:
        return x + y * 4;
    case 1:
        return 12 + y - (x * 4);
    case 2:
        return 15 - (y * 4) - x;
    case 3:
        return 3 - y + (x * 4);
    default:
        return 0;
    }
}

bool moveDown() {
    if (validPos(currTetrominoIdx, currRotation, currX, currY + 1)) {
        currY++;
        return true;
    }

    return false;
}

void addToArena() {
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            int index = rotate(x, y, currRotation);
            int id = tetrominoes[currTetrominoIdx][index];
            if (id == 0) {
                continue;
            }

            int arenaX = currX + x;
            int arenaY = currY + y;
            grid[arenaY][arenaX] = id;
        }
    }
}

void checkLines() {
    int clearedLines = 0;

    for (int y = GRID_ROWS - 1; y >= 0; y--) {
        bool lineFull = true;
        for (int x = 0; x < GRID_COLS; x++) {
            if (grid[y][x] == 0) {
                lineFull = false;
                break;
            }
        }

        if (!lineFull) {
            continue;
        }

        clearedLines++;
        for (int yy = y; yy > 0; yy--) {
            for (int xx = 0; xx < GRID_COLS; xx++) {
                grid[yy][xx] = grid[yy - 1][xx];
            }
        }

        memset(grid[0], 0, sizeof(grid[0]));
        y++;
    }

    if (clearedLines > 0) {
        score += 100 * clearedLines;
        draw_score_text();
        PlaySound(lineClear, count_of(lineClear));
        speed = MAX(BASE_SPEED - 50 * (score / 1000), 50);
    }
}

void handle_input()
{
    if (IsButtonPressed(BUTTON_LEFT)) {
        if (validPos(currTetrominoIdx, currRotation, currX - 1, currY)) {
            currX--;
            PlaySound(beep, count_of(beep));
        }
    }
    
    if (IsButtonPressed(BUTTON_RIGHT)) {
        if (validPos(currTetrominoIdx, currRotation, currX + 1, currY)) {
            currX++;
            PlaySound(beep, count_of(beep));
        }
    }

    if (IsButtonPressed(BUTTON_A)) {
        if (validPos(currTetrominoIdx, (currRotation + 1) % 4, currX, currY)) {
            currRotation = (currRotation + 1) % 4;
            PlaySound(beep, count_of(beep));
        }
    }

    if (IsButtonPressed(BUTTON_DOWN)) {
        int y = currY;
        while (validPos(currTetrominoIdx, currRotation, currX, y)) {
            currY = y;
            y += 1;
        }
    }

    if (gameOver && IsButtonPressed(BUTTON_B)) {
        reset_game();
    }
}

void reset_game()
{
    score = 0;
    speed = BASE_SPEED;
    gameOver = false;
    currTetrominoIdx = 0;
    tetrominoCounter = 0;
    currRotation = 0;
    currX = 0;
    currY = 0;
    init_score();
    memset(grid, 0, sizeof(grid));
    shuffle_list();
    newTetromino();
    draw_grid();
}

int main()
{
    set_sys_clock_khz(126000, true);
    
    stdio_init_all();

    reset_game();
    draw_grid();

    InitVideo();
    InitController();
    InitAudio(AUDIO_SAMPLE_RATE);

    uint32_t last_time = to_ms_since_boot(get_absolute_time());

    SetMusic(Tetris_Type_B_VGM_Remix_Eddie_Burke, count_of(Tetris_Type_B_VGM_Remix_Eddie_Burke));

    while (true) 
    {
        uint32_t curr_time = to_ms_since_boot(get_absolute_time()); 
        uint32_t elapsed = curr_time - last_time;

        if (!gameOver && elapsed >= speed)
        {
            if (!moveDown()) {
                addToArena();
                checkLines();
                newTetromino();
                PlaySound(hit, count_of(hit));
            }

            if (gameOver) {
                draw_game_over();
            }

            last_time = curr_time;
        }


        PollController();

        handle_input();
        draw_grid();

        WaitForVblank();
    }
}
