# Fidget

A pocket-sized fidget toy on a keychain. It has a small colour screen, two mechanical keyboard switches and a clicky dial, and it runs for days on a small rechargeable battery. It is built on a custom circuit board, soldered by hand, and was made as a gift for a friend.

![Start-up, home menu, Bubble Pop and Memory Garden](docs/images/screens.png)

![Fruit Peel at different stages](docs/images/fruit-peel.png)

## What it does

- **Fruit Peel.** Turn the dial and a peeler shaves a strip of skin off a 3D fruit, which then turns to offer the next strip. Turn back and the skin goes on again.
- **Bubble Pop.** Move a ring over a sheet of bubbles and pop them one at a time.
- **Brick Bounce.** A brick breaker with the paddle on the dial, five level layouts that speed up, and capsules that split the ball in three or widen the paddle.
- **Drop Stack.** A falling-block puzzle: slide with the dial, press to rotate, Key B to drop, and full rows vanish.
- **Photos.** A gallery the dial flips through. Pressing the dial starts a private Wi-Fi network and shows QR codes: scan one to join, scan the next to open a page that adds or removes photos. No app needed.
- **Memory Garden.** Every fruit you finish plants a flower, and the garden is remembered when the power is off.
- **Fidget-friendly sleep.** The keys and dial can be clicked and spun while it is asleep without waking it. Only holding the dial for a second turns it on.

## Hardware

![Board, front and back](pcb/board-preview.png)

| Part | Used here |
| --- | --- |
| Microcontroller | Seeed XIAO ESP32-S3 Plus (16 MB flash, 8 MB PSRAM, built-in LiPo charger) |
| Display | Waveshare 1.69" IPS LCD, ST7789V2, 240 × 280, SPI |
| Keys | 2 × Gateron Smoothie switches (MX footprint) |
| Dial | EC11 rotary encoder with push button |
| Battery | 500 mAh LiPo, charged over USB-C |
| Board | Custom 2-layer PCB, 50 × 96 mm, designed in KiCad |

The board is through-hole only, with no resistors or capacitors to fit. The inputs use the chip's internal pull-ups, and the XIAO handles charging and regulation. That keeps it easy to solder by hand and leaves very little to go wrong.

Before ordering, the layout was printed at 1:1 on paper and the real parts were pushed through it. That test led to revision B: a larger board with the keys further apart. Details are in [`pcb/`](pcb/README.md), and the build steps are in [`docs/ASSEMBLY.md`](docs/ASSEMBLY.md).

## Firmware

Written in C++ with PlatformIO, the Arduino-ESP32 core and LovyanGFX. The code is in [`firmware/fidget/`](firmware/fidget/).

- **Drawing.** Each frame is drawn into an off-screen buffer and sent to the display in one go, about 30 times a second, so nothing flickers.
- **3D fruit.** The sphere is worked out once: for every pixel, which point on the fruit it shows and how brightly that point is lit. Each frame then only has to decide whether that point is still covered by peel, which is a few integer operations per pixel. The shading is cut into flat bands for a cartoon look.
- **Dial.** Both encoder pins interrupt on every edge, and a 16-entry table turns each change into a step forward, a step back, or nothing. Contact bounce cancels itself out without any filtering parts.
- **Sleep.** The device uses deep sleep instead of a power switch. A tap on the dial wakes the chip for a moment, but it goes back to sleep with the screen off unless the dial is still held a second later.
- **Text.** The typeface is Fredoka, converted to bitmap fonts by a small script.

[`firmware/bringup/`](firmware/bringup/) is a separate test program for a freshly soldered board. It checks the display, dial, keys and sleep one screen at a time.

## Controls

| Action | Result |
| --- | --- |
| Turn the dial | Move, peel |
| Press the dial | Select, pop |
| Key A | Home |
| Key B | Back (drops the piece in Drop Stack) |
| Hold Key B for 3 s | Sleep |
| Hold Key A for 3 s | Turn off |
| Hold the dial for 1 s | Wake |

## Build it

1. Order the board from the Gerber files in [`pcb/`](pcb/) and solder it following [`docs/ASSEMBLY.md`](docs/ASSEMBLY.md).
2. Open `firmware/bringup` in VS Code with PlatformIO, upload it and run through the tests.
3. Open `firmware/fidget` and upload the real thing.

## Repository layout

| Folder | Contents |
| --- | --- |
| `firmware/fidget/` | The main program. |
| `firmware/bringup/` | Board test program. |
| `pcb/` | KiCad project, schematic PDF and manufactured Gerber files. |
| `docs/` | Assembly guide and images. |

## Status

- [x] Board revision B designed, manufactured and assembled
- [x] Bench tests passed over USB
- [x] First playable firmware
- [x] Runs on battery
- [x] Photos tested on the device
- [ ] 3D-printed case
- [ ] Memory Garden content
