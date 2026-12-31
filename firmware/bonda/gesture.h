// Turns the single touch pad into gestures. No Arduino calls, so it can be tested on a PC.
#pragma once
#include <stdint.h>

enum Gesture { G_NONE, G_TAP, G_TRIPLE, G_SHORT, G_HOLD, G_SECRET };

const uint32_t DEBOUNCE_MS   = 12;
const uint32_t TAP_MAX_MS    = 450;   // longer than this is not a tap
const uint32_t HOLD_MS       = 1500;  // "I drank" (counted when she lets go)
const uint32_t SECRET_MS     = 8000;  // keep holding past "Let go!": secret note
const uint32_t TAP_PAUSE_MS  = 600;   // silence that ends a run of taps

struct GestureReader {
  bool raw = false, down = false, fired = false;
  uint32_t rawSince = 0, downAt = 0, upAt = 0;
  int taps = 0;

  // How long the pad has been held, 0 when not touched.
  uint32_t heldMs(uint32_t now) const { return down ? now - downAt : 0; }

  // Forget the touch in progress (used when a touch only wakes the pet).
  void swallow() { fired = true; taps = 0; }

  Gesture update(bool pin, uint32_t now) {
    if (pin != raw) { raw = pin; rawSince = now; }
    if (raw != down && now - rawSince >= DEBOUNCE_MS) {
      down = raw;
      if (down) { downAt = now; fired = false; }
      else {
        uint32_t len = now - downAt;
        upAt = now;
        if (fired) { taps = 0; return G_NONE; }
        if (len < TAP_MAX_MS) { taps++; return G_TAP; }
        taps = 0;
        return len >= HOLD_MS ? G_HOLD : G_SHORT;
      }
    }
    if (down && !fired && now - downAt >= SECRET_MS) { fired = true; taps = 0; return G_SECRET; }
    if (!down && !raw && taps && now - upAt >= TAP_PAUSE_MS) {
      int n = taps; taps = 0;
      if (n == 3) return G_TRIPLE;    // exactly 3. Anything else was petting.
    }
    return G_NONE;
  }
};
