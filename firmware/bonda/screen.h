// Makes the screen fast. The normal library sends the whole picture every time, which takes about 25 ms.
// This one draws straight into memory and sends only the parts that changed, at twice the speed.
#pragma once
#include <Wire.h>
#include <Adafruit_SH110X.h>

// Speed of the wire to the screen. If you ever see stray dots or lines, put
//   #define SCREEN_HZ 400000
// in config.h: slower, but every screen can do it.
#ifndef SCREEN_HZ
#define SCREEN_HZ 800000
#endif

class Screen : public Adafruit_SH1106G {
  static const int W = 128, PAGES = 8, ADDR = 0x3C;
  uint8_t sent[W * PAGES];        // what the screen is showing now
  uint8_t stale = 0xFF;           // rows to send in full, one bit each
  uint8_t turn = 0;
  uint32_t lastFull = 0;
  bool slow = false;

  bool command(const uint8_t *c, int n) {
    Wire.beginTransmission(ADDR);
    Wire.write((uint8_t)0x00);
    Wire.write(c, n);
    return Wire.endTransmission() == 0;
  }
  bool sendPart(int page, int from, int to) {
    int col = from + 2;           // this screen has 2 hidden columns on the left
    uint8_t at[3] = { (uint8_t)(0xB0 + page), (uint8_t)(0x10 | col >> 4), (uint8_t)(col & 15) };
    if (!command(at, 3)) return false;
    while (from <= to) {
      int n = min(to - from + 1, 100);
      Wire.beginTransmission(ADDR);
      Wire.write((uint8_t)0x40);
      Wire.write(buffer + page * W + from, n);
      if (Wire.endTransmission() != 0) return false;
      from += n;
    }
    return true;
  }

public:
  Screen() : Adafruit_SH1106G(W, 64, &Wire, -1, 400000, 400000) {}

  bool start() {
    if (!begin(ADDR, true)) return false;
    Wire.setClock(SCREEN_HZ);
    return true;
  }
  void clear() { memset(buffer, 0, W * PAGES); }
  void light(uint8_t level) { uint8_t c[2] = { 0x81, level }; command(c, 2); }

  void show() {
    if (millis() - lastFull > 250) { lastFull = millis(); stale |= 1 << (turn++ & 7); }   // heals any glitch by itself
    for (int p = 0; p < PAGES; p++) {
      const uint8_t *now = buffer + p * W;
      uint8_t *old = sent + p * W;
      int a = 0, b = W - 1;
      if (!(stale >> p & 1)) {
        while (a < W && now[a] == old[a]) a++;
        if (a == W) continue;
        while (now[b] == old[b]) b--;
      }
      if (!sendPart(p, a, b)) {
        stale = 0xFF;
        if (!slow) { slow = true; Wire.setClock(400000); Serial.println("[screen] using the slower speed"); }
        return;
      }
      memcpy(old + a, now + a, b - a + 1);
      stale &= ~(1 << p);
    }
  }

  // Whole bytes at a time instead of one dot at a time.
  void drawPixel(int16_t x, int16_t y, uint16_t c) override {
    if ((uint16_t)x >= W || (uint16_t)y >= 64) return;
    uint8_t &b = buffer[(y >> 3) * W + x], m = 1 << (y & 7);
    if (c) b |= m; else b &= ~m;
  }
  void writePixel(int16_t x, int16_t y, uint16_t c) override { drawPixel(x, y, c); }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override {
    int x1 = min(x + w, W), y1 = min(y + h, 64), x0 = max((int)x, 0), y0 = max((int)y, 0);
    if (x0 >= x1 || y0 >= y1) return;
    for (int p = y0 >> 3; p <= (y1 - 1) >> 3; p++) {
      uint8_t m = 0xFF;
      if (p == y0 >> 3) m &= 0xFF << (y0 & 7);
      if (p == (y1 - 1) >> 3) m &= 0xFF >> (7 - ((y1 - 1) & 7));
      uint8_t *b = buffer + p * W;
      if (c) for (int i = x0; i < x1; i++) b[i] |= m;
      else for (int i = x0; i < x1; i++) b[i] &= ~m;
    }
  }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override { fillRect(x, y, 1, h, c); }
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override { fillRect(x, y, w, 1, c); }
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override { fillRect(x, y, 1, h, c); }
  void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override { fillRect(x, y, w, h, c); }
};
