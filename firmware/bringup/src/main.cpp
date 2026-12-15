// Fidget bring-up test
//
// Bench test for the Fidget board (not the final firmware). It checks the display,
// the encoder, both keys and deep sleep, one screen at a time.
// Hold the dial for 0.7 s to move to the next test. Events are logged to serial at 115200.

#include <Arduino.h>
#include "board_pins.h"
#include "lgfx_fidget.h"
#include "esp_sleep.h"
#include "driver/rtc_io.h"

static LGFX_Fidget tft;

// Colours (RGB565)
static const uint16_t PINK  = 0xFB56;  // approx #FF6AB4
static const uint16_t WHITE = TFT_WHITE;
static const uint16_t INK   = 0x2124;  // near-black
static const uint16_t SOFT  = 0xFF7D;  // pale pink background

// Encoder
// Both encoder pins interrupt on every edge. The lookup table turns the previous and current
// A/B state into +1, -1 or 0, so contact bounce mostly cancels itself out. An EC11 usually
// gives 4 transitions per click; test 1 shows what this one really does.
static volatile int32_t encTransitions = 0;
static volatile uint32_t encInvalid = 0;
static volatile uint8_t encPrev = 0;
static const int8_t QDEC[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

void IRAM_ATTR onEncEdge() {
  uint8_t cur = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  uint8_t idx = (encPrev << 2) | cur;
  int8_t d = QDEC[idx];
  if (d == 0 && cur != encPrev) encInvalid = encInvalid + 1;   // skipped a state: noise or too fast
  encTransitions += d;
  encPrev = cur;
}

static int32_t readEncoder() {
  noInterrupts();
  int32_t v = encTransitions;
  interrupts();
  return v;
}

// Buttons, polled once per loop with a 5 ms debounce and a 0.7 s long-press
struct Button {
  uint8_t pin;
  const char* name;
  bool stable = false;        // true = pressed
  bool lastRaw = false;
  uint32_t changedAt = 0;
  uint32_t pressedAt = 0;
  uint32_t presses = 0;
  bool longFired = false;
  bool justPressed = false, justReleased = false, longPress = false;

  void begin() { pinMode(pin, INPUT_PULLUP); }
  void update(uint32_t now) {
    justPressed = justReleased = longPress = false;
    bool raw = digitalRead(pin) == LOW;
    if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
    if (raw != stable && now - changedAt >= 5) {      // 5 ms stable = accepted
      stable = raw;
      if (stable) { justPressed = true; presses++; pressedAt = now; longFired = false; }
      else justReleased = true;
    }
    if (stable && !longFired && now - pressedAt >= 700) { longFired = true; longPress = true; }
  }
};

static Button btnDial{PIN_ENC_SW, "dial"};
static Button btnA{PIN_KEY_A, "A"};
static Button btnB{PIN_KEY_B, "B"};

// Which test is showing
enum Test { T_INPUTS, T_DISPLAY, T_FRAMES, T_SLEEP, T_COUNT };
static Test test = T_INPUTS;
static bool needRedraw = true;
static bool wokeFromSleep = false;
static uint32_t lastActivity = 0;
static int brightness = 200;

// Frame playback (test 3)
// Same format the Fruit Peel animation is meant to use: 200x200 frames with one palette
// index per pixel. Each frame is converted to RGB565 twenty lines at a time, and two buffers
// take turns so one can be on its way to the display while the next is being filled.
static const int FW = 200, FH = 200;
static const int FX = (LCD_WIDTH - FW) / 2, FY = 50;
static const int NFRAMES = 60;       // about 2.4 MB, kept in PSRAM
static uint8_t* frames = nullptr;
static uint16_t palette[256];        // stored byte-swapped, ready for the panel
static const int CHUNK_LINES = 20;
static uint16_t* lineBuf[2] = {nullptr, nullptr};
static int frameIdx = 0;
static int32_t frameEncBase = 0;

static uint16_t swap16(uint16_t v) { return (v >> 8) | (v << 8); }

static void buildTestFrames() {
  for (int i = 0; i < 256; i++) {
    // pink -> white -> green ramp, roughly fruit-like
    uint8_t r = i < 128 ? 255 : 255 - (i - 128);
    uint8_t g = i < 128 ? 90 + i : 218 + (i - 128) / 4;
    uint8_t b = i < 128 ? 180 + i / 2 : 240 - (i - 128);
    palette[i] = swap16(tft.color565(r, g, b));
  }
  size_t bytes = (size_t)NFRAMES * FW * FH;
  frames = (uint8_t*)ps_malloc(bytes);
  if (!frames) { Serial.println("[frames] allocation failed"); return; }
  for (int f = 0; f < NFRAMES; f++) {
    float a = f * 6.2831853f / NFRAMES;
    uint8_t* p = frames + (size_t)f * FW * FH;
    for (int y = 0; y < FH; y++) {
      for (int x = 0; x < FW; x++) {
        float dx = x - 100, dy = y - 100;
        float r2 = dx * dx + dy * dy;
        if (r2 > 90 * 90) { p[y * FW + x] = 0; continue; }
        float ang = atan2f(dy, dx) + a;
        int v = 128 + (int)(100 * sinf(ang * 3) * (1 - r2 / 8100.f));
        p[y * FW + x] = (uint8_t)constrain(v, 1, 255);
      }
    }
  }
  for (int i = 0; i < 2; i++)
    lineBuf[i] = (uint16_t*)heap_caps_malloc(FW * CHUNK_LINES * 2, MALLOC_CAP_DMA);
  Serial.printf("[frames] %d frames, %u bytes\n", NFRAMES, (unsigned)bytes);
}

static void pushPaletteFrame(int f) {
  if (!frames || !lineBuf[0] || !lineBuf[1]) return;
  const uint8_t* src = frames + (size_t)(f % NFRAMES) * FW * FH;
  tft.startWrite();
  int b = 0;
  for (int y = 0; y < FH; y += CHUNK_LINES) {
    uint16_t* dst = lineBuf[b];
    const uint8_t* s = src + y * FW;
    for (int i = 0; i < FW * CHUNK_LINES; i++) dst[i] = palette[s[i]];
    tft.waitDMA();                                   // previous chunk finished?
    tft.pushImageDMA(FX, FY + y, FW, CHUNK_LINES, (lgfx::swap565_t*)dst);
    b ^= 1;
  }
  tft.waitDMA();
  tft.endWrite();
}

static void runFrameBenchmark() {
  const int N = 120;
  uint32_t t0 = micros();
  for (int i = 0; i < N; i++) pushPaletteFrame(i);
  uint32_t paletteUs = (micros() - t0) / N;

  t0 = micros();
  for (int i = 0; i < N; i++) tft.fillRect(FX, FY, FW, FH, (i & 1) ? PINK : WHITE);
  uint32_t fillUs = (micros() - t0) / N;

  Serial.printf("[bench] SPI %d MHz: palette frame %u us (%.1f fps), raw fill %u us (%.1f fps)\n",
                LCD_SPI_HZ / 1000000, paletteUs, 1e6f / paletteUs, fillUs, 1e6f / fillUs);
  tft.fillRect(0, 251, LCD_WIDTH, 29, SOFT);
  tft.setTextColor(INK, SOFT);
  tft.setCursor(48, 253);
  tft.printf("palette %.1f fps (%u us)", 1e6f / paletteUs, paletteUs);
  tft.setCursor(48, 264);
  tft.printf("raw fill %.1f fps @%dMHz", 1e6f / fillUs, LCD_SPI_HZ / 1000000);
  pushPaletteFrame(frameIdx);
}

// Battery voltage
static float batteryVolts() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
  mv /= 16;
  return mv * 2 / 1000.0f;    // assumes a 1:2 divider on the board; check against a multimeter
}

