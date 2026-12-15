# Fidget firmware

The program that runs on the finished device. This is a first playable version.

## Build and upload

Open this folder in VS Code with the PlatformIO extension, plug the board in over USB-C and click **Upload**.

## Controls

| Action | Result |
| --- | --- |
| Turn the dial | Move, peel |
| Press the dial | Select, pop |
| Key A | Home (drops the piece in Drop Stack) |
| Key B | Back |
| Hold Key B for 3 s | Sleep (wakes to the home menu) |
| Hold Key A for 3 s | Turn off (wakes with the start-up message) |
| Hold the dial for 1 s | Wake |

The device also sleeps after 60 s without input.

## Screens

| Screen | File | What it does |
| --- | --- | --- |
| Home | `src/home.cpp` | Menu. |
| Fruit Peel | `src/peel.cpp` | A peeler shaves strips off a 3D fruit as the dial turns. Each finished fruit plants a seed. |
| Bubble Pop | `src/bubbles.cpp` | Move the ring with the dial and press to pop. |
| Brick Bounce | `src/bricks.cpp` | Brick breaker. The dial moves the paddle, a press launches the ball. |
| Drop Stack | `src/stack.cpp` | Falling-block puzzle. The dial slides, a press rotates, Key A drops. |
| Memory Garden | `src/garden.cpp` | One flower per seed. Memories are not added yet. |

Other files: `src/main.cpp` (main loop), `src/input.cpp` (dial and keys), `src/power.cpp` (sleep), `src/board_pins.h` (pin map), `src/lgfx_fidget.h` (display setup).

The text uses Fredoka (SIL Open Font License). `tools/make_fonts.py` turns it into `src/fonts.cpp`.
