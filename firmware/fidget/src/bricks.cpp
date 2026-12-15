// Brick Bounce: the dial slides the paddle, the ball clears the bricks.
// Marked bricks drop a capsule: one splits every ball in three, the other widens the paddle.
#include "app.h"
#include <Preferences.h>

static const int COLS = 6, ROWS = 6;
static const int BRICK_W = 32, BRICK_H = 12, GAP = 3, LEFT = 16, TOP = 52;
static const int CEILING = 42;               // the ball bounces off this line, below the score
static const int PADDLE_Y = 252, PADDLE_H = 6;
static const int BALL_R = 4, MAX_BALLS = 12, MAX_DROPS = 4;
static const int START_LIVES = 3;
static const uint32_t WIDE_MS = 12000;

// Brick kinds. In the level maps: '.' empty, '1' plain, '2' takes two hits,
// 'M' drops multi-ball, 'W' drops wide paddle.
enum : uint8_t { EMPTY, PLAIN, STRONG, MULTI, WIDE };
static const int LEVEL_COUNT = 5;
static const char* const LEVELS[LEVEL_COUNT][ROWS] = {
  {"......", "111111", "1M11M1", "111111", "......", "......"},
  {"1.11.1", "121121", "1M11W1", "121121", "1.11.1", "......"},
  {"222222", "1....1", "1.MM.1", "1....1", "111111", "..W..."},
  {"1.1.1.", ".2.2.2", "M.1.1.", ".2.2.W", "1.1.1.", ".1.1.1"},
  {"222222", "2M11M2", "21WW12", "211112", "222222", "......"},
};

struct Ball { float x, y, vx, vy; bool live; };
struct Drop { float x, y; uint8_t kind; bool live; };
enum Phase { READY, PLAYING, CLEARED, OVER };

static uint8_t bricks[ROWS][COLS];
static int bricksLeft = 0;
static Ball balls[MAX_BALLS];
static Drop drops[MAX_DROPS];
static Phase phase = OVER;
static bool started = false;
static int level = 0, lives = 0, score = 0, best = 0;
static float speed = 3.0f;                   // pixels per frame
static float paddleX = 120, paddleTarget = 120;
static uint32_t wideUntil = 0, phaseAt = 0, lastFrame = 0;
static Preferences store;

static int paddleHalf() { return millis() < wideUntil ? 38 : 24; }
static int brickX(int col) { return LEFT + col * (BRICK_W + GAP); }
static int brickY(int row) { return TOP + row * (BRICK_H + GAP); }

// Points the ball along `angle` (0 is straight up, positive leans right) at full speed
static void aim(Ball& b, float angle, bool upwards) {
  angle = constrain(angle, -1.05f, 1.05f);                 // never flatter than 60 degrees
  b.vx = speed * sinf(angle);
  b.vy = speed * cosf(angle) * (upwards ? -1 : 1);
}

static void parkBall() {
  for (Ball& b : balls) b.live = false;
  for (Drop& d : drops) d.live = false;
  balls[0] = {paddleX, (float)(PADDLE_Y - BALL_R), 0, 0, true};
  wideUntil = 0;
  phase = READY;
}

static void loadLevel() {
  bricksLeft = 0;
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      char ch = LEVELS[level % LEVEL_COUNT][r][c];
      uint8_t kind = ch == '1' ? PLAIN : ch == '2' ? STRONG : ch == 'M' ? MULTI : ch == 'W' ? WIDE : EMPTY;
      bricks[r][c] = kind;
      if (kind != EMPTY) bricksLeft++;
    }
  }
  speed = min(3.0f + 0.25f * level, 5.0f);                  // a little faster every level
  parkBall();
}

static void newGame() {
  level = 0; score = 0; lives = START_LIVES;
  paddleX = paddleTarget = 120;
  loadLevel();
}

void bricksEnter() {
  if (!started) {
    store.begin("bricks", false);
    best = store.getInt("best", 0);
    started = true;
  }
  if (phase == OVER) newGame();
  lastFrame = millis();
}

