# Fidget

A pocket-sized fidget toy on a keychain. It has a small colour screen, two mechanical keyboard switches and a clicky dial, on a custom circuit board inside a 3D-printed case. It runs six small games and toys, sleeps instead of switching off, and charges over USB-C.

Fidget was built as a present. Everything needed to make another one is here: the circuit board, the firmware and the case.

<p align="center">
  <img src="docs/images/device-front.jpg" width="26.7%" alt="Fidget from the front: yellow case, screen, two white keys and a black dial">
  <img src="docs/images/device-angle.jpg" width="43.3%" alt="Fidget lying flat, seen from one corner">
  <img src="docs/images/device-back.jpg" width="26%" alt="The black back shell">
</p>

![Start-up, home menu, Bubble Pop and Memory Garden](docs/images/screens.png)

![Fruit Peel at different stages](docs/images/fruit-peel.png)

## What it does

- **Fruit Peel.** Turn the dial and a peeler shaves a strip of skin off a fruit, which then turns to offer the next strip. Turn back and the skin goes on again.
- **Bubble Pop.** Move a ring over a sheet of bubbles and pop them one at a time.
- **Brick Bounce.** A brick breaker with the paddle on the dial, five level layouts that speed up, and capsules that split the ball in three or widen the paddle.
- **Drop Stack.** A falling-block puzzle: slide with the dial, press to rotate, Key B to drop, and full rows vanish.
- **Photos.** A gallery the dial flips through. Pressing the dial starts a private Wi-Fi network and shows QR codes: scan one to join, scan the next to open a page that adds or removes photos. No app needed.
- **Memory Garden.** Every fruit you finish plants a flower, and the garden is remembered when the power is off.
- **Fidget-friendly sleep.** The keys and dial can be clicked and spun while it is asleep without waking it. Only holding the dial for a second turns it on.

## Controls

| Action | Result |
| --- | --- |
| Turn the dial | Move, peel |
| Press the dial | Select, pop |
| Key A (left) | Home |
| Key B (right) | Back (drops the piece in Drop Stack) |
| Hold Key B for 3 s | Sleep |
| Hold Key A for 3 s | Turn off |
| Hold the dial for 1 s | Wake |

## Hardware

![Board, front and back](pcb/board-preview.png)

| Part | Used here |
| --- | --- |
| Microcontroller | Seeed XIAO ESP32-S3 Plus (16 MB flash, 8 MB PSRAM, built-in LiPo charger) |
| Display | Waveshare 1.69" IPS LCD module, ST7789V2, 240 × 280, SPI |
| Keys | 2 × Gateron Smoothie switches (MX footprint) with 1U keycaps |
| Dial | EC11-style rotary encoder with push button |
| Battery | 500 mAh LiPo, charged over USB-C |
| Board | Custom 2-layer PCB, 50 × 96 mm, designed in KiCad |
| Case | 3D-printed in PLA, 55.6 × 103.8 × 28 mm, modelled in CadQuery |

The board is through-hole only, with no resistors or capacitors to fit. The inputs use the chip's internal pull-ups, and the XIAO handles charging and regulation. That keeps it easy to solder by hand and leaves very little to go wrong.

Before ordering, the layout was printed at 1:1 on paper and the real parts were pushed through it. That test led to revision B: a larger board with the keys further apart. Details are in [`pcb/`](pcb/README.md).

<p align="center">
  <img src="docs/images/board-front.jpg" width="38%" alt="The soldered board from the front, with the screen, keys and dial fitted">
  <img src="docs/images/board-back.jpg" width="38%" alt="The soldered board from the back, with the XIAO and the battery lead">
</p>

The soldered board on the bench, before it went into the case. Its screen shows an early version of Fruit Peel.

## Case

Two shells snap together around the board with no screws: the front shell has six small catches on its lip, and the back shell's side walls are thin enough to spring over them. One M4 screw through the corner carries the keyring. Four printed pegs go through the board's mounting holes, and a small printed spacer holds the screen up against the front. The knob comes in three fits, because a push fit on a 6 mm shaft depends on the printer.

<p align="center">
  <img src="docs/images/device-open.jpg" width="48%" alt="The case opened: the battery sits in the back shell, the board and screen stay in the front shell">
</p>

The case is a Python script ([`case/cad/fidget_case.py`](case/cad/fidget_case.py)), so every dimension can be changed and the parts rebuilt. A second script places stand-ins for the real components inside the model and checks that nothing collides. The first print popped open and its knob jammed, so the catches, the depth of the back shell and the knob were reworked over two more rounds. The files here are the ones the finished device uses. Print files and assembly steps are in [`case/`](case/README.md).

