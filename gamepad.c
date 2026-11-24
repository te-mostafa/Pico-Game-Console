#include "gamepad.h"

#include "hardware/i2c.h"
#include "pico/stdlib.h"
#include <string.h>

#define I2C_PORT i2c1
#define CONTROLLER_ADDRESS 0x52
#define GPIO_SDA 2
#define GPIO_SCL 3

static uint8_t currInput[6];
static uint8_t prevInput[6];
static bool initialized;
static bool input_valid;

bool InitController(void)
{
    initialized = false;
    input_valid = false;
    memset(currInput, 0xff, sizeof(currInput));
    memcpy(prevInput, currInput, sizeof(prevInput));

    i2c_init(I2C_PORT, 400000);
    gpio_set_function(GPIO_SDA, GPIO_FUNC_I2C);
    gpio_set_function(GPIO_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(GPIO_SDA);
    gpio_pull_up(GPIO_SCL);
    sleep_ms(100);

    const uint8_t init1[] = {0xF0, 0x55};
    const uint8_t init2[] = {0xFB, 0x00};
    if (i2c_write_blocking(I2C_PORT, CONTROLLER_ADDRESS, init1, sizeof(init1), false) != sizeof(init1))
        return false;
    sleep_ms(10);
    if (i2c_write_blocking(I2C_PORT, CONTROLLER_ADDRESS, init2, sizeof(init2), false) != sizeof(init2))
        return false;
    sleep_ms(10);

    initialized = true;
    return true;
}

void PollController(void)
{
    memcpy(prevInput, currInput, sizeof(prevInput));
    input_valid = false;
    if (!initialized)
        return;

    uint8_t command = 0x00;
    uint8_t input[sizeof(currInput)];
    if (i2c_write_blocking(I2C_PORT, CONTROLLER_ADDRESS, &command, 1, false) != 1)
        return;

    sleep_us(200);
    if (i2c_read_blocking(I2C_PORT, CONTROLLER_ADDRESS, input, sizeof(input), false) != sizeof(input))
        return;

    memcpy(currInput, input, sizeof(currInput));
    input_valid = true;
}

static bool button_down(const uint8_t input[6], uint8_t button)
{
    uint8_t byte = button >> 4;
    uint8_t bit = button & 0x0f;
    return byte >= 4 && byte < 6 && bit < 8 && !(input[byte] & (1u << bit));
}

bool IsButtonDown(uint8_t button)
{
    return input_valid && button_down(currInput, button);
}

bool IsButtonPressed(uint8_t button)
{
    return IsButtonDown(button) && !button_down(prevInput, button);
}

int8_t GetLeftStickX(void)
{
    return input_valid ? (int8_t)((currInput[0] & 0x3f) - 31) : 0;
}

int8_t GetLeftStickY(void)
{
    return input_valid ? (int8_t)((currInput[1] & 0x3f) - 31) : 0;
}

int8_t GetRightStickX(void)
{
    uint8_t value = ((currInput[0] & 0xC0) >> 3) |
                    ((currInput[1] & 0xC0) >> 5) |
                    ((currInput[2] & 0x80) >> 7);
    
    return input_valid ? (int8_t)(value - 15) : 0;
}

int8_t GetRightStickY(void)
{
    return input_valid ? (int8_t)((currInput[2] & 0x1f) - 15) : 0;
}