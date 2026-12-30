// Draws the pet. Works on any Adafruit_GFX target, so it can be previewed on a PC.
#pragma once
#include <Adafruit_GFX.h>
#include <math.h>
#include <string.h>

enum Mood { M_HAPPY, M_HINT, M_PUPPY, M_DRAMA, M_SULK, M_LOVE, M_PROUD, M_SLEEP, M_ASK, M_EXCITED, M_WINK };

struct Face {
  Mood mood = M_HAPPY;
  float level = 1;          // water in the eyes, 0..1
  float lookX = 0, lookY = 0;
  float blink = 0;          // 0 open, 1 shut
  float squish = 0;         // + = pressed flat and wide
  float dx = 0, dy = 0;     // whole-body offset
  uint32_t t = 0;           // ms, drives waves, tears, hearts
  bool dot = false;         // tiny "there is a new note" pixel
};

static void arc(Adafruit_GFX &g, float cx, float cy, float rx, float ry, float a0, float a1) {
  float px = 0, py = 0;
  for (int i = 0; i <= 12; i++) {
    float a = a0 + (a1 - a0) * i / 12;
    float x = cx + rx * cosf(a), y = cy + ry * sinf(a);
    if (i) { g.drawLine(px, py, x, y, 1); g.drawLine(px, py + 1, x, y + 1, 1); }
    px = x; py = y;
  }
}

// Round body whose cheeks bulge out low on both sides.
static void drawBody(Adafruit_GFX &g, float cx, float cy, float squish) {
  const int N = 72;
  float px = 0, py = 0;
  for (int i = 0; i <= N; i++) {
    float a = 2 * PI * i / N, c = cosf(a), s = sinf(a);
    float d = s - 0.45f;                                 // +y is down, so cheeks sit low
    float puff = 7 * expf(-d * d * 5) * c * (1 + squish * 3);
    float x = cx + (c < 0 ? -1 : 1) * powf(fabsf(c), 0.72f) * 43 * (1 + squish) + puff;
    float y = cy + (s < 0 ? -1 : 1) * powf(fabsf(s), 0.8f) * 27 * (1 - squish);
    if (i) { g.drawLine(px, py, x, y, 1); g.drawLine(px, py + 1, x, y + 1, 1); }
    px = x; py = y;
  }
}

// Little sprout: perky when watered, droopy when dry.
static void drawSprout(Adafruit_GFX &g, float cx, float top, float level) {
  float lift = 5 * level - 1;
  g.drawLine(cx, top, cx, top - 4, 1);
  for (int s = -1; s <= 1; s += 2) {
    g.drawLine(cx, top - 4, cx + s * 4, top - 4 - lift, 1);
    g.drawLine(cx + s * 4, top - 4 - lift, cx + s * 7, top - 3 - lift, 1);
    g.drawLine(cx + s * 7, top - 3 - lift, cx, top - 3, 1);
  }
}

