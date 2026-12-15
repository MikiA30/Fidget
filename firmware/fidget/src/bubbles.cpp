// Bubble Pop: the dial moves the ring, pressing it pops the bubble underneath.
#include "app.h"

static const int COLS = 4, ROWS = 5, COUNT = COLS * ROWS;
static const int RADIUS = 18;
static bool popped[COUNT];
static uint32_t poppedAt[COUNT];
static int cursor = 0;
static int remaining = COUNT;
static uint32_t clearedAt = 0;
static uint32_t filledAt = 0;

static int bubbleX(int i) { return 45 + (i % COLS) * 50; }
static int bubbleY(int i) { return 58 + (i / COLS) * 43; }

static void refill() {
  for (bool& p : popped) p = false;
  remaining = COUNT;
  clearedAt = 0;
  filledAt = millis();
}

void bubblesEnter() {
  if (remaining == 0 || filledAt == 0) refill();
}

void bubblesUpdate(const Input& in) {
  if (clearedAt && millis() - clearedAt > 900) refill();

  cursor = ((cursor + in.turn) % COUNT + COUNT) % COUNT;
  if (in.select && !popped[cursor]) {
    popped[cursor] = true;
    poppedAt[cursor] = millis();
    remaining--;
    burst(bubbleX(cursor), bubbleY(cursor), YELLOW, 8);
    if (remaining == 0) {
      clearedAt = millis();
      burst(120, 140, WHITE, 14);
    }
  }
}

void bubblesDraw() {
  uint32_t now = millis();
  canvas.fillScreen(BLACK);
  for (int i = 0; i < COUNT; i++) {
    int x = bubbleX(i), y = bubbleY(i);
    if (popped[i]) {
      canvas.drawCircle(x, y, RADIUS, AMBER);
      uint32_t age = now - poppedAt[i];
      if (age < 240) canvas.drawCircle(x, y, RADIUS + age / 16, YELLOW);     // ring flying outwards
    } else {
      // Bubbles swell in one after another, then breathe gently
      int grown = constrain((int)(now - filledAt) - i * 25, 0, 150);
      int r = RADIUS * grown / 150;
      if (grown == 150) r += (int)(sinf(now / 400.0f + i) * 1.5f);
      if (r < 2) continue;
      canvas.fillCircle(x, y, r, YELLOW);
      canvas.fillCircle(x - r / 3, y - r / 3, r / 4 + 1, WHITE);
    }
  }
  int x = bubbleX(cursor), y = bubbleY(cursor);
  int ring = RADIUS + 4 + (int)(sinf(now / 150.0f) * 1.5f);
  canvas.drawCircle(x, y, ring, WHITE);
  canvas.drawCircle(x, y, ring + 1, WHITE);
}
