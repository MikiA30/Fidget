# Fidget

A pocket-sized fidget toy on a keychain: a small colour screen, two mechanical keys and a clicky dial, running on a rechargeable battery.

![Board, front and back](pcb/board-preview.png)

## Hardware

| Part | Used here |
| --- | --- |
| Microcontroller | Seeed XIAO ESP32-S3 Plus |
| Display | Waveshare 1.69" LCD, ST7789V2, 240 × 280 |
| Keys | 2 × Gateron Smoothie (MX style) |
| Dial | EC11 rotary encoder with push button |
| Battery | 500 mAh LiPo (Adafruit 1578), charged over USB-C by the XIAO |
| Board | Custom 2-layer PCB, 50 × 96 mm, through-hole only |

## Repository layout

| Folder | Contents |
| --- | --- |
| `firmware/fidget/` | The main program: home menu, Fruit Peel, Bubble Pop, Memory Garden. |
| `firmware/bringup/` | Test program for a freshly built board. |
| `pcb/` | KiCad project, schematic PDF and the Gerber files that were manufactured. |
| `docs/` | Assembly guide. |

## Status

- Board rev B is built and passes the bench tests over USB.
- The main firmware is a first playable version.
- Still to do: battery test, the printed case, and the Memory Garden content.

## Controls

| Action | Result |
| --- | --- |
| Turn the dial | Move / play |
| Press the dial | Select |
| Key A | Home |
| Key B | Back |
| Hold Key B for 3 s | Sleep |
| Hold Key A for 3 s | Turn off |
| Hold the dial for 1 s | Wake |