// An eye is a glass of water: white = water, black = empty.
static void drawEye(Adafruit_GFX &g, float cx, float cy, const Face &f, int side) {
  const float RX = 12.5f;
  float ry = 14 * (1 - f.blink);
  if (ry < 1.5f) { g.fillRect(cx - 11, cy, 23, 2, 1); return; }
  float surface = 14 - 28 * f.level;
  float pr = f.mood == M_PUPPY ? 8.5f : f.mood == M_DRAMA ? 5 : 7;
  float pcx = f.lookX, pcy = f.lookY;
  for (int y = -15; y <= 15; y++) {
    for (int x = -13; x <= 13; x++) {
      float ex = x / RX, ey = y / ry;
      float r2 = powf(fabsf(ex), 2.6f) + powf(fabsf(ey), 2.6f);   // soft egg
      if (r2 > 1) continue;
      if (f.mood == M_PUPPY || f.mood == M_DRAMA) {       // sad outer lids
        if (y < -10 + side * x * 0.35f) continue;
      }
      if (f.mood == M_HINT && y < -8) continue;           // unimpressed lids
      float ix = x / (RX - 1.6f), iy = y / fmaxf(ry - 1.6f, 0.5f);
      bool rim = powf(fabsf(ix), 2.6f) + powf(fabsf(iy), 2.6f) > 1;
      if (f.mood == M_HINT && y < -6) rim = true;
      if ((f.mood == M_PUPPY || f.mood == M_DRAMA) && y < -8.4f + side * x * 0.35f) rim = true;
      bool on = rim;
      if (!rim) {
        on = y > surface + 1.4f * sinf(x * 0.45f + f.t / 180.0f + side);
        float qx = x - pcx, qy = y - pcy;
        float q2 = qx * qx + qy * qy;
        bool pupil = q2 < pr * pr;
        if (pupil) on = !on && q2 > (pr - 1.5f) * (pr - 1.5f);   // dark, with a bright ring above the water
        float gx = qx - pr * 0.38f, gy = qy + pr * 0.4f;
        float gr = pr * 0.34f;
        if (gx * gx + gy * gy < gr * gr) on = true;       // glint
        gx = qx + pr * 0.4f; gy = qy - pr * 0.4f;
        if (f.mood == M_PUPPY && gx * gx + gy * gy < 2.5f) on = true;
      }
      if (on) g.drawPixel(cx + x, cy + y, 1);
    }
  }
}

static void drawHeart(Adafruit_GFX &g, int x, int y) {
  static const uint8_t row[6] = { 0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 };
  for (int r = 0; r < 6; r++)
    for (int c = 0; c < 7; c++) if (row[r] >> (6 - c) & 1) g.drawPixel(x + c, y + r, 1);
}

static void drawMouth(Adafruit_GFX &g, float cx, float y, const Face &f) {
  switch (f.mood) {
    case M_PROUD: case M_EXCITED:
      for (int i = 0; i < 7; i++) { int w = sqrtf(49 - i * i) * 0.95f; g.drawFastHLine(cx - w, y - 1 + i, 2 * w + 1, 1); }
      g.fillCircle(cx, y + 5, 2, 0);
      break;
    case M_PUPPY:
      for (int x = -6; x <= 6; x++) g.drawFastVLine(cx + x, y + 2 + 1.5f * sinf(x * 0.9f + f.t / 150.0f), 2, 1);
      break;
    case M_DRAMA: arc(g, cx, y + 7, 6, 5, PI, 2 * PI); break;
    case M_HINT:  g.fillRect(cx - 3, y + 2, 8, 2, 1); break;
    case M_ASK:   g.drawCircle(cx, y + 3, 3, 1); g.drawCircle(cx, y + 3, 2, 1); break;
    case M_SLEEP: g.drawCircle(cx, y + 3, 2 + (f.t / 900) % 2, 1); break;
    default:      // little cat mouth
      arc(g, cx - 3.5f, y, 3.5f, 4, 0, PI);
      arc(g, cx + 3.5f, y, 3.5f, 4, 0, PI);
  }
}

