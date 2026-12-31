// Draws the pet: two big eyes and a mouth, with a text strip underneath.
// Works on any Adafruit_GFX target, so it can be previewed on a PC.
// The ESP32-C3 has no fast decimal maths, so everything is drawn in whole rows, never pixel by pixel.
#pragma once
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <math.h>
#include <string.h>

enum Mood { M_CALM, M_HAPPY, M_GIGGLE, M_HEART, M_FLAT, M_SAD, M_CRY, M_SULK, M_ASK, M_WINK, M_SLEEP, M_YAWN, M_SING };

// The looks. The app chooses one by number, so keep the order the same as in index.html.
struct Look { const char *name; int8_t gap, rx, ry, pupil; bool square, solid, lashes; };
static const Look LOOKS[] = {
  { "Puddle", 34, 24, 25, 13, true,  false, false },
  { "Boba",   35, 25, 25, 16, false, false, false },
  { "Mochi",  30, 11, 17, 0,  false, true,  false },
  { "Doe",    32, 20, 25, 13, false, false, true  },
};
const int LOOK_COUNT = sizeof(LOOKS) / sizeof(LOOKS[0]);

struct Spark { char kind; float x, y, vx, vy; uint32_t until; };   // h heart, s star, n note, d drop
const int SPARKS = 12;

struct Face {
  uint8_t look = 3;
  Mood mood = M_CALM;
  float level = 1;          // water in the eyes, 0..1
  float lookX = 0, lookY = 0;
  float blink = 0;          // 0 open, 1 shut
  float squish = 0;         // + = pressed flat and wide
  float dx = 0, dy = 0;
  float strip = 0;          // 0 = no text, 1 = text showing (the face makes room)
  bool blush = false;
  bool dot = false;         // tiny "there is a new note" square
  uint32_t t = 0;
  Spark sparks[SPARKS] = {};
};

// ---------- small shapes ----------
static void hline(Adafruit_GFX &g, int x0, int x1, int y, int c) { if (x1 >= x0) g.drawFastHLine(x0, y, x1 - x0 + 1, c); }

// Sines worked out once, at the start.
static int8_t wavy[256];                     // 1.6 * sin, rounded, for water and wobbly mouths
static float arcCos[15], arcSin[15];

static void arc(Adafruit_GFX &g, float cx, float cy, float rx, float ry, bool top, int thick) {
  int px = 0, py = 0;
  for (int i = 0; i <= 14; i++) {
    float turn = top ? -1 : 1;
    int x = lroundf(cx + turn * rx * arcCos[i]), y = lroundf(cy + turn * ry * arcSin[i]);
    if (i) for (int k = 0; k < thick; k++) { g.drawLine(px, py + k, x, y + k, 1); g.drawLine(px + k, py, x + k, y, 1); }
    px = x; py = y;
  }
}
static void thickLine(Adafruit_GFX &g, int x0, int y0, int x1, int y1, int thick) {
  for (int k = 0; k < thick; k++) g.drawLine(x0, y0 + k, x1, y1 + k, 1);
}
static void drawHeart(Adafruit_GFX &g, int x, int y, int s) {
  static const uint8_t row[6] = { 0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 };
  for (int r = 0; r < 6; r++)
    for (int c = 0; c < 7; c++) if (row[r] >> (6 - c) & 1) g.fillRect(x + c * s, y + r * s, s, s, 1);
}

// Half width of an eye at a height, as a table so it costs nothing while animating.
static uint8_t edge[2][65];
static void buildTables() {
  for (int i = 0; i < 256; i++) wavy[i] = lroundf(1.6f * sinf(i * 2 * PI / 256));
  for (int i = 0; i < 15; i++) { arcCos[i] = cosf(PI * i / 14); arcSin[i] = sinf(PI * i / 14); }
  for (int k = 0; k < 2; k++) {
    float p = k ? 3.4f : 2.1f;
    for (int i = 0; i <= 64; i++) edge[k][i] = lroundf(255 * powf(1 - powf(i / 64.0f, p), 1 / p));
  }
}
static int halfWidth(bool square, int y, int rx, int ry) {
  if (y < 0) y = -y;
  if (y >= ry) return -1;
  return (rx * edge[square][y * 64 / ry] + 127) / 255;
}
static int isqrt(int v) { int r = -1; while ((r + 1) * (r + 1) <= v) r++; return r; }

