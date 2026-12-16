# Fidget firmware

The program that runs on the finished device.

## Build and upload

Open this folder in VS Code with the PlatformIO extension, plug the board in over USB-C and click **Upload**.

From a terminal: `pio run -t upload`.

## Controls

| Action | Result |
| --- | --- |
| Turn the dial | Move, peel |
| Press the dial | Select, pop |
| Key A | Home |
| Key B | Back (drops the piece in Drop Stack) |
| Hold Key B for 3 s | Sleep (wakes to the home menu) |
| Hold Key A for 3 s | Turn off (wakes with the start-up message) |
| Hold the dial for 1 s | Wake |

The device also sleeps after 60 s without input.

## Screens

| Screen | File | What it does |
| --- | --- | --- |
| Home | `src/home.cpp` | Menu. |
| Fruit Peel | `src/peel.cpp` | A peeler shaves strips off a fruit as the dial turns. Each finished fruit plants a seed. |
| Bubble Pop | `src/bubbles.cpp` | Move the ring with the dial and press to pop. |
| Brick Bounce | `src/bricks.cpp` | Brick breaker. The dial moves the paddle, a press launches the ball. |
| Drop Stack | `src/stack.cpp` | Falling-block puzzle. The dial slides, a press rotates, Key B drops. |
| Photos | `src/gallery.cpp`, `src/upload_page.h` | A gallery. A press starts a Wi-Fi network and a web page for adding and removing photos from a phone. |
| Memory Garden | `src/garden.cpp` | One flower for every fruit peeled. |

Other files: `src/main.cpp` (main loop and start-up message), `src/input.cpp` (dial and keys), `src/power.cpp` (sleep), `src/board_pins.h` (pin map), `src/lgfx_fidget.h` (display setup), `partitions_fidget.csv` (flash layout: the program, and about 13 MB for photos).

## Personal settings

Two things are meant to be changed for your own device:

- **Start-up message.** The three lines in `showStartupMessage()` in `src/main.cpp`.
- **Wi-Fi password for the photo page.** `PHOTO_WIFI_PASSWORD` at the top of `src/gallery.cpp`, at least 8 characters.

To keep them out of a public copy of the code, put them in a file called `src/private.h` instead. Git ignores that file, and the firmware uses it when it is there:

```cpp
// src/private.h
#define PHOTO_WIFI_PASSWORD "your password"

#ifdef PRIVATE_STARTUP          // only main.cpp uses this part
static void showStartupMessage() {
  tft.fillScreen(BLACK);
  tft.setFont(&font::heading);
  tft.setTextDatum(middle_center);
  fadeIn("Hello,", 122, 255, 255, 255);
  fadeIn("you.", 154, 255, 204, 0);
  delay(1600);
}
#endif
```

## Fonts

The text uses Fredoka (SIL Open Font License, see `tools/OFL.txt`). `tools/make_fonts.py` turns it into `src/fonts.cpp`.
