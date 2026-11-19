#ifndef GAMEPAD_H
#define GAMEPAD_H

#include <stdint.h>
#include <stdbool.h>

// Bits 7 - 4: Byte value
// Bits 3 - 0: Zero-based bit index (buttons are active-low).
#define BUTTON_UP    0x50
#define BUTTON_DOWN  0x46
#define BUTTON_LEFT  0x51
#define BUTTON_RIGHT 0x47
#define BUTTON_A     0x54
#define BUTTON_B     0x56
#define BUTTON_X     0x53
#define BUTTON_Y     0x55
#define BUTTON_L     0x45
#define BUTTON_R     0x41
#define BUTTON_ZL    0x57
#define BUTTON_ZR    0x52
#define BUTTON_PLUS  0x42
#define BUTTON_MINUS 0x44
#define BUTTON_HOME  0x43

bool InitController(void);
// Poll once per frame before querying buttons or the stick.
// Failed polls report no input and preserve the last successful button state.
void PollController(void);
bool IsButtonDown(uint8_t button);
bool IsButtonPressed(uint8_t button); // Button was just pressed this frame
int8_t GetLeftStickX(void); // Centered at zero; returns zero on a failed poll.
int8_t GetLeftStickY(void); // Centered at zero; returns zero on a failed poll.
int8_t GetRightStickX(void); // Centered at zero; returns zero on a failed poll.
int8_t GetRightStickY(void); // Centered at zero; returns zero on a failed poll.

#endif
