# Raspberry Pi Pico Game Console

A Raspberry Pi Pico system with a port of Tetris included. It features:

- VGA video output, 8-bit BGR233 color data, 640 x 480 at 60Hz
- PWM audio at 22Khz, 8-bit, mono PCM, with a mixer for 8 simultaneous sounds
- Wii classic controller compatibility through I2C

## Circuit Schematic

![Circuit Schematic](images/pico_schematic.png)

## Build Instructions

- Clone the project and open inside Visual Studio Code
- Download the Pico SDK extenstion
- Click 'Compile Project'

You can then flash the firmware by holding the BOOTSEL button on your Pico devboard while plugging it to your PC to put it into BOOTSEL mode. Click 'Run Project (USB)' to flash the program.

### VGA Video
The VGA signal is driven by PIO using three state machines (H-Sync, V-Sync, RGB). The RGB data is driven by GPIO pins 8 - 15. H-Sync is pin 16, V-Sync is pin 17. The video data is generated per-scanline rather than a full framebuffer, saving a significant amount of RAM. There are two buffers that hold a screen-width of pixels, one being written by the CPU, and the other being output by the DMA. When the signal is in the active part, the V-Sync PIO fires an interrupt where the two line buffers swap.

VGA is an analog display interface, so a DAC is used to convert digital color data into an analog voltage using binary weighted resistors. These resistors use standard E24 values. The thevenin resistance at the input is 1/( 1/510 + 1/1100 + 1/2200) = 300 Ohms. VGA monitors have an impedence of 75 ohms. RGB signals range from 0 V to 0.7 V. The DAC outputs a max voltage of 3.3 * 75 / (75 + 300) = 0.66 V. I tried different resistor values that push the max voltage past 0.73 V but my monitor is particularly sensitive so I got no signal.

### Audio
The sound effects and music are 8-bit 22050Hz samples. The RP2350 does not have a DAC so the audio is sent to the PWM on GPIO 28. The GPIO is connected to a low pass filter to cut out the high frequency carrier signal of the PWM.

The Tetris music is made by [Eddie Burke](https://www.youtube.com/eddieburke)

### Controller
The game supports the Wii Classic Controller as input. You can use a breakout board and stick the wires directly into the controller port.