// Screens
// The panel has rounded corners (roughly a 40 px radius), so text near the top and bottom
// is centred instead of starting at the left edge.
static void header(const char* title) {
  tft.fillScreen(SOFT);
  tft.fillRect(0, 0, LCD_WIDTH, 36, PINK);
  tft.setTextColor(WHITE, PINK);
  tft.setTextSize(1);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(top_center);
  tft.drawString(title, LCD_WIDTH / 2, 12);
  tft.setFont(&fonts::Font0);
  tft.setTextColor(INK, SOFT);
  tft.drawString("hold dial = next test", LCD_WIDTH / 2, 262);
  tft.setTextDatum(top_left);
}

static void showStartupMessage() {
  tft.fillScreen(WHITE);
  tft.setTextColor(INK, WHITE);
  tft.setFont(&fonts::FreeSans12pt7b);
  tft.setTextDatum(middle_center);
  tft.drawString("Made in Ithaca,", LCD_WIDTH / 2, 112);
  tft.drawString("for adventures", LCD_WIDTH / 2, 142);
  tft.drawString("in Texas.", LCD_WIDTH / 2, 172);
  tft.setTextDatum(top_left);
  tft.setFont(&fonts::Font0);
  delay(3000);
}

static void drawInputs(bool full) {
  if (full) header("1  Inputs");
  int32_t t = readEncoder();
  tft.setFont(&fonts::Font2);
  tft.setTextColor(INK, SOFT);
  tft.setCursor(12, 45);   tft.printf("encoder transitions: %-8ld", (long)t);
  tft.setCursor(12, 65);   tft.printf("detents (if 4/det):  %-8ld", (long)(t / 4));
  tft.setCursor(12, 85);   tft.printf("invalid steps:       %-8lu", (unsigned long)encInvalid);
  tft.setCursor(12, 115);  tft.printf("dial presses: %-6lu %s ", (unsigned long)btnDial.presses, btnDial.stable ? "DOWN" : "up  ");
  tft.setCursor(12, 135);  tft.printf("Key A presses: %-5lu %s ", (unsigned long)btnA.presses, btnA.stable ? "DOWN" : "up  ");
  tft.setCursor(12, 155);  tft.printf("Key B presses: %-5lu %s ", (unsigned long)btnB.presses, btnB.stable ? "DOWN" : "up  ");
  tft.setCursor(12, 185);  tft.print("Turn the dial one full turn,");
  tft.setCursor(12, 201);  tft.print("then spin it. Press each key.");
  if (wokeFromSleep) { tft.setCursor(12, 225); tft.print("(woke from deep sleep)"); }
  tft.setFont(&fonts::Font0);
}

