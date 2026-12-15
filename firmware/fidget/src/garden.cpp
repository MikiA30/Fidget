// Memory Garden: one flower for every fruit peeled. The count is kept in flash.
// The memories themselves are still to be added.
#include "app.h"
#include <Preferences.h>

static Preferences prefs;
static int seeds = 0;
static const int MAX_SHOWN = 12;

void gardenBegin() {
  prefs.begin("fidget", false);
  seeds = prefs.getInt("seeds", 0);
}

void gardenAddSeed() {
  seeds++;
  prefs.putInt("seeds", seeds);
}

static void drawFlower(int x, int base, float sway) {
  int hx = x + (int)(sinf(sway) * 2), hy = base - 24;
  canvas.fillRect(x - 1, base - 22, 3, 22, LEAF);
  canvas.fillEllipse(x + 6, base - 8, 5, 3, LEAF);
  for (int i = 0; i < 5; i++) {
    float a = i * 1.2566f;
    canvas.fillCircle(hx + (int)(cosf(a) * 7), hy + (int)(sinf(a) * 7), 5, PINK);
  }
  canvas.fillCircle(hx, hy, 4, rgb(255, 210, 80));
}

void gardenDraw() {
  canvas.fillScreen(SOFT);
  label("Memory Garden", 120, 36, &font::heading, INK);
  canvas.fillRoundRect(16, 62, 208, 172, 16, rgb(224, 244, 210));

  if (seeds == 0) {
    label("Nothing planted yet.", 120, 136, &font::small, INK);
    label("Peel a fruit to plant a seed.", 120, 158, &font::small, INK);
    return;
  }
  float t = millis() / 500.0f;
  for (int i = 0; i < min(seeds, MAX_SHOWN); i++)
    drawFlower(45 + (i % 4) * 50, 118 + (i / 4) * 52, t + i);

  char text[32];
  snprintf(text, sizeof(text), seeds == 1 ? "%d seed planted" : "%d seeds planted", seeds);
  label(text, 120, 256, &font::small, INK);
}