// ---------- eyes ----------
static void drawOpenEye(Adafruit_GFX &g, int cx, int cy, const Look &k, int rx, int ry, int pr, const Face &f, int side) {
  int surface = lroundf(ry - 2 * ry * f.level);
  bool sad = f.mood == M_SAD || f.mood == M_CRY, flat = f.mood == M_FLAT || f.mood == M_SULK;
  int lx = lroundf(f.lookX), ly = lroundf(f.lookY);
  int8_t wave[64];
  if (!k.solid) for (int i = 0; i < 2 * rx + 1 && i < 64; i++) wave[i] = wavy[(i * 13 + f.t * 6 / 25 + side * 41) & 255];

  for (int y = -ry + 1; y < ry; y++) {
    int w = halfWidth(k.square, y, rx, ry);
    if (w < 0) continue;
    int sy = cy + y;
    if (flat && y < -ry * 2 / 5) continue;
    hline(g, cx - w, cx + w, sy, 1);
    if (!k.solid && !(flat && y < -ry * 2 / 5 + 2)) {
      int in = halfWidth(k.square, y, rx - 2, ry - 2);
      if (in >= 0) {
        if (y < surface - 2) hline(g, cx - in, cx + in, sy, 0);
        else if (y <= surface + 2)
          for (int x = -in; x <= in; x++) if (y <= surface + wave[x + rx]) g.drawPixel(cx + x, sy, 0);
        // pupil: dark, with a bright ring where there is no water behind it
        int py = y - ly, a = isqrt(pr * pr - py * py);
        if (a >= 0) {
          int b = isqrt((pr - 2) * (pr - 2) - py * py);
          int l = max(lx - a, -in), r = min(lx + a, in);
          bool dry = y < surface;
          hline(g, cx + l, cx + r, sy, dry);
          if (dry && b >= 0) hline(g, cx + max(lx - b, -in), cx + min(lx + b, in), sy, 0);
        }
      }
    }
    if (sad) {                                   // sloping lid: cut the outer corner away
      int lim = (y + ry * 5 / 8) * 8 / 3;        // allowed distance towards the inner corner
      for (int x = -w; x <= w; x++) {
        int d = -side * x;
        if (-d > lim) g.drawPixel(cx + x, sy, 0);
        else if (-d > lim - 5 && !k.solid) g.drawPixel(cx + x, sy, 1);
      }
    }
  }
  if (f.blink > 0.4f) return;
  if (k.solid) { g.fillCircle(cx + rx / 4, cy - ry * 2 / 5, 2, 0); return; }
  g.fillCircle(cx + lx + pr * 3 / 8, cy + ly - pr * 3 / 8, pr * 3 / 8, 1);
  g.fillCircle(cx + lx - pr * 2 / 5, cy + ly + pr * 2 / 5, pr / 6, 1);
}

static void drawEye(Adafruit_GFX &g, int cx, int cy, const Look &k, int rx, int ry, int pr, const Face &f, int side) {
  int a = k.solid ? 12 : 18;                     // size of the drawn-on eyes
  switch (f.mood) {
    case M_HAPPY: case M_SING: arc(g, cx, cy + 6, a, a - 1, true, 4); break;
    case M_GIGGLE: {
      int w = k.solid ? 9 : 15, h = k.solid ? 8 : 13;
      thickLine(g, cx + side * w, cy - h, cx - side * w, cy, 4);
      thickLine(g, cx - side * w, cy, cx + side * w, cy + h, 4);
      break;
    }
    case M_HEART: {
      int s = (k.solid ? 3 : 5) + ((f.t / 220) % 2);
      drawHeart(g, cx - 7 * s / 2, cy - 3 * s, s);
      break;
    }
    case M_SLEEP: case M_YAWN: arc(g, cx, cy, k.solid ? 9 : 18, k.solid ? 6 : 9, false, 3); break;
    case M_WINK: if (side > 0) { arc(g, cx, cy + 6, a, a - 3, true, 4); break; }   // else open
    // fall through
    default:
      if (ry < 4) g.fillRect(cx - rx, cy, rx * 2, 3, 1);
      else {
        drawOpenEye(g, cx, cy, k, rx, ry, pr, f, side);
        if (k.lashes && f.mood != M_SAD && f.mood != M_CRY && f.mood != M_FLAT && f.mood != M_SULK && ry > 12)
          for (int i = 0; i < 3; i++) g.drawLine(cx + side * (rx - 3), cy - ry + 4 + i * 5, cx + side * (rx + 3), cy - ry + 1 + i * 5, 1);
      }
  }
}

static void drawMouth(Adafruit_GFX &g, int x, int y, const Face &f) {
  switch (f.mood) {
    case M_HAPPY: case M_HEART: case M_GIGGLE: case M_SING: {
      int h = f.mood == M_SING ? 4 + (int)(f.t / 150 % 3) * 2 : 7;
      for (int i = 0; i < h; i++) { int w = isqrt(49 - (i * 7 / h) * (i * 7 / h)); hline(g, x - w, x + w, y + i, 1); }
      break;
    }
    case M_CRY: arc(g, x, y + 6, 6, 5, true, 2); break;
    case M_SAD: for (int i = -7; i <= 7; i++) g.drawFastVLine(x + i, y + 3 + wavy[(i * 37 + f.t * 3 / 10) & 255], 2, 1); break;
    case M_FLAT: case M_SULK: g.fillRect(x - 4, y + 3, 9, 2, 1); break;
    case M_YAWN: g.fillCircle(x, y + 3, 5, 1); break;
    case M_ASK: case M_SLEEP: g.drawCircle(x, y + 3, 3, 1); g.drawCircle(x, y + 3, 2, 1); break;
    default: arc(g, x - 4, y, 4, 4, false, 2); arc(g, x + 4, y, 4, 4, false, 2);
  }
}

