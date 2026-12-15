// Dial and keys.
#include "app.h"

// Both dial pins interrupt on every edge. The table turns the previous and current A/B
// state into +1, -1 or 0, which also cancels most contact bounce.
static volatile int32_t encEdges = 0;
static volatile uint8_t encPrev = 0;
static const int8_t QDEC[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

static void IRAM_ATTR onEncEdge() {
  uint8_t cur = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  encEdges += QDEC[(encPrev << 2) | cur];
  encPrev = cur;
}

// Polled once per frame with a 5 ms debounce
struct Button {
  uint8_t pin;
  bool down = false, lastRaw = false, pressed = false, released = false;
  bool started = false, ignore = false;
  uint32_t changedAt = 0, downAt = 0;

  void update(uint32_t now) {
    pressed = released = false;
    bool raw = digitalRead(pin) == LOW;
    // A button already held at start-up (the dial, held to wake) is not a press
    if (!started) { started = true; down = lastRaw = ignore = raw; downAt = now; return; }
    if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
    if (raw != down && now - changedAt >= 5) {
      down = raw;
      if (down) { pressed = true; downAt = now; }
      else if (ignore) ignore = false;
      else released = true;
    }
  }
};

static Button dial{PIN_ENC_SW}, keyA{PIN_KEY_A}, keyB{PIN_KEY_B};

void inputBegin() {
  for (uint8_t pin : {PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW, PIN_KEY_A, PIN_KEY_B}) pinMode(pin, INPUT_PULLUP);
  encPrev = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncEdge, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncEdge, CHANGE);
}

Input inputRead() {
  static const uint32_t TAP_MS = 600;   // a longer press of a key is a hold, not a tap
  uint32_t now = millis();
  dial.update(now); keyA.update(now); keyB.update(now);

  // Take whole clicks and leave any part-click for next time
  noInterrupts();
  int32_t clicks = encEdges / ENC_STEPS_PER_CLICK;
  encEdges -= clicks * ENC_STEPS_PER_CLICK;
  interrupts();

  Input in;
  in.turn = -clicks;            // the encoder counts down when turned clockwise
  in.select = dial.pressed;
  in.home = keyA.released && now - keyA.downAt < TAP_MS;
  in.keyB = keyB.pressed;
  in.back = keyB.released && now - keyB.downAt < TAP_MS;
  in.holdA = keyA.down ? now - keyA.downAt : 0;
  in.holdB = keyB.down ? now - keyB.downAt : 0;
  in.any = clicks != 0 || dial.pressed || keyA.pressed || keyB.pressed;
  return in;
}
