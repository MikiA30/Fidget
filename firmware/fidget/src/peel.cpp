// Fruit Peel: a peeler shaves one strip of skin per pass, top to bottom, and the fruit
// turns to offer the next strip. Drawn flat-shaded on black, with a line-art peeler.
// Turning the dial back puts the skin on again. A finished fruit plants a seed.
#include "app.h"

struct Colour { uint8_t r, g, b; };
enum Kind { APPLE, ORANGE, PEAR, LEMON };
struct Fruit { Kind kind; Colour skin, flesh; int halfWidth, halfHeight; };
static const Fruit FRUITS[] = {
  {APPLE,  {220, 44, 58},   {255, 244, 208}, 64, 60},
  {ORANGE, {255, 140, 24},  {255, 196, 96},  62, 62},
  {PEAR,   {168, 196, 60},  {250, 246, 196}, 56, 74},
  {LEMON,  {250, 214, 50},  {255, 246, 170}, 50, 68},
};
static const int FRUIT_COUNT = 4;

static const int CX = 112, CY = 142;
static const int MAX_W = 64, MAX_H = 74;    // room for the biggest fruit
static const int COLS = 2 * MAX_W + 1;
static const int STRIPS = 10;               // strips of peel round the fruit
static const int CLICKS_PER_STRIP = 6;      // dial clicks to shave one strip
static const int CLICKS = STRIPS * CLICKS_PER_STRIP;
static const uint16_t BLACK = 0x0000;

// Each fruit is a shape spun round its core. This gives its width, 0..1, at a height
// running from 0 (top) to 1 (bottom).
static float outline(Kind kind, float t) {
  float round = sqrtf(max(0.0f, 1.0f - (2 * t - 1) * (2 * t - 1)));
  switch (kind) {
    case APPLE: return powf(round, 0.7f) * (1.0f - 0.14f * t);            // broad shoulders
    case PEAR: {
      float belly = constrain((t - 0.10f) / 0.55f, 0.0f, 1.0f);
      belly = belly * belly * (3 - 2 * belly);
      return powf(round, 0.6f) * (0.48f + 0.52f * belly);                 // narrow neck
    }
    case LEMON: return powf(sinf(t * PI), 0.85f);                         // pointed ends
    default: return round;
  }
}

// The shape is worked out once per fruit: for every pixel, where on the surface it looks
// (angles as 0..255) and which of four flat tones the light gives it. Tone 0 is outside.
struct Texel { uint8_t latitude; int8_t longitude; uint8_t tone; };
static Texel* shape = nullptr;
static int shapeFor = -1;

static int progress = 0;        // dial clicks so far
static float shown = 0;         // smoothed, so the peeler glides between clicks
static float spin = 0;          // which way the fruit faces, 256 = full turn
static int fruit = 0;
static bool done = false;

// A strip of peel that has just come off and is falling away
struct Scrap { float x, y, vy; bool live; };
static Scrap scraps[4];

static void buildShape(const Fruit& f) {
  if (!shape) shape = (Texel*)ps_malloc(sizeof(Texel) * COLS * (2 * MAX_H + 1));
  if (!shape) return;
  for (int dy = -MAX_H; dy <= MAX_H; dy++) {
    float t = (dy + f.halfHeight) / (2.0f * f.halfHeight);
    bool inside = t > 0 && t < 1;
    float width = inside ? f.halfWidth * outline(f.kind, t) : 0;
    float slope = inside ? f.halfWidth * (outline(f.kind, t + 0.01f) - outline(f.kind, t - 0.01f)) / (0.02f * 2 * f.halfHeight) : 0;
    slope = constrain(slope, -3.0f, 3.0f);
    float scale = 1.0f / sqrtf(1 + slope * slope);
    for (int dx = -MAX_W; dx <= MAX_W; dx++) {
      Texel& texel = shape[(dy + MAX_H) * COLS + dx + MAX_W];
      texel.tone = 0;
      if (width < 1 || abs(dx) > width) continue;
      float nx = dx / width, nz = sqrtf(1.0f - nx * nx);
      texel.latitude = (uint8_t)(t * 255);
      texel.longitude = (int8_t)(atan2f(nx, nz) / TWO_PI * 256.0f);
      float lit = (-0.50f * nx + 0.45f * slope + 0.74f * nz) * scale;      // light from the upper left
      texel.tone = lit > 0.80f ? 4 : lit > 0.38f ? 3 : lit > 0.08f ? 2 : 1;
    }
  }
  shapeFor = &f - FRUITS;
}

void peelEnter() {}