void drawFace(Adafruit_GFX &g, const Face &f) {
  if (!edge[0][0]) buildTables();
  const Look &k = LOOKS[f.look % LOOK_COUNT];
  float fit = 1 - 0.16f * f.strip;
  int rx = lroundf(k.rx * fit * (1 + f.squish)), ry = lroundf(k.ry * fit * (1 - f.squish));
  int pr = lroundf(k.pupil * fit);
  int cx = lroundf(64 + f.dx), cy = lroundf(31 - 9 * f.strip + f.dy + k.ry * f.squish * 0.8f);
  int gap = lroundf(k.gap * (1 + f.squish * 0.3f));
  int open = max(1, (int)lroundf(ry * (1 - f.blink)));

  drawEye(g, cx - gap, cy, k, rx, open, pr, f, -1);
  drawEye(g, cx + gap, cy, k, rx, open, pr, f, 1);
  drawMouth(g, cx, cy + (k.solid ? 12 : ry * 5 / 8), f);

  if (f.blush)
    for (int s = -1; s <= 1; s += 2)
      for (int i = -1; i <= 1; i++)
        for (int w = 0; w < 2; w++) g.drawLine(cx + s * 53 + i * 4 + 1 + w, cy + 13, cx + s * 53 + i * 4 - 1 + w, cy + 17, 1);

  if (f.mood == M_CRY)
    for (int s = -1; s <= 1; s += 2) g.fillCircle(cx + s * (gap + rx - 3), cy + ry / 2 + (f.t / 45 + (s > 0 ? 9 : 0)) % 18, 2, 1);

  if (k.solid && f.mood != M_SLEEP)              // Mochi keeps its water in a drop
    for (int j = 0; j < 14; j++) {
      int w = j < 7 ? j * 3 / 4 : isqrt(30 - (j - 8) * (j - 8));
      if (14 - j <= 14 * f.level) hline(g, 119 - w, 119 + w, 1 + j, 1);
      else { g.drawPixel(119 - w, 1 + j, 1); g.drawPixel(119 + w, 1 + j, 1); }
    }

  if (f.mood == M_SLEEP) {
    g.setFont(nullptr); g.setTextColor(1); g.setTextSize(1);
    for (int i = 0; i <= (int)(f.t / 700 % 3); i++) { g.setCursor(108 + i * 6, 14 - i * 6); g.print('z'); }
  }
  for (const Spark &s : f.sparks) {
    if ((int32_t)(s.until - f.t) <= 0) continue;
    int x = s.x, y = s.y;
    if (s.kind == 'h') drawHeart(g, x, y, 1);
    else if (s.kind == 's') { hline(g, x - 2, x + 2, y, 1); g.drawFastVLine(x, y - 2, 5, 1); }
    else if (s.kind == 'n') { g.fillRect(x, y, 2, 7, 1); g.fillRect(x, y, 5, 2, 1); g.fillCircle(x - 1, y + 7, 2, 1); }
    else g.fillCircle(x, y, 1, 1);
  }
  if (f.dot) g.fillRect(125, 0, 3, 3, 1);
}

// ---------- text strip ----------
const int STRIP_H = 17;

int textWidth(const char *s) {
  int w = 0;
  for (; *s; s++) if (*s >= ' ' && *s <= '~') w += FreeSansBold9pt7bGlyphs[*s - ' '].xAdvance;
  return w;
}
// How long a line stays up: long ones slide past, so they need more time.
uint32_t textTime(const char *s) {
  int w = textWidth(s);
  return w > 126 ? 2100 + (w - 122) * 16 : 2700;
}
void drawStrip(Adafruit_GFX &g, const char *s, uint32_t age, float show) {
  int top = 64 - lroundf(STRIP_H * show);
  if (top >= 64) return;
  g.fillRect(0, top, 128, 64 - top, 0);
  int w = textWidth(s), x = (128 - w) / 2;
  if (w > 126) x = max(2 - (age > 896 ? (int)(age - 888) / 16 : 0), 124 - w);   // one dot per picture: an even glide
  g.setFont(&FreeSansBold9pt7b); g.setTextSize(1); g.setTextColor(1); g.setTextWrap(false);
  g.setCursor(x, top + 13);
  g.print(s);
  g.setFont(nullptr);
}
void drawBar(Adafruit_GFX &g, float amount) {
  g.fillRect(0, 64 - STRIP_H, 128, STRIP_H, 0);
  g.drawRoundRect(4, 50, 120, 12, 4, 1);
  g.fillRoundRect(6, 52, max(6, (int)(116 * min(amount, 1.0f))), 8, 3, 1);
}
