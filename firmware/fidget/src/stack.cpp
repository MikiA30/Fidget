// Drop Stack: a falling-block puzzle. Fit the pieces together and full rows disappear.
// Turn the dial to slide the piece, press it to rotate, and press Key A to drop it.
#include "app.h"
#include <Preferences.h>

static const int COLS = 8, ROWS = 14, CELL = 16;
static const int LEFT = 16, TOP = 40;                 // top-left corner of the well
static const int LINES_PER_LEVEL = 6;
static const uint32_t CLEAR_MS = 220;

// A piece is up to four cells inside a small square box. Rotating turns the box.
struct Shape { uint8_t box, count; int8_t cells[4][2]; };
static const Shape SHAPES[] = {
  {3, 3, {{0, 1}, {1, 1}, {2, 1}}},                   // bar
  {2, 3, {{0, 0}, {0, 1}, {1, 1}}},                   // corner
  {2, 4, {{0, 0}, {1, 0}, {0, 1}, {1, 1}}},           // square
  {3, 4, {{1, 0}, {0, 1}, {1, 1}, {2, 1}}},           // tee
  {3, 4, {{2, 0}, {0, 1}, {1, 1}, {2, 1}}},           // hook
  {3, 4, {{0, 0}, {0, 1}, {1, 1}, {2, 1}}},           // hook, mirrored
  {3, 4, {{1, 0}, {2, 0}, {0, 1}, {1, 1}}},           // step
  {3, 4, {{0, 0}, {1, 0}, {1, 1}, {2, 1}}},           // step, mirrored
};
static const int SHAPE_COUNT = sizeof(SHAPES) / sizeof(SHAPES[0]);
static const uint16_t TINTS[] = {YELLOW, WHITE, rgb(255, 150, 0), rgb(255, 236, 140)};

struct Piece { Shape shape; int kind, x, y; };        // x, y: where the box sits in the well
enum Phase { DROPPING, CLEARING, OVER };

static uint8_t well[ROWS][COLS];                      // 0 is empty, otherwise tint + 1
static bool full[ROWS];
static Piece piece;
static int nextKind = 0;
static Phase phase = OVER;
static bool started = false, inMenu = true, paused = false;
static int menuChoice = 0;
static int level = 0, startLevel = 0, lines = 0, score = 0;
static int best = 0, reached = 1;                     // kept in flash
static uint32_t lastFall = 0, clearAt = 0;
static Preferences store;

static uint32_t fallEvery() { return max(110, 700 - level * 55); }   // ms per row

static bool fits(const Shape& s, int x, int y) {
  for (int i = 0; i < s.count; i++) {
    int cx = x + s.cells[i][0], cy = y + s.cells[i][1];
    if (cx < 0 || cx >= COLS || cy < 0 || cy >= ROWS || well[cy][cx]) return false;
  }
  return true;
}

static Shape turned(const Shape& s) {                 // a quarter turn clockwise
  Shape t = s;
  for (int i = 0; i < s.count; i++) {
    t.cells[i][0] = s.box - 1 - s.cells[i][1];
    t.cells[i][1] = s.cells[i][0];
  }
  return t;
}

static void saveBest() {
  if (score > best) { best = score; store.putInt("best", best); }
}

static void spawn() {
  piece.kind = nextKind;
  piece.shape = SHAPES[nextKind];
  piece.x = (COLS - piece.shape.box) / 2;
  piece.y = 0;
  nextKind = random(0, SHAPE_COUNT);
  lastFall = millis();
  phase = DROPPING;
  if (!fits(piece.shape, piece.x, piece.y)) { phase = OVER; saveBest(); }   // no room left
}

static void newGame(int fromLevel) {
  memset(well, 0, sizeof(well));
  memset(full, 0, sizeof(full));
  level = startLevel = fromLevel;
  lines = 0; score = 0;
  nextKind = random(0, SHAPE_COUNT);
  spawn();
}

