// Fidget
//
// A keychain toy with six things to play with: Fruit Peel, Bubble Pop, Brick Bounce,
// Drop Stack, Photos and a Memory Garden.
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

void stayAwake() { lastActivity = millis(); }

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

// Draws a line of text a little brighter each step, so it fades in
static void fadeIn(const char* text, int y, uint8_t r, uint8_t g, uint8_t b) {
  for (int step = 1; step <= 8; step++) {
    tft.setTextColor(rgb(r * step / 8, g * step / 8, b * step / 8));
    tft.drawString(text, LCD_WIDTH / 2, y);
    delay(35);
  }
}

static void showStartupMessage() {
  tft.fillScreen(BLACK);
  tft.setFont(&font::heading);
  tft.setTextDatum(middle_center);
  delay(300);
  fadeIn("Made in Ithaca,", 106, 255, 255, 255);
  fadeIn("for adventures", 138, 255, 255, 255);
  fadeIn("in Texas.", 170, 255, 204, 0);
  for (int w = 0; w <= 60; w += 3) {                    // a yellow line grows out underneath
    tft.fillRect(LCD_WIDTH / 2 - w, 192, 2 * w, 3, YELLOW);
    delay(12);
  }
  delay(1600);

  // Second screen: "Good luck at", then the logo builds up below it one line at a time
  tft.fillScreen(BLACK);
  fadeIn("Good luck at", 78, 255, 255, 255);
  delay(300);
  const uint16_t blue = rgb(40, 120, 255);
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

// Every change of screen opens like a camera iris
static const int IRIS_FRAMES = 12;
static int irisFrame = IRIS_FRAMES;

static void drawIris() {
  if (irisFrame >= IRIS_FRAMES) return;
  float t = (float)++irisFrame / IRIS_FRAMES;
  int radius = (int)(190 * t * t);
  for (int y = 0; y < LCD_HEIGHT; y++) {
    int dy = y - LCD_HEIGHT / 2;
    int half = abs(dy) < radius ? (int)sqrtf((float)(radius * radius - dy * dy)) : 0;
    canvas.drawFastHLine(0, y, LCD_WIDTH / 2 - half, BLACK);
    canvas.drawFastHLine(LCD_WIDTH / 2 + half, y, LCD_WIDTH / 2 - half, BLACK);
  }
  canvas.drawCircle(LCD_WIDTH / 2, LCD_HEIGHT / 2, radius, YELLOW);
  canvas.drawCircle(LCD_WIDTH / 2, LCD_HEIGHT / 2, radius + 1, YELLOW);
}

// A few dim dots drifting upwards
void starsDraw() {
  uint32_t now = millis();
  for (int i = 0; i < 14; i++) {
    int x = (i * 53 + 17) % LCD_WIDTH;
    int y = LCD_HEIGHT - (int)((now / (40 + i * 7) + i * 97) % LCD_HEIGHT);
    canvas.fillCircle(x, y, i % 3 == 0 ? 2 : 1, AMBER);
  }
}

static void open(Screen next) {
  if (screen == GALLERY && next != GALLERY) galleryLeave();
  screen = next;
  irisFrame = 0;
  switch (screen) {
    case HOME:    homeEnter(); break;
    case PEEL:    peelEnter(); break;
    case BUBBLES: bubblesEnter(); break;
    case BRICKS:  bricksEnter(); break;
    case STACK:   stackEnter(); break;
    case GALLERY: galleryEnter(); break;
    case GARDEN:  gardenEnter(); break;
  }
}

// Shown while a key is held, so sleep or turn-off doesn't come as a surprise
static void drawHoldBar(const char* text, uint32_t heldMs) {
  int w = 160 * min(heldMs, HOLD_MS) / HOLD_MS;
  canvas.fillRoundRect(28, 116, 184, 48, 12, BLACK);
  canvas.drawRoundRect(28, 116, 184, 48, 12, YELLOW);
  label(text, 120, 132, &font::small, WHITE);
  canvas.fillRoundRect(40, 148, 160, 6, 3, AMBER);
  if (w > 0) canvas.fillRoundRect(40, 148, w, 6, 3, YELLOW);
}

void setup() {
  bool woke = powerBegin();
  Serial.begin(115200);
  inputBegin();
  gardenBegin();

  tft.init();
  tft.setBrightness(0);        // stay dark until the old picture has been cleared
  tft.setRotation(0);
  tft.fillScreen(BLACK);
  tft.setBrightness(200);
  if (!woke) showStartupMessage();
  galleryBegin();             // after the message: the very first start formats the photo storage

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

  // Key B drops the piece in Drop Stack, so only Key A leaves that game
  bool leave = in.home || (in.back && screen != STACK);
  if (leave && screen != HOME) open(HOME);

  switch (screen) {
    case HOME: {
      Screen next = homeUpdate(in);
      if (next != HOME) open(next);
      break;
    }
    case PEEL:    peelUpdate(in); break;
    case BUBBLES: bubblesUpdate(in); break;
    case BRICKS:  bricksUpdate(in); break;
    case STACK:   stackUpdate(in); break;
    case GALLERY: galleryUpdate(in); break;
    case GARDEN:  break;
  }

  switch (screen) {
    case HOME:    homeDraw(); break;
    case PEEL:    peelDraw(); break;
    case BUBBLES: bubblesDraw(); break;
    case BRICKS:  bricksDraw(); break;
    case STACK:   stackDraw(); break;
    case GALLERY: galleryDraw(); break;
    case GARDEN:  gardenDraw(); break;
  }
  particlesDraw();
  drawIris();
  if (in.holdA > 800) drawHoldBar("Keep holding to turn off", in.holdA);
  else if (in.holdB > 800) drawHoldBar("Keep holding to sleep", in.holdB);
  canvas.pushSprite(0, 0);

  uint32_t took = millis() - frameStart;
  if (took < FRAME_MS) delay(FRAME_MS - took);
}
