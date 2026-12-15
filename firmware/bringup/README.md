# Bring-up test

A bench test for the Fidget board. It is not the final firmware. It checks the display, the dial, both keys and deep sleep, one screen at a time.

## Build and upload

1. Open this folder in VS Code with the PlatformIO extension.
2. Plug the board in over USB-C and click **Upload**.

From a terminal: `pio run -t upload`, then `pio device monitor` for the log (115200 baud).

## Tests

Hold the dial for 0.7 s to move to the next test.

| # | Test | What to look for |
| --- | --- | --- |
| 1 | Inputs | The counters follow the dial and both keys. One full turn of the dial should read about 80 transitions. |
| 2 | Display | A 1-pixel frame is visible on all four edges, "TOP" is at the top, and the bars read red, green, blue. The dial dims the backlight. |
| 3 | Frame rate | Key A runs a short benchmark. The dial scrubs through frames. |
| 4 | Sleep | Key A enters deep sleep. Only holding the dial for about 1 s wakes it. |

## Files

| File | Purpose |
| --- | --- |
| `src/main.cpp` | The four tests. |
| `src/board_pins.h` | Pin map. Matches the PCB in `pcb/`. |
| `src/lgfx_fidget.h` | Display setup for LovyanGFX (ST7789V2, 240 × 280). |
| `partitions_fidget.csv` | Flash layout for the 16 MB XIAO ESP32-S3 Plus. |

## Notes

- The battery voltage reading assumes a 1:2 divider on GPIO10 and has not been checked against a meter.
- The screen has rounded corners, so text is kept away from them.
