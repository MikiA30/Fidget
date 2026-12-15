// Deep sleep and wake.
//
// The device can still be fidgeted with while asleep: spinning the dial and clicking the
// keys does nothing. A quick tap on the dial wakes the chip for a moment, but it goes
// straight back to sleep with the screen off. Only holding the dial for a second wakes it.
#include "app.h"
#include "esp_sleep.h"
#include "driver/rtc_io.h"

static const uint32_t WAKE_HOLD_MS = 1000;

// Survives deep sleep. Set when the user turned the device off rather than putting it to sleep,
// so the next wake starts from the beginning.
static RTC_DATA_ATTR bool turnedOff = false;

static void sleepNow() {
  gpio_hold_en((gpio_num_t)PIN_LCD_BL);    // keeps the backlight off while asleep
  rtc_gpio_pullup_en((gpio_num_t)PIN_ENC_SW);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_ENC_SW);
  esp_sleep_enable_ext1_wakeup(1ULL << PIN_ENC_SW, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

bool powerBegin() {
  bool woke = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1;
  if (woke) {
    rtc_gpio_deinit((gpio_num_t)PIN_ENC_SW);
    pinMode(PIN_ENC_SW, INPUT_PULLUP);
    uint32_t t0 = millis();
    while (millis() - t0 < WAKE_HOLD_MS) {
      if (digitalRead(PIN_ENC_SW) == HIGH) { delay(20); sleepNow(); }   // let go early
      delay(5);
    }
  }
  gpio_hold_dis((gpio_num_t)PIN_LCD_BL);
  bool resume = woke && !turnedOff;
  turnedOff = false;
  return resume;
}

void powerSleep(bool turnOff) {
  turnedOff = turnOff;
  tft.setBrightness(0);
  tft.fillScreen(BLACK);       // the panel remembers its last picture, so leave it blank
  tft.sleep();
  while (digitalRead(PIN_ENC_SW) == LOW) delay(5);   // don't sleep with the wake button down
  delay(50);
  sleepNow();
}

// Battery level. The board halves the battery voltage onto PIN_BAT_ADC.
// A LiPo does not drain in a straight line, so the percentage comes from a small table.
static float readVolts() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
  return mv / 16 * 2 / 1000.0f;
}

int batteryPercent() {
  static const float VOLTS[]   = {3.30f, 3.50f, 3.60f, 3.65f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  static const uint8_t LEVEL[] = {0,     3,     8,     15,    25,    35,    45,    62,    78,    90,    100};
  static float volts = 0;
  static uint32_t lastRead = 0;
  if (volts == 0) volts = readVolts();
  if (millis() - lastRead > 500) {             // a slow average keeps the number steady
    lastRead = millis();
    volts += (readVolts() - volts) * 0.1f;
  }
  if (volts <= VOLTS[0]) return 0;
  for (int i = 1; i < 11; i++)
    if (volts < VOLTS[i])
      return LEVEL[i - 1] + (int)((volts - VOLTS[i - 1]) / (VOLTS[i] - VOLTS[i - 1]) * (LEVEL[i] - LEVEL[i - 1]));
  return 100;
}