static void multiBall() {
  bool original[MAX_BALLS];
  for (int i = 0; i < MAX_BALLS; i++) original[i] = balls[i].live;
  for (int i = 0; i < MAX_BALLS; i++) {
    if (!original[i]) continue;
    Ball source = balls[i];
    bool upwards = source.vy < 0;
    float angle = atan2f(source.vx, fabsf(source.vy));      // how far it leans from straight
    for (float lean : {-0.5f, 0.5f}) {
      for (Ball& fresh : balls) {
        if (fresh.live) continue;
        fresh = source;
        aim(fresh, angle + lean, upwards);
        break;
      }
    }
  }
}

static void hitBrickAt(int r, int c) {
  uint8_t kind = bricks[r][c];
  int cx = brickX(c) + BRICK_W / 2, cy = brickY(r) + BRICK_H / 2;
  if (kind == STRONG) {                                     // first hit only cracks it
    bricks[r][c] = PLAIN;
    score += 5;
    burst(cx, cy, WHITE, 3);
    return;
  }
  bricks[r][c] = EMPTY;
  bricksLeft--;
  score += 10;
  burst(cx, cy, YELLOW, 6);
  if (kind == MULTI || kind == WIDE) {
    for (Drop& d : drops)
      if (!d.live) { d = {(float)cx, (float)cy, kind, true}; break; }
  }
}

// True if the ball is touching a brick. That brick takes the hit.
static bool touchesBrick(const Ball& b) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      if (bricks[r][c] == EMPTY) continue;
      float nearX = constrain(b.x, (float)brickX(c), (float)(brickX(c) + BRICK_W));
      float nearY = constrain(b.y, (float)brickY(r), (float)(brickY(r) + BRICK_H));
      float dx = b.x - nearX, dy = b.y - nearY;
      if (dx * dx + dy * dy <= BALL_R * BALL_R) { hitBrickAt(r, c); return true; }
    }
  }
  return false;
}

// Moves one ball a part of a frame. Sideways and up-down are done separately, so it is
// always clear which way to bounce.
static void moveBall(Ball& b, float part) {
  b.x += b.vx * part;
  if (b.x < BALL_R) { b.x = BALL_R; b.vx = fabsf(b.vx); }
  if (b.x > LCD_WIDTH - BALL_R) { b.x = LCD_WIDTH - BALL_R; b.vx = -fabsf(b.vx); }
  if (touchesBrick(b)) { b.x -= b.vx * part; b.vx = -b.vx; }

  b.y += b.vy * part;
  if (b.y < CEILING + BALL_R) { b.y = CEILING + BALL_R; b.vy = fabsf(b.vy); }
  if (touchesBrick(b)) { b.y -= b.vy * part; b.vy = -b.vy; }

  // Off the paddle: where it lands decides the angle it leaves at
  int half = paddleHalf();
  if (b.vy > 0 && b.y + BALL_R >= PADDLE_Y && b.y - BALL_R <= PADDLE_Y + PADDLE_H &&
      fabsf(b.x - paddleX) <= half + BALL_R) {
    aim(b, (b.x - paddleX) / half * 1.05f, true);
    b.y = PADDLE_Y - BALL_R;
  }
  if (b.y - BALL_R > LCD_HEIGHT) b.live = false;            // fell past the paddle
}

