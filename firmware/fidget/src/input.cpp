// Dial and keys.
#include "app.h"
#include "driver/gpio.h"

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

// Key B's pin may carry two 100k resistors (battery + to the pin, and the pin to ground), fitted
// for a battery gauge that is no longer shown. With them the pin rests at half the battery voltage
// and drops to 0 V when pressed, so it is read as a voltage. A board without the resistors is
// spotted at start-up and uses the pin as a plain key.
static bool divider = false;
static const int PRESSED_BELOW_MV = 600;

static bool keyBDown() {
  if (!divider) return digitalRead(PIN_KEY_B) == LOW;
  return analogReadMilliVolts(PIN_KEY_B) < PRESSED_BELOW_MV;
}

// Polled once per frame with a 5 ms debounce
struct Button {
  uint8_t pin;
  bool down = false, lastRaw = false, pressed = false, released = false;
  uint32_t changedAt = 0, downAt = 0;

  void update(uint32_t now) {
    pressed = released = false;
    bool raw = pin == PIN_KEY_B ? keyBDown() : digitalRead(pin) == LOW;
    if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
    if (raw != down && now - changedAt >= 5) {
      down = raw;
      if (down) { pressed = true; downAt = now; } else released = true;
    }
  }
};

static Button dial{PIN_ENC_SW}, keyA{PIN_KEY_A}, keyB{PIN_KEY_B};

void inputBegin() {
  for (uint8_t pin : {PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW, PIN_KEY_A, PIN_KEY_B}) pinMode(pin, INPUT_PULLUP);

  // Are the resistors fitted? Pull the pin down gently: with the resistors the battery
  // still holds it well above 0 V, without them it drops to 0 V.
  analogReadMilliVolts(PIN_KEY_B);
  gpio_pulldown_en((gpio_num_t)PIN_KEY_B);
  delay(5);
  divider = analogReadMilliVolts(PIN_KEY_B) > 300;
  gpio_pulldown_dis((gpio_num_t)PIN_KEY_B);
  if (!divider) pinMode(PIN_KEY_B, INPUT_PULLUP);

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