static void drawDisplayTest() {
  tft.fillScreen(TFT_BLACK);
  // 1-px border on the outermost pixels: all four edges must be visible.
  tft.drawRect(0, 0, LCD_WIDTH, LCD_HEIGHT, WHITE);
  // Colour bars: if red and blue look swapped, flip rgb_order in lgfx_fidget.h.
  const uint16_t bars[] = {TFT_RED, TFT_GREEN, TFT_BLUE, WHITE, PINK, TFT_BLACK};
  const char* names[] = {"R", "G", "B", "W", "P", "K"};
  for (int i = 0; i < 6; i++) {
    tft.fillRect(10 + i * 37, 100, 34, 80, bars[i]);
    tft.setTextColor(WHITE, TFT_BLACK);
    tft.setCursor(24 + i * 37, 186);
    tft.print(names[i]);
  }
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextColor(WHITE, TFT_BLACK);
  tft.setTextDatum(top_center);
  tft.drawString("TOP", LCD_WIDTH / 2, 12);
  tft.setFont(&fonts::Font0);
  tft.drawString("All 4 edge lines visible? TOP at top?", LCD_WIDTH / 2, 216);
  tft.drawString("Turn dial: backlight brightness", LCD_WIDTH / 2, 230);
  tft.drawString("hold dial = next test", LCD_WIDTH / 2, 262);
  tft.setTextDatum(top_left);
}

static void drawFramesTest(bool full) {
  if (full) {
    header("3  Frame rate");
    tft.setTextColor(INK, SOFT);
    tft.setTextDatum(top_center);
    tft.drawString("Dial: scrub frames   Key A: benchmark", LCD_WIDTH / 2, 40);
    tft.setTextDatum(top_left);
    frameEncBase = readEncoder();
  }
  pushPaletteFrame(frameIdx);
}

static void drawSleepTest() {
  header("4  Sleep");
  tft.setFont(&fonts::Font2);
  tft.setTextColor(INK, SOFT);
  tft.setCursor(12, 50);  tft.print("Key A: deep sleep now.");
  tft.setCursor(12, 70);  tft.print("Wake: HOLD the dial ~1 s.");
  tft.setCursor(12, 90);  tft.print("Taps/spins/keys: stays asleep.");
  tft.setCursor(12, 110); tft.print("Expect: the inputs screen.");
  tft.setCursor(12, 135); tft.printf("battery: %.2f V (unverified)", batteryVolts());
  tft.setCursor(12, 160); tft.print("Measure battery current while");
  tft.setCursor(12, 176); tft.print("asleep with a meter in series.");
  tft.setFont(&fonts::Font0);
}

static void redraw(bool full) {
  switch (test) {
    case T_INPUTS:  drawInputs(full); break;
    case T_DISPLAY: if (full) drawDisplayTest(); break;
    case T_FRAMES:  drawFramesTest(full); break;
    case T_SLEEP:   if (full) drawSleepTest(); break;
    default: break;
  }
}

