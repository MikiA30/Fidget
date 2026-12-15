// Fruit Peel: a peeler shaves one strip of skin per pass, top to bottom, and the fruit
// turns to offer the next strip. Drawn flat-shaded on black, with a line-art peeler.
// Turning the dial back puts the skin on again. A finished fruit plants a seed.
#include "app.h"

struct Colour { uint8_t r, g, b; };
struct Fruit { const char* name; Colour skin, flesh; };
static const Fruit FRUITS[] = {
  {"Potato", {214, 138, 62},  {255, 236, 170}},
  {"Apple",  {222, 50, 62},   {255, 244, 208}},
  {"Orange", {255, 150, 30},  {255, 212, 128}},
  {"Pear",   {150, 190, 60},  {246, 244, 190}},
};
static const int FRUIT_COUNT = 4;

static const int CX = 112, CY = 138, RAD_X = 56, RAD_Y = 70;
static const int STRIPS = 10;               // strips of peel round the fruit
static const int CLICKS_PER_STRIP = 6;      // dial clicks to shave one strip
static const int CLICKS = STRIPS * CLICKS_PER_STRIP;
static const int COLS = 2 * RAD_X + 1;
static const uint16_t BLACK = 0x0000;

// The fruit's shape is worked out once: for every pixel, where on the surface it looks
// (angles as 0..255) and which of four flat tones the light gives it. Tone 0 is outside.
struct Texel { uint8_t latitude; int8_t longitude; uint8_t tone; };
static Texel* shape = nullptr;

static int progress = 0;        // dial clicks so far
static float shown = 0;         // smoothed, so the peeler glides between clicks
static float spin = 0;          // which way the fruit faces, 256 = full turn
static int fruit = 0;
static bool done = false;

// A strip of peel that has just come off and is falling away
struct Scrap { float x, y, vy; bool live; };
static Scrap scraps[4];

static void buildShape() {
  shape = (Texel*)ps_malloc(sizeof(Texel) * COLS * (2 * RAD_Y + 1));
  if (!shape) return;
  for (int dy = -RAD_Y; dy <= RAD_Y; dy++) {
    for (int dx = -RAD_X; dx <= RAD_X; dx++) {
      Texel& t = shape[(dy + RAD_Y) * COLS + dx + RAD_X];
      float nx = (float)dx / RAD_X, ny = (float)dy / RAD_Y;
      float nz2 = 1.0f - nx * nx - ny * ny;
      if (nz2 < 0) { t.tone = 0; continue; }
      float nz = sqrtf(nz2);
      t.latitude = (uint8_t)(acosf(-ny) / PI * 255.0f);          // 0 at the top
      t.longitude = (int8_t)(atan2f(nx, nz) / TWO_PI * 256.0f);
      float lit = -0.50f * nx - 0.45f * ny + 0.74f * nz;          // light from the upper left
      t.tone = lit > 0.80f ? 4 : lit > 0.38f ? 3 : lit > 0.08f ? 2 : 1;
    }
  }
}

void peelEnter() {
  if (!shape) buildShape();
}

static void dropScrap(int x, int y) {
  for (Scrap& s : scraps)
    if (!s.live) { s = {(float)x, (float)y, 1.0f, true}; return; }
}

void peelUpdate(const Input& in) {
  if (done) {
    if (in.select) { fruit = (fruit + 1) % FRUIT_COUNT; progress = 0; shown = 0; done = false; }
    return;
  }
  int before = progress / CLICKS_PER_STRIP;
  progress = constrain(progress + in.turn, 0, CLICKS);
  if (progress / CLICKS_PER_STRIP > before) dropScrap(CX + 10, CY + RAD_Y - 6);
  if (progress == CLICKS) {
    done = true;
    gardenAddSeed();
    burst(CX, CY, WHITE, 12);
    burst(CX, CY, PINK, 12);
  }
}

static uint16_t shade(Colour c, int tone) {
  static const int LEVEL[] = {0, 120, 180, 256, 256};
  int r = c.r * LEVEL[tone] >> 8, g = c.g * LEVEL[tone] >> 8, b = c.b * LEVEL[tone] >> 8;
  if (tone == 4) { r += (255 - r) / 3; g += (255 - g) / 3; b += (255 - b) / 3; }   // highlight
  return rgb(r, g, b);
}

