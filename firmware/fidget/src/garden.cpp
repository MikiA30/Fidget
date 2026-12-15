// Memory Garden: a night garden with one flower for every fruit peeled.
// The count is kept in flash. The memories themselves are still to be added.
#include "app.h"
#include <Preferences.h>

static Preferences prefs;
static int seeds = 0;
static const int MAX_SHOWN = 12;
static uint32_t enteredAt = 0;

void gardenBegin() {
  prefs.begin("fidget", false);
  seeds = prefs.getInt("seeds", 0);
}

void gardenEnter() {
  enteredAt = millis();
}

void gardenAddSeed() {
  seeds++;
  prefs.putInt("seeds", seeds);
}

// `grown` runs from 0 (just a shoot) to 1 (in full flower)
static void drawFlower(int x, int base, float sway, float grown) {
  int height = (int)(26 * grown);
  int hx = x + (int)(sinf(sway) * 2), hy = base - height;
  canvas.fillRect(x - 1, hy, 3, height, LEAF);
  if (grown > 0.5f) canvas.fillEllipse(x + 6, base - 8, 5, 3, LEAF);
  if (grown < 0.7f) return;
  int petal = (int)(6 * (grown - 0.7f) / 0.3f);
  for (int i = 0; i < 5; i++) {
    float a = i * 1.2566f + sway * 0.2f;
    canvas.fillCircle(hx + (int)(cosf(a) * 7), hy + (int)(sinf(a) * 7), petal, YELLOW);
  }
  canvas.fillCircle(hx, hy, petal * 2 / 3, WHITE);
}

void gardenDraw() {
  uint32_t now = millis();
  canvas.fillScreen(BLACK);
  starsDraw();
  label("Memory Garden", 120, 36, &font::heading, YELLOW);
  canvas.fillEllipse(120, 262, 150, 34, rgb(30, 44, 24));                 // the ground

  if (seeds == 0) {
    label("Nothing planted yet.", 120, 130, &font::small, WHITE);
    label("Peel a fruit to plant a seed.", 120, 152, &font::small, GREY);
    return;
  }
  // Flowers come up one after another each time the garden is opened
  for (int i = 0; i < min(seeds, MAX_SHOWN); i++) {
    float grown = constrain(((int)(now - enteredAt) - i * 120) / 600.0f, 0.0f, 1.0f);
    drawFlower(45 + (i % 4) * 50, 112 + (i / 4) * 52, now / 500.0f + i, grown);
  }
  char text[32];
  snprintf(text, sizeof(text), seeds == 1 ? "%d seed planted" : "%d seeds planted", seeds);
  label(text, 120, 254, &font::small, WHITE);
}