// Sleep
// The idea is that the device can still be fidgeted with while it's "off". Spinning the dial
// or clicking the keys does nothing. A quick tap on the dial does wake the chip, but only
// for a moment: it sees the dial was let go early and goes straight back to sleep without
// ever turning the screen on. Only holding the dial for about a second really wakes it.
static const uint32_t WAKE_HOLD_MS = 1000;

static void armWakeAndSleep() {
  gpio_hold_en((gpio_num_t)PIN_LCD_BL);           // keep backlight pin low while asleep
  rtc_gpio_pullup_en((gpio_num_t)PIN_ENC_SW);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_ENC_SW);
  esp_sleep_enable_ext1_wakeup(1ULL << PIN_ENC_SW, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

static void enterDeepSleep() {
  Serial.println("[sleep] entering deep sleep (hold dial ~1 s to wake)");
  Serial.flush();
  tft.setBrightness(0);
  tft.sleep();                                    // puts the display controller to sleep too
  while (digitalRead(PIN_ENC_SW) == LOW) delay(5); // don't sleep while the dial is still held
  delay(50);
  armWakeAndSleep();
}

// Runs first thing after a wake. Only returns if the dial was held long enough.
static void confirmWakeOrSleepAgain() {
  rtc_gpio_deinit((gpio_num_t)PIN_ENC_SW);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  uint32_t t0 = millis();
  while (millis() - t0 < WAKE_HOLD_MS) {
    if (digitalRead(PIN_ENC_SW) == HIGH) {         // released early: just fidgeting
      delay(20);
      armWakeAndSleep();                          // display was never turned on
    }
    delay(5);
  }
}

void setup() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  wokeFromSleep = (cause == ESP_SLEEP_WAKEUP_EXT1);
  if (wokeFromSleep) confirmWakeOrSleepAgain();    // may go straight back to sleep
  gpio_hold_dis((gpio_num_t)PIN_LCD_BL);
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n[boot] Fidget bring-up, reset reason %d, woke from sleep: %s\n",
                (int)esp_reset_reason(), wokeFromSleep ? "yes" : "no");
  Serial.printf("[boot] flash %u MB, PSRAM %u bytes\n",
                (unsigned)(ESP.getFlashChipSize() >> 20), (unsigned)ESP.getPsramSize());

  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  encPrev = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncEdge, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncEdge, CHANGE);
  btnDial.begin(); btnA.begin(); btnB.begin();

  tft.init();
  tft.setRotation(0);
  tft.setBrightness(brightness);

  if (!wokeFromSleep) showStartupMessage();     // only on a cold start, not after sleep
  buildTestFrames();
  lastActivity = millis();
  needRedraw = true;
}

void loop() {
  uint32_t now = millis();
  btnDial.update(now); btnA.update(now); btnB.update(now);

  static int32_t lastEnc = 0;
  int32_t enc = readEncoder();
  bool turned = enc != lastEnc;
  int32_t delta = enc - lastEnc;
  lastEnc = enc;

  for (Button* b : {&btnDial, &btnA, &btnB}) {
    if (b->justPressed) Serial.printf("[btn] %s press #%lu\n", b->name, (unsigned long)b->presses);
  }
  if (turned) Serial.printf("[enc] %ld (invalid %lu)\n", (long)enc, (unsigned long)encInvalid);
  if (turned || btnDial.justPressed || btnA.justPressed || btnB.justPressed) lastActivity = now;

  if (btnDial.longPress) {
    test = (Test)((test + 1) % T_COUNT);
    Serial.printf("[test] -> %d\n", (int)test + 1);
    needRedraw = true;
  }

  if (needRedraw) { redraw(true); needRedraw = false; }

  switch (test) {
    case T_INPUTS: {
      static uint32_t lastDraw = 0;
      if (now - lastDraw > 50) { drawInputs(false); lastDraw = now; }
      break;
    }
    case T_DISPLAY:
      if (turned) {
        brightness = constrain(brightness + delta * 4, 0, 255);
        tft.setBrightness(brightness);
        Serial.printf("[bl] %d\n", brightness);
      }
      break;
    case T_FRAMES:
      if (turned) {
        // one click of the dial = one frame, and turning back plays it in reverse
        int f = ((enc - frameEncBase) / 4) % NFRAMES;
        if (f < 0) f += NFRAMES;
        if (f != frameIdx) { frameIdx = f; pushPaletteFrame(frameIdx); }
      }
      if (btnA.justPressed) runFrameBenchmark();
      break;
    case T_SLEEP:
      if (btnA.justPressed) enterDeepSleep();
      break;
    default: break;
  }
  delay(1);
}
