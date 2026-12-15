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

// Key B shares its pin with the battery divider (two equal resistors: battery + to the pin,
// and the pin to ground). Released, the pin sits at half the battery voltage. Pressed, it is 0 V.
// So the pin is read as a voltage: it gives both the key and the battery level.
// A board without the resistors is spotted at start-up and uses the pin as a plain key.
static bool divider = false;
static float batteryVolts = 0;
static const int PRESSED_BELOW_MV = 600;

static bool keyBDown() {
  if (!divider) return digitalRead(PIN_KEY_B) == LOW;
  int mv = analogReadMilliVolts(PIN_KEY_B);
  if (mv < PRESSED_BELOW_MV) return true;
  float volts = mv * 2 / 1000.0f;
  batteryVolts = batteryVolts == 0 ? volts : batteryVolts + (volts - batteryVolts) * 0.005f;   // very slow average
  return false;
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

  // Is the battery divider fitted? Pull the pin down gently: with the resistors the battery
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

// Rough battery level from its voltage, or -1 on a board without the divider.
// A LiPo does not drain in a straight line, so the percentage comes from a small table.
static int percentNow() {
  static const float VOLTS[]   = {3.30f, 3.50f, 3.60f, 3.65f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  static const uint8_t LEVEL[] = {0,     3,     8,     15,    25,    35,    45,    62,    78,    90,    100};
  if (!divider || batteryVolts == 0) return -1;
  if (batteryVolts <= VOLTS[0]) return 0;
  for (int i = 1; i < 11; i++)
    if (batteryVolts < VOLTS[i])
      return LEVEL[i - 1] + (int)((batteryVolts - VOLTS[i - 1]) / (VOLTS[i] - VOLTS[i - 1]) * (LEVEL[i] - LEVEL[i - 1]));
  return 100;
}

// The shown number only moves every few seconds, and only by 2 or more, so it does not flicker.
int batteryPercent() {
  static int shown = -1;
  static uint32_t changedAt = 0;
  int now = percentNow();
  if (shown < 0 || now < 0) shown = now;
  else if (millis() - changedAt > 5000 && abs(now - shown) >= 2) { shown = now; changedAt = millis(); }
  return shown;
}
