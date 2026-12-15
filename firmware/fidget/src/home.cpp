// Home menu: a carousel. The dial slides the games past and the one in the middle opens.
#include "app.h"

static const char* const NAMES[] = {"Fruit Peel", "Bubble Pop", "Brick Bounce", "Drop Stack", "Memory Garden"};
static const Screen TARGETS[] = {PEEL, BUBBLES, BRICKS, STACK, GARDEN};
static const int COUNT = 5;
static const int SPACING = 130;      // distance between neighbours
static int selected = 0;             // keeps counting past the ends, so the carousel wraps
static float position = 0;           // where the carousel is now, chasing `selected`

static int wrap(int i) { return ((i % COUNT) + COUNT) % COUNT; }

void homeEnter() {}

Screen homeUpdate(const Input& in) {
  selected += in.turn;
  return in.select ? TARGETS[wrap(selected)] : HOME;
}

// Each icon is drawn around (x, y) at a size where 1.0 is full size
static void drawIcon(int item, int x, int y, float size) {
  auto s = [size](float v) { return (int)(v * size); };
  if (item == 0) {                      // apple
    canvas.fillRoundRect(x - s(2), y - s(44), s(5) + 1, s(16), 2, rgb(124, 84, 52));
    canvas.fillEllipse(x + s(14), y - s(36), s(12), s(6), LEAF);
    canvas.fillCircle(x, y, s(32), rgb(132, 26, 34));
    canvas.fillCircle(x - s(3), y - s(3), s(28), rgb(220, 44, 58));
    canvas.fillCircle(x - s(12), y - s(12), s(8), rgb(240, 120, 128));
  } else if (item == 1) {               // bubbles
    static const int8_t SPOT[][3] = {{-12, 8, 24}, {18, -14, 15}, {20, 20, 10}};
    for (auto& b : SPOT) {
      canvas.fillCircle(x + s(b[0]), y + s(b[1]), s(b[2]), YELLOW);
      canvas.fillCircle(x + s(b[0] - b[2] / 3), y + s(b[1] - b[2] / 3), s(b[2] / 4) + 1, WHITE);
    }
  } else if (item == 2) {               // bricks, ball and paddle
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 3; c++)
        canvas.fillRoundRect(x + s(-34 + c * 24), y + s(-34 + r * 13), s(20) + 1, s(9) + 1, 2, (r + c) % 3 == 0 ? WHITE : YELLOW);
    canvas.fillCircle(x + s(8), y + s(14), s(5) + 1, WHITE);
    canvas.fillRoundRect(x - s(20), y + s(30), s(40), s(7) + 1, 2, WHITE);
  } else if (item == 3) {               // stacked blocks
    static const int8_t BLOCK[][3] = {{-2, 1, 0}, {-1, 1, 0}, {0, 1, 1}, {1, 1, 1}, {0, 0, 1}, {-1, 0, 0}, {0, -2, 0}, {1, -2, 0}, {1, -1, 0}};
    for (auto& b : BLOCK)
      canvas.fillRoundRect(x + s(b[0] * 17), y + s(b[1] * 17 - 4), s(15) + 1, s(15) + 1, 2, b[2] ? WHITE : YELLOW);
  } else {                              // flower
    canvas.fillRect(x - 1, y, 3, s(36), LEAF);
    canvas.fillEllipse(x + s(10), y + s(22), s(9), s(4), LEAF);
    for (int i = 0; i < 6; i++) {
      float a = i * 1.0472f + millis() / 1500.0f;
      canvas.fillCircle(x + (int)(cosf(a) * s(17)), y - s(8) + (int)(sinf(a) * s(17)), s(10), YELLOW);
    }
    canvas.fillCircle(x, y - s(8), s(9), WHITE);
  }
}

void homeDraw() {
  position += (selected - position) * 0.25f;
  float t = millis() / 1000.0f;

  canvas.fillScreen(BLACK);
  starsDraw();
  label("Fidget", 120, 34, &font::body, YELLOW);

  // Three arcs circling the middle slot
  for (int i = 0; i < 3; i++) {
    float start = fmodf(t * 40 + i * 120, 360);
    canvas.fillArc(120, 128, 58, 55, start, start + 70, i == 0 ? YELLOW : AMBER);
  }

  int nearest = (int)floorf(position + 0.5f);
  for (int k = nearest - 1; k <= nearest + 1; k++) {
    float offset = k - position;
    float size = max(0.45f, 1.0f - fabsf(offset) * 0.55f);
    int bob = k == selected ? (int)(sinf(t * 3) * 3) : 0;
    drawIcon(wrap(k), 120 + (int)(offset * SPACING), 128 + bob, size);
  }

  label(NAMES[wrap(selected)], 120, 214, &font::heading, WHITE);
  for (int i = 0; i < COUNT; i++) {
    bool on = i == wrap(selected);
    canvas.fillCircle(120 + (2 * i - COUNT + 1) * 8, 246, on ? 4 : 2, on ? YELLOW : GREY);
  }

  // Battery: turns red and blinks when it is nearly empty
  int percent = batteryPercent();
  bool low = percent < 15;
  if (percent >= 0 && (!low || (millis() / 500) % 2 == 0)) {
    uint16_t colour = low ? rgb(230, 60, 50) : GREY;
    canvas.drawRoundRect(88, 259, 24, 12, 2, colour);
    canvas.fillRect(112, 262, 2, 6, colour);
    canvas.fillRect(90, 261, max(1, percent * 20 / 100), 8, colour);
    char text[8];
    snprintf(text, sizeof(text), "%d%%", percent);
    label(text, 136, 265, &font::small, colour);
  }
}