// `strip` strips are fully peeled, and the next one is peeled down to `cut` (0..255).
static void drawFruit(const Fruit& f, int strip, int cut, uint8_t facing) {
  if (!shape) return;
  uint16_t skin[5], flesh[5];
  for (int i = 1; i <= 4; i++) { skin[i] = shade(f.skin, i); flesh[i] = shade(f.flesh, i); }

  canvas.startWrite();
  for (int dy = -RAD_Y; dy <= RAD_Y; dy++) {
    const Texel* row = shape + (dy + RAD_Y) * COLS;
    for (int dx = -RAD_X; dx <= RAD_X; dx++) {
      const Texel& t = row[dx + RAD_X];
      if (t.tone == 0) continue;
      uint8_t around = (uint8_t)(t.longitude + facing);
      int wedge = around * STRIPS >> 8;
      bool covered = wedge > strip || (wedge == strip && t.latitude > cut);
      uint16_t c;
      if (!covered) c = flesh[t.tone];
      else if (wedge == strip && t.latitude - cut < 5) c = skin[1];                 // cut edge
      else if (((around >> 3) * 7 + (t.latitude >> 3) * 13) % 23 == 0 &&
               (around & 7) > 2 && (around & 7) < 5 && (t.latitude & 7) > 2 && (t.latitude & 7) < 5)
        c = skin[1];                                                               // speckle
      else c = skin[t.tone];
      canvas.writePixel(CX + dx, CY + dy, c);
    }
  }
  canvas.endWrite();
}

// The peeler, as white outlines. (x, y) is the middle of the blade; the handle points up
// and to the right.
static void drawPeeler(int x, int y) {
  static const int8_t OUTLINE[][2] = {{-3, -20}, {18, -20}, {33, -8}, {93, -6}, {100, 0}, {93, 6}, {33, 8}, {18, 20}, {-3, 20}};
  static const int COUNT = sizeof(OUTLINE) / sizeof(OUTLINE[0]);
  const float c = 0.819f, s = -0.574f;                 // turned 35 degrees anticlockwise
  auto px = [&](float lx, float ly) { return x + (int)(lx * c - ly * s); };
  auto py = [&](float lx, float ly) { return y + (int)(lx * s + ly * c); };
  auto line = [&](float ax, float ay, float bx, float by) {            // two pixels thick
    canvas.drawLine(px(ax, ay), py(ax, ay), px(bx, by), py(bx, by), WHITE);
    canvas.drawLine(px(ax, ay), py(ax, ay) + 1, px(bx, by), py(bx, by) + 1, WHITE);
  };
  for (int i = 0; i < COUNT; i++) {
    int j = (i + 1) % COUNT;
    line(OUTLINE[i][0], OUTLINE[i][1], OUTLINE[j][0], OUTLINE[j][1]);
  }
  line(3, -20, 3, 20);                                    // blade
  line(9, -20, 9, 20);
  canvas.drawCircle(px(84, 0), py(84, 0), 3, WHITE);      // hole in the handle
}

void peelDraw() {
  const Fruit& f = FRUITS[fruit];
  shown += (progress - shown) * 0.35f;
  float strips = shown / CLICKS_PER_STRIP;
  int strip = min((int)strips, STRIPS);
  float down = strips - strip;                          // 0 at the top of the strip, 1 at the bottom
  if (progress % CLICKS_PER_STRIP == 0 && fabsf(progress - shown) < 0.05f) down = 0;

  // Turn the fruit so the strip being cut faces the front
  float target = (min(progress / CLICKS_PER_STRIP, STRIPS - 1) + 0.5f) * 256.0f / STRIPS;
  if (done) target = spin + 3;
  spin += (target - spin) * (done ? 1.0f : 0.25f);

  canvas.fillScreen(BLACK);
  drawFruit(f, done ? STRIPS : strip, (int)(down * 255), (uint8_t)(int)spin);

  if (!done) {
    int bladeY = CY - (int)(RAD_Y * cosf(down * PI));
    if (progress == 0 || down == 0) bladeY = CY - RAD_Y - 12;      // waiting above the fruit
    int bladeX = CX + 4;
    if (down > 0.02f) {                                         // the curl coming off the blade
      uint16_t curl = shade(f.skin, 2);
      int length = (int)(down * 26);
      for (int i = 0; i < length; i += 3)
        canvas.fillCircle(bladeX + 8 + (int)(sinf(i * 0.3f) * 3), bladeY + 4 + i, 3, curl);
    }
    drawPeeler(bladeX, bladeY);
  }

  for (Scrap& s : scraps) {
    if (!s.live) continue;
    s.y += s.vy; s.vy += 0.6f; s.x += 0.8f;
    if (s.y > LCD_HEIGHT + 10) { s.live = false; continue; }
    for (int i = 0; i < 4; i++)
      canvas.fillCircle((int)s.x + (i % 2) * 4, (int)s.y + i * 5, 3, shade(f.skin, 3));
  }

  if (done) {
    label("Seed planted!", 120, 236, &font::body, PINK);
    label("Press the dial for another", 120, 258, &font::small, WHITE);
  } else if (progress == 0) {
    label("Turn the dial to peel", 120, 250, &font::small, WHITE);
  }
}
