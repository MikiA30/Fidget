// Bubble Pop: the dial moves the ring, pressing it pops the bubble underneath.
#include "app.h"

static const int COLS = 4, ROWS = 5, COUNT = COLS * ROWS;
static const int RADIUS = 18;
static bool popped[COUNT];
static int cursor = 0;
static int remaining = COUNT;
static uint32_t clearedAt = 0;

static int bubbleX(int i) { return 45 + (i % COLS) * 50; }
static int bubbleY(int i) { return 58 + (i / COLS) * 43; }

static void refill() {
  for (bool& p : popped) p = false;
  remaining = COUNT;
  clearedAt = 0;
}

void bubblesEnter() {
  if (remaining == 0) refill();
}

void bubblesUpdate(const Input& in) {
  if (clearedAt && millis() - clearedAt > 900) refill();

  cursor = ((cursor + in.turn) % COUNT + COUNT) % COUNT;
  if (in.select && !popped[cursor]) {
    popped[cursor] = true;
    remaining--;
    burst(bubbleX(cursor), bubbleY(cursor), PINK, 8);
    if (remaining == 0) {
      clearedAt = millis();
      burst(120, 140, WHITE, 12);
    }
  }
}

void bubblesDraw() {
  canvas.fillScreen(SOFT);
  for (int i = 0; i < COUNT; i++) {
    int x = bubbleX(i), y = bubbleY(i);
    if (popped[i]) {
      canvas.drawCircle(x, y, RADIUS, rgb(246, 204, 222));
      canvas.fillCircle(x, y, 4, rgb(246, 204, 222));
    } else {
      canvas.fillCircle(x, y, RADIUS, rgb(255, 170, 205));
      canvas.drawCircle(x, y, RADIUS, PINK);
      canvas.fillCircle(x - 6, y - 6, 4, WHITE);
    }
  }
  int x = bubbleX(cursor), y = bubbleY(cursor);
  canvas.drawCircle(x, y, RADIUS + 3, INK);
  canvas.drawCircle(x, y, RADIUS + 4, INK);
}
