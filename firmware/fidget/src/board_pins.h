// Pin assignments for the Fidget board (Seeed XIAO ESP32-S3 Plus on the rev B PCB).
// GPIO numbers are from the Seeed wiki pin table:
// https://wiki.seeedstudio.com/xiao_esp32s3_getting_started
#pragma once

// Display (SPI, write-only)
#define PIN_LCD_SCLK   7   // D8
#define PIN_LCD_MOSI   9   // D10
#define PIN_LCD_CS    43   // D6
#define PIN_LCD_DC    44   // D7
#define PIN_LCD_RST    3   // D2
#define PIN_LCD_BL     8   // D9, PWM backlight

// Inputs are active low and use the chip's internal pull-ups
#define PIN_ENC_A      1   // D0
#define PIN_ENC_B      2   // D1
#define PIN_ENC_SW     4   // D3, also the deep-sleep wake pin
#define PIN_KEY_A      5   // D4
#define PIN_KEY_B      6   // D5

// Battery sense: Seeed labels GPIO10 "ADC_BAT", but it is only a pad under the XIAO.
// Nothing on the board connects it to the battery (it reads 0 V), so there is no battery level.
#define PIN_BAT_ADC   10

// Waveshare 1.69" ST7789V2: a 240 x 280 panel on a 240 x 320 controller,
// so the visible area starts 20 rows down.
#define LCD_WIDTH      240
#define LCD_HEIGHT     280
#define LCD_OFFSET_Y    20
#define LCD_SPI_HZ  40000000

// Encoder edges per click of the dial (most EC11 encoders give 4)
#define ENC_STEPS_PER_CLICK 4