// Fixes the piece into the well and looks for full rows
static void lock() {
  for (int i = 0; i < piece.shape.count; i++)
    well[piece.y + piece.shape.cells[i][1]][piece.x + piece.shape.cells[i][0]] = piece.kind % 4 + 1;
  bool any = false;
  for (int r = 0; r < ROWS; r++) {
    full[r] = true;
    for (int c = 0; c < COLS; c++) full[r] &= well[r][c] != 0;
    any |= full[r];
  }
  if (any) { phase = CLEARING; clearAt = millis(); }
  else spawn();
}

static void removeFullRows() {
  static const int POINTS[] = {0, 100, 300, 500, 800};
  int cleared = 0;
  for (int r = ROWS - 1; r >= 0; r--) {               // from the bottom up, closing the gaps
    if (full[r]) { cleared++; continue; }
    if (cleared) memcpy(well[r + cleared], well[r], COLS);
  }
  for (int r = 0; r < cleared; r++) memset(well[r], 0, COLS);
  memset(full, 0, sizeof(full));
  score += POINTS[min(cleared, 4)] * (level + 1);
  lines += cleared;
  level = startLevel + lines / LINES_PER_LEVEL;
  if (level + 1 > reached) { reached = level + 1; store.putInt("reached", reached); }
  saveBest();
  spawn();
}

// The menu lists "Continue" when a game is under way, then one entry per level reached.
static bool gameUnderWay() { return phase != OVER; }
static int menuCount() { return (gameUnderWay() ? 1 : 0) + reached; }

void stackEnter() {
  if (!started) {
    store.begin("stack", false);
    best = store.getInt("best", 0);
    reached = max(1, (int)store.getInt("reached", 1));
    started = true;
  }
  saveBest();
  inMenu = true;
  menuChoice = 0;
}

static void updateMenu(const Input& in) {
  int count = menuCount();
  menuChoice = ((menuChoice + in.turn) % count + count) % count;
  if (!in.select) return;
  int fromLevel = menuChoice - (gameUnderWay() ? 1 : 0);    // -1 means "Continue"
  if (fromLevel < 0) paused = true;                         // wait for a press before pieces fall
  else { newGame(fromLevel); paused = false; }
  inMenu = false;
}

void stackUpdate(const Input& in) {
  uint32_t now = millis();
  if (inMenu) { updateMenu(in); return; }
  if (paused) {
    if (in.select) { paused = false; lastFall = now; clearAt = now; }
    return;
  }

  switch (phase) {
    case DROPPING: {
      for (int step = abs(in.turn); step > 0; step--) {     // slide, one column per click
        int dir = in.turn > 0 ? 1 : -1;
        if (fits(piece.shape, piece.x + dir, piece.y)) piece.x += dir;
      }
      if (in.select) {                                      // rotate, nudging sideways off a wall
        Shape t = turned(piece.shape);
        for (int nudge : {0, -1, 1, -2, 2}) {
          if (!fits(t, piece.x + nudge, piece.y)) continue;
          piece.shape = t;
          piece.x += nudge;
          break;
        }
      }
      if (in.keyA) {                                        // drop all the way
        while (fits(piece.shape, piece.x, piece.y + 1)) { piece.y++; score += 2; }
        lock();
      } else if (now - lastFall >= fallEvery()) {
        lastFall = now;
        if (fits(piece.shape, piece.x, piece.y + 1)) piece.y++;
        else lock();
      }
      break;
    }
    case CLEARING:
      if (now - clearAt >= CLEAR_MS) removeFullRows();
      break;
    case OVER:
      if (in.select) stackEnter();                          // back to the menu
      break;
  }
}

static void drawCell(int col, int row, uint16_t colour) {
  canvas.fillRoundRect(LEFT + col * CELL + 1, TOP + row * CELL + 1, CELL - 2, CELL - 2, 3, colour);
}