void drawFace(Adafruit_GFX &g, const Face &f) {
  float cx = 64 + f.dx, cy = 36 + f.dy;
  float top = cy - 27 * (1 - f.squish);
  drawBody(g, cx, cy, f.squish);
  drawSprout(g, cx, top, f.level);
  if (f.dot) g.fillRect(125, 0, 2, 2, 1);

  if (f.mood == M_SULK && (f.t / 1000) % 9 < 6) {        // back turned: bum tail, huffy lines
    g.drawCircle(cx, cy + 15, 5, 1); g.drawCircle(cx, cy + 15, 4, 1);
    if ((f.t / 700) % 2) {
      g.drawLine(6, 14, 11, 19, 1); g.drawLine(3, 22, 9, 24, 1);
      g.drawLine(122, 14, 117, 19, 1); g.drawLine(125, 22, 119, 24, 1);
    }
    return;
  }

  const float ex = 20, ey = cy - 3;
  Face e = f;
  if (f.mood == M_SULK) { e.mood = M_HINT; e.lookX = 6; }  // the peek
  if (f.mood == M_LOVE || f.mood == M_PROUD) {
    for (int s = -1; s <= 1; s += 2) arc(g, cx + s * ex, ey + 4, 10, 10, PI, 2 * PI);
  } else if (f.mood == M_SLEEP) {
    for (int s = -1; s <= 1; s += 2) arc(g, cx + s * ex, ey, 9, 6, 0, PI);
  } else {
    drawEye(g, cx - ex, ey, e, -1);
    if (f.mood == M_WINK) arc(g, cx + ex, ey + 4, 10, 10, PI, 2 * PI);
    else drawEye(g, cx + ex, ey, e, 1);
  }

  if (e.mood != M_HINT && f.mood != M_DRAMA) {            // blush
    for (int s = -1; s <= 1; s += 2)
      for (int i = -1; i <= 1; i++) {
        int x = cx + s * 37 + i * 4, y = cy + 9;
        g.drawLine(x + 1, y, x - 1, y + 4, 1);
      }
  }
  drawMouth(g, cx, cy + 12, e);

  if (f.mood == M_DRAMA) {
    for (int s = -1; s <= 1; s += 2) {
      int y = cy + 13 + (f.t / 60 + (s > 0 ? 6 : 0)) % 12;
      g.fillCircle(cx + s * 30, y, 2, 1); g.drawPixel(cx + s * 30, y - 3, 1);
    }
  }
  if (f.mood == M_LOVE) {
    int k = (f.t / 60) % 24;
    drawHeart(g, 3, 26 - k); drawHeart(g, 118, 26 - (k + 12) % 24);
  }
  if (f.mood == M_SLEEP) {
    int k = (f.t / 700) % 3;
    g.setTextColor(1); g.setTextSize(1);
    for (int i = 0; i <= k; i++) { g.setCursor(108 + i * 6, 14 - i * 6); g.print('z'); }
  }
}

// --- Big text: 10 characters x 4 lines per page ---
const int TXT_COLS = 10, TXT_ROWS = 4;

// Copies one wrapped line into out and returns where the next one starts.
static const char *wrapLine(const char *p, char *out) {
  while (*p == ' ') p++;
  int n = strlen(p), len = n;
  if (n > TXT_COLS) {
    len = TXT_COLS;
    if (p[len] != ' ') {
      int k = len;
      while (k > 0 && p[k - 1] != ' ') k--;
      if (k > 0) len = k;
    }
  }
  memcpy(out, p, len); out[len] = 0;
  const char *next = p + len;
  while (len > 0 && out[len - 1] == ' ') out[--len] = 0;
  while (*next == ' ') next++;
  return next;
}

int textPages(const char *s) {
  char b[TXT_COLS + 1]; int lines = 0;
  while (*s) { s = wrapLine(s, b); if (*b) lines++; }
  return lines ? (lines + TXT_ROWS - 1) / TXT_ROWS : 1;
}

void drawTextPage(Adafruit_GFX &g, const char *s, int page) {
  char b[TXT_ROWS][TXT_COLS + 1]; int line = 0, n = 0;
  while (*s && n < TXT_ROWS) {
    char tmp[TXT_COLS + 1];
    s = wrapLine(s, tmp);
    if (*tmp && line++ >= page * TXT_ROWS) strcpy(b[n++], tmp);
  }
  g.setTextSize(2); g.setTextColor(1); g.setTextWrap(false);
  for (int i = 0; i < n; i++) {
    g.setCursor(64 - (int)strlen(b[i]) * 6 + 1, 32 - n * 8 + i * 16 + 1);
    g.print(b[i]);
  }
  g.setTextSize(1);
}