![CAD render of the case, closed and taken apart](docs/images/case.png)

## Firmware

Written in C++ with PlatformIO, the Arduino-ESP32 core and LovyanGFX. The code is in [`firmware/fidget/`](firmware/fidget/).

- **Drawing.** Each frame is drawn into an off-screen buffer and sent to the display in one go, about 30 times a second, so nothing flickers.
- **Fruit.** Each fruit is an outline spun round its core, shaded in flat bands of colour for a cartoon look. The peel comes off in ten strips, six dial clicks each, and the fruit turns between strips.
- **Dial.** Both encoder pins interrupt on every edge, and a 16-entry table turns each change into a step forward, a step back, or nothing. Contact bounce cancels itself out without any filtering parts.
- **Sleep.** The device uses deep sleep instead of a power switch. A tap on the dial wakes the chip for a moment, but it goes back to sleep with the screen off unless the dial is still held a second later.
- **Photos.** The device becomes a Wi-Fi access point with a small web page. The phone shrinks each photo to the screen's size before sending it, and the photos are stored in the chip's flash.
- **Text.** The typeface is Fredoka, converted to bitmap fonts by a small script.

[`firmware/bringup/`](firmware/bringup/) is a separate test program for a freshly soldered board. It checks the display, dial, keys and sleep one screen at a time.

## Build your own

### Parts

| Part | Notes |
| --- | --- |
| Circuit board | Order from the Gerber zip in [`pcb/`](pcb/). |
| Seeed XIAO ESP32-S3 Plus | The version without pre-soldered pins, with two 7-pin headers. Its antenna comes in the box and is needed for Photos. |
| Waveshare 1.69" LCD module | 240 × 280, ST7789V2, with its 8-wire cable. |
| 2 × MX-style key switches | Gateron Smoothie here. Any MX-footprint switch fits the board. |
| 2 × 1U keycaps | About 18 mm square. |
| EC11-style rotary encoder | With push button, 6 mm D-shaped shaft, about 15 mm long. |
| 500 mAh LiPo battery | 29 × 36 × 4.75 mm with a JST-PH plug (Adafruit 1578 here). |
| JST-PH 2-pin cable | The socket for the battery's plug (Adafruit 3814 here). |
| M4 × 25 countersunk screw and M4 nut | For the keyring corner. |
| Split ring | About 25 mm. |
| Filament | Roughly 25 g for the front and 30 g for the back, knobs and spacer. |

You also need a soldering iron, a multimeter and a USB-C cable. Check which way round the battery's plug is wired before connecting it: brands differ.

### Steps

1. Order the board and solder it, following [`docs/ASSEMBLY.md`](docs/ASSEMBLY.md).
2. Open `firmware/bringup` in VS Code with PlatformIO, upload it and run through the tests.
3. Open `firmware/fidget` and upload the real thing.
4. Print the case and put it together, following [`case/README.md`](case/README.md).

### Make it yours

- **Start-up message.** Three lines of text in `firmware/fidget/src/main.cpp`. The first Fidget carried a personal greeting there. A message you would rather keep to yourself can go in a file that stays out of git: see the [firmware notes](firmware/fidget/README.md#personal-settings).
- **Lettering on the case.** `FRONT_TEXT` and `BACK_TEXT` at the top of `case/cad/fidget_case.py`.
- **Wi-Fi password for the photo page.** One line at the top of `firmware/fidget/src/gallery.cpp`.

## Repository layout

| Folder | Contents |
| --- | --- |
| `firmware/fidget/` | The main program. |
| `firmware/bringup/` | Board test program. |
| `pcb/` | KiCad project, schematic PDF and manufactured Gerber files. |
| `case/` | Print files, the CadQuery model and its fit check. |
| `docs/` | Soldering guide and images. |

## Credits

- Fruit Peel was inspired by a video of Zongze Chen's ESP32-S3 dial toy, which animates kitchen tasks as its dial turns. Only the idea is shared: the game and its drawings here were made from scratch.
- The typeface is [Fredoka](https://github.com/hafontia/Fredoka-One), under the SIL Open Font License.
- The display is driven by [LovyanGFX](https://github.com/lovyan03/LovyanGFX).

## Licence

The code, board design and case design in this repository are released under the [MIT licence](LICENSE). The Fredoka font files keep their own licence, which sits beside them.