static void drawMenu() {
  char text[32];
  canvas.fillScreen(BLACK);
  starsDraw();
  label("Drop Stack", 120, 46, &font::heading, YELLOW);
  snprintf(text, sizeof(text), "Best score  %d", best);
  label(text, 120, 82, &font::body, WHITE);
  snprintf(text, sizeof(text), "Highest level  %d", reached);
  label(text, 120, 106, &font::small, GREY);

  int count = menuCount();
  int first = constrain(menuChoice - 1, 0, max(0, count - 3));
  for (int row = 0; row < 3 && first + row < count; row++) {
    int item = first + row;
    int fromLevel = item - (gameUnderWay() ? 1 : 0);
    if (fromLevel < 0) snprintf(text, sizeof(text), "Continue");
    else if (fromLevel == 0) snprintf(text, sizeof(text), "New game");
    else snprintf(text, sizeof(text), "Start at level %d", fromLevel + 1);
    int y = 152 + row * 34;
    if (item == menuChoice) canvas.fillRoundRect(28, y - 15, 184, 30, 10, YELLOW);
    label(text, 120, y, &font::body, item == menuChoice ? BLACK : GREY);
  }
  if (first > 0) canvas.fillTriangle(120, 126, 114, 132, 126, 132, GREY);
  if (first + 3 < count) canvas.fillTriangle(120, 256, 114, 250, 126, 250, GREY);
}

void stackDraw() {
  char text[24];
  if (inMenu) { drawMenu(); return; }
  canvas.fillScreen(BLACK);
  canvas.drawRect(LEFT - 2, TOP - 2, COLS * CELL + 4, ROWS * CELL + 4, AMBER);

  bool flash = phase == CLEARING && (millis() / 60) % 2 == 0;
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++)
      if (well[r][c]) drawCell(c, r, full[r] && flash ? WHITE : (full[r] ? AMBER : TINTS[well[r][c] - 1]));

  if (phase == DROPPING) {
    int landing = piece.y;                                  // outline of where it will land
    while (fits(piece.shape, piece.x, landing + 1)) landing++;
    for (int i = 0; i < piece.shape.count; i++) {
      int cx = piece.x + piece.shape.cells[i][0], cy = landing + piece.shape.cells[i][1];
      canvas.drawRoundRect(LEFT + cx * CELL + 1, TOP + cy * CELL + 1, CELL - 2, CELL - 2, 3, AMBER);
    }
    for (int i = 0; i < piece.shape.count; i++)
      drawCell(piece.x + piece.shape.cells[i][0], piece.y + piece.shape.cells[i][1], TINTS[piece.kind % 4]);
  }

  // Side panel: next piece, score, level
  const int PANEL = 192;
  label("Next", PANEL, 50, &font::small, GREY);
  const Shape& next = SHAPES[nextKind];
  for (int i = 0; i < next.count; i++)
    canvas.fillRoundRect(PANEL - next.box * 6 + next.cells[i][0] * 12, 64 + next.cells[i][1] * 12, 10, 10, 2, TINTS[nextKind % 4]);
  label("Score", PANEL, 126, &font::small, GREY);
  snprintf(text, sizeof(text), "%d", score);
  label(text, PANEL, 146, &font::body, YELLOW);
  label("Level", PANEL, 182, &font::small, GREY);
  snprintf(text, sizeof(text), "%d", level + 1);
  label(text, PANEL, 202, &font::body, YELLOW);

  if (paused) {
    canvas.fillRoundRect(22, 126, 116, 44, 10, BLACK);
    canvas.drawRoundRect(22, 126, 116, 44, 10, YELLOW);
    label("Press the dial", 80, 148, &font::small, YELLOW);
  } else if (phase == OVER) {
    canvas.fillRoundRect(30, 96, 180, 120, 14, BLACK);
    canvas.drawRoundRect(30, 96, 180, 120, 14, YELLOW);
    label("Game over", 120, 120, &font::heading, YELLOW);
    snprintf(text, sizeof(text), "Score %d", score);
    label(text, 120, 150, &font::body, WHITE);
    snprintf(text, sizeof(text), "Best %d", best);
    label(text, 120, 172, &font::small, GREY);
    label("Press the dial", 120, 196, &font::small, GREY);
  }
}
