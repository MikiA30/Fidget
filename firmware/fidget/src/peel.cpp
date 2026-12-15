// Fruit Peel: a 3D fruit that turns as the dial peels one long spiral off it.
// Turning back winds the peel on again. A finished fruit plants a seed in the garden.
#include "app.h"

struct Colour { uint8_t r, g, b; };
struct Fruit { const char* name; Colour skin, flesh; };
static const Fruit FRUITS[] = {
  {"Apple",  {226, 52, 66},   {255, 242, 205}},
  {"Orange", {255, 146, 36},  {255, 208, 130}},
  {"Lime",   {112, 186, 62},  {226, 244, 170}},
  {"Plum",   {126, 66, 158},  {250, 206, 150}},
};
static const int FRUIT_COUNT = 4;

static const int CX = 120, CY = 146, R = 68;
static const int TURNS = 5;                 // times the peel winds round the fruit
static const int CLICKS_PER_TURN = 12;      // dial clicks to peel once round
static const int CLICKS = (TURNS + 1) * CLICKS_PER_TURN;
static const int CUT_ANGLE = 18;            // where the cut sits, right of centre (256 = full circle)

// The sphere is worked out once: for every pixel of the disc, where on the fruit it is
// looking and how brightly that spot is lit. Angles are stored as 0..255.
struct Texel { uint8_t latitude; int8_t longitude; uint8_t light, shine; };
static Texel* sphere = nullptr;

static int fruit = 0;
static int progress = 0;        // dial clicks so far
static float shown = 0;         // the same, smoothed so the fruit glides between clicks
static bool done = false;
static uint8_t idleSpin = 0;

static void buildSphere() {
  sphere = (Texel*)ps_malloc(sizeof(Texel) * (2 * R + 1) * (2 * R + 1));
  if (!sphere) return;
  for (int dy = -R; dy <= R; dy++) {
    for (int dx = -R; dx <= R; dx++) {
      Texel& t = sphere[(dy + R) * (2 * R + 1) + dx + R];
      float nx = (float)dx / R, ny = (float)dy / R;
      float nz2 = 1.0f - nx * nx - ny * ny;
      if (nz2 < 0) { t.light = 0; continue; }           // outside the fruit
      float nz = sqrtf(nz2);
      t.latitude = (uint8_t)(acosf(-ny) / PI * 255.0f);  // 0 at the top, 255 at the bottom
      t.longitude = (int8_t)(atan2f(nx, nz) / TWO_PI * 256.0f);
      float lit = max(0.0f, -0.42f * nx - 0.52f * ny + 0.74f * nz);   // light from the upper left
      t.light = (uint8_t)(120 + lit * 135);
      t.shine = (uint8_t)(powf(lit, 24) * 150);
    }
  }
}

void peelEnter() {
  if (!sphere) buildSphere();
}

void peelUpdate(const Input& in) {
  if (done) {
    if (in.select) { fruit = (fruit + 1) % FRUIT_COUNT; progress = 0; shown = 0; done = false; }
    return;
  }
  progress = constrain(progress + in.turn, 0, CLICKS);
  if (progress == CLICKS) {
    done = true;
    gardenAddSeed();
    burst(CX, CY, rgb(FRUITS[fruit].skin.r, FRUITS[fruit].skin.g, FRUITS[fruit].skin.b), 14);
    burst(CX, CY, PINK, 10);
  }
}

// Draws the fruit. `peeled` is how far along the spiral the cut has got, 256 per turn.
// A spot on the fruit is still covered if its place along the spiral is past the cut.
static void drawFruit(const Fruit& f, int peeled, uint8_t spin) {
  if (!sphere) return;
  canvas.startWrite();
  for (int dy = -R; dy <= R; dy++) {
    const Texel* row = sphere + (dy + R) * (2 * R + 1);
    for (int dx = -R; dx <= R; dx++) {
      const Texel& t = row[dx + R];
      if (t.light == 0) continue;
      uint8_t around = (uint8_t)(t.longitude + spin);
      int winding = ((t.latitude * TURNS - around) >> 8) + 1;
      int place = winding * 256 + around;
      bool covered = place >= peeled;

      Colour c = covered ? f.skin : f.flesh;
      int light = t.light;
      if (covered && ((around * 5 + t.latitude) & 31) < 3) light -= 22;       // streaks in the skin
      if (covered && place - peeled < 10) light -= 40;                        // shadow at the cut edge
      int shine = covered ? t.shine : t.shine / 3;
      int r = c.r * light >> 8, g = c.g * light >> 8, b = c.b * light >> 8;
      r += (255 - r) * shine >> 8; g += (255 - g) * shine >> 8; b += (255 - b) * shine >> 8;
      canvas.writePixel(CX + dx, CY + dy, rgb(r, g, b));
    }
  }
  canvas.endWrite();
}

void peelDraw() {
  const Fruit& f = FRUITS[fruit];
  shown += (progress - shown) * 0.3f;
  int peeled = (int)(shown * 256 / CLICKS_PER_TURN);
  // Keep the cut facing the front, so the fruit turns under it. Spin gently once finished.
  if (done) idleSpin += 2;
  uint8_t spin = done ? idleSpin : (uint8_t)(peeled - CUT_ANGLE);

  canvas.fillScreen(SOFT);
  label(f.name, CX, 36, &font::heading, INK);
  canvas.fillEllipse(CX, CY + R + 8, 50, 6, rgb(244, 214, 228));           // shadow
  canvas.fillRoundRect(CX - 3, CY - R - 12, 6, 18, 2, rgb(120, 84, 60));   // stem
  canvas.fillEllipse(CX + 13, CY - R - 8, 10, 5, LEAF);
  drawFruit(f, done ? (TURNS + 2) * 256 : peeled, spin);

  // The loose end of the peel, hanging from the cut
  if (progress > 0 && !done) {
    float down = constrain((peeled / 256.0f - 0.5f) / TURNS, 0.0f, 1.0f);   // 0 top, 1 bottom
    int x = CX + (int)(R * sinf(down * PI) * 0.43f);
    int y = CY - (int)(R * cosf(down * PI));
    int length = min(progress * 2, 64);
    float sway = millis() / 300.0f;
    uint16_t ribbon = rgb(f.skin.r * 4 / 5, f.skin.g * 4 / 5, f.skin.b * 4 / 5);
    for (int i = 0; i < length && y + i < 262; i += 3)
      canvas.fillCircle(x + (int)(sinf(i * 0.15f + sway) * 5), y + i, 4, ribbon);
  }

  if (done) {
    label("Seed planted!", CX, 238, &font::body, PINK);
    label("Press the dial for another", CX, 259, &font::small, INK);
  } else if (progress == 0) {
    label("Turn the dial to peel", CX, 256, &font::small, INK);
  }
}