void bricksUpdate(const Input& in) {
  uint32_t now = millis();
  float frames = constrain((now - lastFrame) / 33.0f, 0.5f, 2.0f);   // keeps the pace steady
  lastFrame = now;

  int half = paddleHalf();
  paddleTarget = constrain(paddleTarget + in.turn * 14, (float)(half + 2), (float)(LCD_WIDTH - half - 2));
  paddleX += (paddleTarget - paddleX) * 0.45f;
  paddleX = constrain(paddleX, (float)(half + 2), (float)(LCD_WIDTH - half - 2));

  switch (phase) {
    case READY:
      balls[0].x = paddleX;
      if (in.select) {
        aim(balls[0], random(-40, 41) / 100.0f, true);
        phase = PLAYING;
      }
      break;

    case PLAYING: {
      for (Ball& b : balls) {
        if (!b.live) continue;
        for (int i = 0; i < 2 && b.live; i++) moveBall(b, frames * 0.5f);
      }
      for (Drop& d : drops) {
        if (!d.live) continue;
        d.y += 2.2f * frames;
        if (d.y > LCD_HEIGHT + 10) d.live = false;
        else if (d.y >= PADDLE_Y - 4 && d.y <= PADDLE_Y + PADDLE_H + 6 && fabsf(d.x - paddleX) <= half + 9) {
          d.live = false;
          burst((int)d.x, PADDLE_Y, WHITE, 8);
          if (d.kind == MULTI) multiBall(); else wideUntil = now + WIDE_MS;
        }
      }
      if (bricksLeft == 0) {
        phase = CLEARED;
        phaseAt = now;
        burst(120, 120, YELLOW, 20);
        break;
      }
      bool anyLive = false;
      for (Ball& b : balls) anyLive |= b.live;
      if (!anyLive) {
        if (--lives > 0) parkBall();
        else {
          phase = OVER;
          if (score > best) { best = score; store.putInt("best", best); }
        }
      }
      break;
    }

    case CLEARED:
      if (now - phaseAt > 1200) { level++; loadLevel(); }
      break;

    case OVER:
      if (in.select) newGame();
      break;
  }

  // The paddle may just have widened, so make sure it is still fully on screen
  half = paddleHalf();
  paddleTarget = constrain(paddleTarget, (float)(half + 2), (float)(LCD_WIDTH - half - 2));
  paddleX = constrain(paddleX, (float)(half + 2), (float)(LCD_WIDTH - half - 2));
}

static void drawMark(uint8_t kind, int cx, int cy) {
  if (kind == MULTI) {
    for (int i = -1; i <= 1; i++) canvas.fillCircle(cx + i * 6, cy, 2, BLACK);
  } else if (kind == WIDE) {
    canvas.fillRect(cx - 9, cy - 1, 18, 3, BLACK);
  }
}

void bricksDraw() {
  char text[24];
  canvas.fillScreen(BLACK);

  // Score in the middle, level to its left, lives to its right
  snprintf(text, sizeof(text), "%d", score);
  label(text, 120, 24, &font::body, YELLOW);
  snprintf(text, sizeof(text), "L%d", level + 1);
  label(text, 66, 25, &font::small, GREY);
  for (int i = 0; i < lives; i++) canvas.fillCircle(164 + i * 11, 25, 3, WHITE);
  canvas.drawFastHLine(10, CEILING - 3, LCD_WIDTH - 20, AMBER);

  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      uint8_t kind = bricks[r][c];
      if (kind == EMPTY) continue;
      uint16_t colour = kind == STRONG ? WHITE : YELLOW;
      canvas.fillRoundRect(brickX(c), brickY(r), BRICK_W, BRICK_H, 3, colour);
      drawMark(kind, brickX(c) + BRICK_W / 2, brickY(r) + BRICK_H / 2);
    }
  }

  for (const Drop& d : drops) {
    if (!d.live) continue;
    canvas.fillRoundRect((int)d.x - 13, (int)d.y - 6, 26, 12, 6, WHITE);
    drawMark(d.kind, (int)d.x, (int)d.y);
  }

  int half = paddleHalf();
  uint16_t paddle = half > 24 ? YELLOW : WHITE;
  canvas.fillRoundRect((int)paddleX - half, PADDLE_Y, 2 * half, PADDLE_H, 3, paddle);
  for (const Ball& b : balls)
    if (b.live) canvas.fillCircle((int)b.x, (int)b.y, BALL_R, WHITE);

  if (phase == READY) {
    label("Turn to move", 120, 180, &font::small, GREY);
    label("Press the dial to launch", 120, 200, &font::small, GREY);
  } else if (phase == CLEARED) {
    label("Level clear!", 120, 160, &font::heading, YELLOW);
  } else if (phase == OVER) {
    canvas.fillRoundRect(30, 96, 180, 120, 14, BLACK);
    canvas.drawRoundRect(30, 96, 180, 120, 14, YELLOW);
    label("Game over", 120, 120, &font::heading, YELLOW);
    snprintf(text, sizeof(text), "Score %d", score);
    label(text, 120, 150, &font::body, WHITE);
    snprintf(text, sizeof(text), "Best %d", best);
    label(text, 120, 172, &font::small, GREY);
    label("Press the dial to play", 120, 196, &font::small, GREY);
  }
}