void peelUpdate(const Input& in) {
  if (done) {
    if (in.select) { fruit = (fruit + 1) % FRUIT_COUNT; progress = 0; shown = 0; spin = 0; done = false; }
    return;
  }
  progress = constrain(progress + in.turn, 0, CLICKS);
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

// Marks that make each skin look like itself: streaks on the apple, pores on the citrus,
// freckles on the pear.
static bool skinMark(Kind kind, uint8_t around, uint8_t latitude) {
  bool dot = (around & 7) > 2 && (around & 7) < 5 && (latitude & 7) > 2 && (latitude & 7) < 5;
  int cell = (around >> 3) * 7 + (latitude >> 3) * 13;
  switch (kind) {
    case APPLE: return latitude > 24 && latitude < 200 && ((around * 3 + (latitude >> 3)) & 31) == 0;
    case PEAR:  return dot && cell % 11 == 0;
    default:    return dot && cell % 3 == 0;
  }
}

// `strip` strips are fully peeled, and the next one is peeled down to `cut` (0..255).
static void drawFruit(const Fruit& f, int strip, int cut, uint8_t facing) {
  if (!shape) return;
  uint16_t skin[5], flesh[5];
  for (int i = 1; i <= 4; i++) { skin[i] = shade(f.skin, i); flesh[i] = shade(f.flesh, i); }

  canvas.startWrite();
  for (int dy = -f.halfHeight; dy <= f.halfHeight; dy++) {
    const Texel* row = shape + (dy + MAX_H) * COLS;
    for (int dx = -f.halfWidth; dx <= f.halfWidth; dx++) {
      const Texel& t = row[dx + MAX_W];
      if (t.tone == 0) continue;
      uint8_t around = (uint8_t)(t.longitude + facing);
      int wedge = around * STRIPS >> 8;
      bool covered = wedge > strip || (wedge == strip && t.latitude >= cut);
      uint16_t c;
      if (!covered) {
        bool pith = f.kind == ORANGE && around % 26 < 2;          // the lines between segments
        c = pith ? WHITE : flesh[t.tone];
      }
      else if (wedge == strip && cut > 0 && t.latitude - cut < 5) c = skin[1];     // cut edge
      else if (skinMark(f.kind, around, t.latitude)) c = skin[max(1, t.tone - 1)];
      else c = skin[t.tone];
      canvas.writePixel(CX + dx, CY + dy, c);
    }
  }
  canvas.endWrite();
}

// Stalk and leaf, drawn first so the fruit sits in front of them
static void drawTop(const Fruit& f) {
  int top = CY - f.halfHeight;
  const uint16_t STALK = rgb(124, 84, 52);
  switch (f.kind) {
    case APPLE:
      canvas.fillRoundRect(CX - 2, top - 8, 5, 22, 2, STALK);
      canvas.fillEllipse(CX + 15, top - 2, 13, 6, LEAF);
      canvas.drawLine(CX + 4, top - 1, CX + 26, top - 3, rgb(60, 130, 60));
      break;
    case PEAR:
      canvas.fillRoundRect(CX - 2, top - 14, 5, 22, 2, STALK);
      break;
    case ORANGE:
      canvas.fillEllipse(CX + 12, top + 2, 12, 5, LEAF);
      canvas.fillCircle(CX, top + 2, 4, rgb(70, 140, 60));
      break;
    case LEMON:
      canvas.fillCircle(CX, top + 3, 5, shade(f.skin, 2));          // the nubs at each end
      canvas.fillCircle(CX, CY + f.halfHeight - 3, 5, shade(f.skin, 1));
      break;
  }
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
  if (shapeFor != fruit) buildShape(f);

  // Everything on screen follows `shown`, which chases the dial and then lands on it exactly.
  shown += (progress - shown) * 0.35f;
  if (fabsf(progress - shown) < 0.03f) shown = progress;
  int strip = min((int)(shown / CLICKS_PER_STRIP), STRIPS);
  float down = shown / CLICKS_PER_STRIP - strip;        // 0 at the top of the strip, 1 at the bottom

  // A strip has just come off: let the scrap fall
  static int lastStrip = 0;
  if (strip > lastStrip) {
    for (Scrap& s : scraps)
      if (!s.live) { s = {(float)CX + 10, (float)CY + f.halfHeight - 8, 1.0f, true}; break; }
  }
  lastStrip = strip;

  // Turn the fruit so the strip being cut faces the front. It spins freely once finished.
  if (done) spin += 3;
  else spin += ((min(strip, STRIPS - 1) + 0.5f) * 256.0f / STRIPS - spin) * 0.25f;

  canvas.fillScreen(BLACK);
  drawTop(f);
  drawFruit(f, done ? STRIPS : strip, (int)(down * 255), (uint8_t)(int)spin);

  if (!done) {
    bool waiting = down == 0;                           // hovering above, ready for the next strip
    int bladeX = CX + 4;
    int bladeY = waiting ? CY - f.halfHeight - 14 : CY - f.halfHeight + (int)(down * 2 * f.halfHeight);
    if (!waiting) {                                     // the curl coming off the blade
      uint16_t curl = shade(f.skin, 2);
      for (int i = 0; i < (int)(down * 26); i += 3)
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
    label("Seed planted!", 120, 240, &font::body, PINK);
    label("Press the dial for another", 120, 260, &font::small, WHITE);
  } else if (progress == 0) {
    label("Turn the dial to peel", 120, 252, &font::small, WHITE);
  }
}
