// Home menu: three cards, the dial moves between them.
#include "app.h"

static const char* const NAMES[] = {"Fruit Peel", "Bubble Pop", "Memory Garden"};
static const Screen TARGETS[] = {PEEL, BUBBLES, GARDEN};
static const int COUNT = 3;
static int selected = 0;

void homeEnter() {}

Screen homeUpdate(const Input& in) {
  selected = ((selected + in.turn) % COUNT + COUNT) % COUNT;
  return in.select ? TARGETS[selected] : HOME;
}

static void drawIcon(int item, int x, int y) {
  canvas.fillCircle(x, y, 17, WHITE);
  if (item == 0) {                      // apple
    canvas.fillCircle(x, y + 2, 10, rgb(226, 58, 70));
    canvas.fillEllipse(x + 5, y - 10, 5, 3, LEAF);
  } else if (item == 1) {               // bubble
    canvas.fillCircle(x, y, 11, rgb(255, 170, 205));
    canvas.fillCircle(x - 4, y - 4, 3, WHITE);
  } else {                              // flower
    canvas.fillRect(x - 1, y, 3, 12, LEAF);
    for (int i = 0; i < 5; i++) {
      float a = i * 1.2566f;
      canvas.fillCircle(x + cosf(a) * 6, y - 3 + sinf(a) * 6, 4, PINK);
    }
    canvas.fillCircle(x, y - 3, 3, rgb(255, 210, 80));
  }
}

void homeDraw() {
  canvas.fillScreen(SOFT);
  label("Fidget", 120, 40, &font::title, PINK);
  for (int i = 0; i < COUNT; i++) {
    int y = 76 + i * 60;
    uint16_t card = i == selected ? PINK : WHITE;
    uint16_t text = i == selected ? WHITE : INK;
    canvas.fillRoundRect(24, y, 192, 52, 14, card);
    drawIcon(i, 54, y + 26);
    canvas.setFont(&font::body);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(text);
    canvas.drawString(NAMES[i], 82, y + 26);
  }
}
