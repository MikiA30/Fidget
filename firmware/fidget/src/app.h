// Shared declarations: the display, colours, input and the four screens.
#pragma once
#include <Arduino.h>
#include "board_pins.h"
#include "lgfx_fidget.h"

extern LGFX_Fidget tft;
extern LGFX_Sprite canvas;    // every frame is drawn here first, then pushed to the display

// Colours are RGB565. Keep them typed as uint16_t: LovyanGFX reads a plain int as RGB888.
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
constexpr uint16_t PINK  = rgb(255, 106, 180);
constexpr uint16_t SOFT  = rgb(255, 236, 244);   // background
constexpr uint16_t INK   = rgb(40, 36, 40);
constexpr uint16_t WHITE = 0xFFFF;
constexpr uint16_t LEAF  = rgb(96, 180, 90);

// What the player did since the last frame
struct Input {
  int turn = 0;          // dial clicks, + is clockwise
  bool select = false;   // dial pressed
  bool home = false;     // Key A tapped
  bool back = false;     // Key B tapped
  uint32_t holdA = 0;    // how long each key has been held, in ms
  uint32_t holdB = 0;
  bool any = false;
};

void inputBegin();
Input inputRead();

// Returns true after a sleep, false after power-on or a full turn-off.
bool powerBegin();
void powerSleep(bool turnOff);

// Fredoka in four sizes (see fonts.cpp)
namespace font { extern const lgfx::GFXfont small, body, heading, title; }

// Small helpers shared by the screens
void label(const char* text, int x, int y, const lgfx::IFont* face, uint16_t colour);
void burst(int x, int y, uint16_t colour, int count);
void particlesDraw();

enum Screen { HOME, PEEL, BUBBLES, GARDEN };

void homeEnter();
Screen homeUpdate(const Input& in);   // returns the screen to open, or HOME to stay
void homeDraw();

void peelEnter();
void peelUpdate(const Input& in);
void peelDraw();

void bubblesEnter();
void bubblesUpdate(const Input& in);
void bubblesDraw();

void gardenBegin();
void gardenAddSeed();
void gardenDraw();
