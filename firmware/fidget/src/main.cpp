// Fidget
//
// A keychain toy with three things to play with: Fruit Peel, Bubble Pop and a Memory Garden.
// Turn the dial to move, press it to select. Key A goes home, Key B goes back.
// Hold Key B for 3 s to sleep, or Key A for 3 s to turn off. Hold the dial for 1 s to wake.

#include "app.h"

LGFX_Fidget tft;
LGFX_Sprite canvas(&tft);

static const uint32_t IDLE_SLEEP_MS = 60000;
static const uint32_t HOLD_MS = 3000;
static const uint32_t FRAME_MS = 33;

static Screen screen = HOME;
static uint32_t lastActivity = 0;

void label(const char* text, int x, int y, const lgfx::IFont* face, uint16_t colour) {
  canvas.setFont(face);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(colour);
  canvas.drawString(text, x, y);
}

// Particles: little dots that fly out when something pops or finishes
struct Particle { float x, y, vx, vy; int life; uint16_t colour; };
static Particle particles[40];

void burst(int x, int y, uint16_t colour, int count) {
  for (Particle& p : particles) {
    if (count == 0) break;
    if (p.life > 0) continue;
    float angle = random(0, 628) / 100.0f;
    float speed = random(15, 45) / 10.0f;
    p = {(float)x, (float)y, cosf(angle) * speed, sinf(angle) * speed - 1.0f, (int)random(10, 20), colour};
    count--;
  }
}

void particlesDraw() {
  for (Particle& p : particles) {
    if (p.life <= 0) continue;
    p.x += p.vx; p.y += p.vy; p.vy += 0.25f;   // a little gravity
    p.life--;
    canvas.fillCircle((int)p.x, (int)p.y, p.life > 6 ? 3 : 2, p.colour);
  }
}

// The eight-bar logo for the second start-up screen, as strips: which bar, and where the
// strip starts and ends across a 210 px wide drawing.
struct LogoPiece { uint8_t bar, x0, x1; };
static const LogoPiece LOGO[] = {
  // I
  {0, 0, 46}, {1, 0, 46}, {2, 10, 36}, {3, 10, 36}, {4, 10, 36}, {5, 10, 36}, {6, 0, 46}, {7, 0, 46},
  // B
  {0, 54, 112}, {1, 54, 118}, {2, 64, 84}, {2, 98, 122}, {3, 64, 114},
  {4, 64, 114}, {5, 64, 84}, {5, 98, 122}, {6, 54, 118}, {7, 54, 112},
  // M
  {0, 130, 158}, {0, 182, 210}, {1, 130, 162}, {1, 178, 210}, {2, 140, 166}, {2, 174, 200},
  {3, 140, 169}, {3, 171, 200}, {4, 140, 155}, {4, 157, 183}, {4, 185, 200},
  {5, 140, 155}, {5, 160, 180}, {5, 185, 200}, {6, 130, 160}, {6, 164, 176}, {6, 180, 210},
  {7, 130, 160}, {7, 167, 173}, {7, 180, 210},
};
static const int LOGO_X = 15, LOGO_Y = 122, BAR_H = 7, BAR_GAP = 4;

static void showStartupMessage() {
  tft.fillScreen(WHITE);
  tft.setTextColor(INK, WHITE);
  tft.setFont(&font::heading);
  tft.setTextDatum(middle_center);
  tft.drawString("Made in Ithaca,", LCD_WIDTH / 2, 112);
  tft.drawString("for adventures", LCD_WIDTH / 2, 142);
  tft.drawString("in Texas.", LCD_WIDTH / 2, 172);
  delay(2500);

  // Second screen: "Good luck at", then the logo builds up below it one line at a time
  tft.fillScreen(WHITE);
  tft.drawString("Good luck at", LCD_WIDTH / 2, 78);
  delay(500);
  const uint16_t blue = rgb(15, 98, 254);
  for (int bar = 0; bar < 8; bar++) {
    for (int line = 0; line < BAR_H; line++) {
      for (const LogoPiece& piece : LOGO)
        if (piece.bar == bar)
          tft.drawFastHLine(LOGO_X + piece.x0, LOGO_Y + bar * (BAR_H + BAR_GAP) + line, piece.x1 - piece.x0, blue);
      delay(40);
    }
  }
  delay(1800);
}

static void open(Screen next) {
  screen = next;
  switch (screen) {
    case HOME:    homeEnter(); break;
    case PEEL:    peelEnter(); break;
    case BUBBLES: bubblesEnter(); break;
    case GARDEN:  break;
  }
}

// Shown while a key is held, so sleep or turn-off doesn't come as a surprise
static void drawHoldBar(const char* text, uint32_t heldMs) {
  int w = 160 * min(heldMs, HOLD_MS) / HOLD_MS;
  canvas.fillRoundRect(30, 118, 180, 44, 10, INK);
  label(text, 120, 132, &font::small, WHITE);
  canvas.fillRoundRect(40, 146, 160, 6, 3, rgb(90, 84, 90));
  if (w > 0) canvas.fillRoundRect(40, 146, w, 6, 3, PINK);
}

void setup() {
  bool woke = powerBegin();
  Serial.begin(115200);
  inputBegin();
  gardenBegin();

  tft.init();
  tft.setRotation(0);
  tft.setBrightness(200);
  if (!woke) showStartupMessage();

  canvas.setColorDepth(16);
  if (!canvas.createSprite(LCD_WIDTH, LCD_HEIGHT)) {
    canvas.setPsram(true);
    canvas.createSprite(LCD_WIDTH, LCD_HEIGHT);
  }
  open(HOME);
  lastActivity = millis();
}

void loop() {
  uint32_t frameStart = millis();
  Input in = inputRead();
  if (in.any) lastActivity = frameStart;

  if (in.holdA >= HOLD_MS) powerSleep(true);
  if (in.holdB >= HOLD_MS || frameStart - lastActivity > IDLE_SLEEP_MS) powerSleep(false);

  if ((in.home || in.back) && screen != HOME) open(HOME);

  switch (screen) {
    case HOME: {
      Screen next = homeUpdate(in);
      if (next != HOME) open(next);
      break;
    }
    case PEEL:    peelUpdate(in); break;
    case BUBBLES: bubblesUpdate(in); break;
    case GARDEN:  break;
  }

  switch (screen) {
    case HOME:    homeDraw(); break;
    case PEEL:    peelDraw(); break;
    case BUBBLES: bubblesDraw(); break;
    case GARDEN:  gardenDraw(); break;
  }
  particlesDraw();
  if (in.holdA > 800) drawHoldBar("Keep holding to turn off", in.holdA);
  else if (in.holdB > 800) drawHoldBar("Keep holding to sleep", in.holdB);
  canvas.pushSprite(0, 0);

  uint32_t took = millis() - frameStart;
  if (took < FRAME_MS) delay(FRAME_MS - took);
}
