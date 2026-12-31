// BONDA: a tiny pet that gets thirsty when its human does.
// ESP32-C3 + 1.3" SH1106 OLED + TTP223 touch pad. Based on DeskBuddy by Edison Science Corner.
//
//   tap(s)              pet it
//   hold 1.5 s, let go  "I drank"
//   exactly 3 taps      "Bottle empty?"  -> hold to confirm
//   hold 5 s            secret note (any tap hides it at once)
//
// Settings: config.h   What it says: lines.h

#include <Wire.h>
#include <Adafruit_SH110X.h>
#include "config.h"
#include "gesture.h"
#include "face.h"
#include "lines.h"
#include "net.h"

Adafruit_SH1106G oled(128, 64, &Wire, -1);
GestureReader touch;
Preferences store;
Face face;

const uint32_t MINUTE = 60000;

float dryMin = 0;                 // minutes since the last drink (paused while asleep)
uint32_t lastDrinkEpoch = 0;
uint32_t noteAt = 0;               // when the current note was written
int pokes = 0;
int drinks = 0, bottles = 0, totalBottles = 0, today = -1;
bool restored = false;            // thirst was restored after a restart

bool asleep = false;
uint32_t lastTouch = 0, sleepAt = 0;

bool called = false, replied = false;   // a bottle alert is open
uint32_t calledAt = 0, askUntil = 0;

String note; int noteDay = -1; bool noteNew = false;

Mood flash = M_HAPPY; uint32_t flashUntil = 0;          // short reaction on top of the mood
String bubble; uint32_t bubbleAt = 0, bubbleFor = 0;    // big text
bool bubbleSecret = false;
uint32_t moveUntil = 0, lastNudge = 0, nextBlink = 3000, blinkAt = 0, nextLook = 2000;
float lookToX = 0, lookToY = 0, squishV = 0;
int stageBefore = 0;

#define PICK(a) a[random(COUNT(a))]

// ---------- small helpers ----------
void react(Mood m, uint32_t ms) { flash = m; flashUntil = millis() + ms; }
void say(const String &s, uint32_t delayMs = 0, bool secret = false) {
  bubble = s; bubbleSecret = secret;
  bubbleAt = millis() + delayMs;
  bubbleFor = textPages(s.c_str()) * (secret ? 3500 : 2500);
}
bool talking() { return bubble.length() && (int32_t)(millis() - bubbleAt) >= 0; }
int dayOf(time_t t) { struct tm d; localtime_r(&t, &d); return d.tm_year * 366 + d.tm_yday; }
bool workTime() {
  if (!clockSet()) return true;          // unknown time: stay awake
  time_t n = time(nullptr); struct tm d; localtime_r(&n, &d);
  if (WEEKEND_OFF && (d.tm_wday == 0 || d.tm_wday == 6)) return false;
  return d.tm_hour >= WORK_START && d.tm_hour < WORK_END;
}
int stage() {
  return dryMin < MIN_HINT ? 0 : dryMin < MIN_PUPPY ? 1 : dryMin < MIN_DRAMA ? 2 : dryMin < MIN_SULK ? 3 : 4;
}

void sendState() {
  char b[200];
  snprintf(b, sizeof b, "{\"last\":%lu,\"drinks\":%d,\"bottles\":%d,\"total\":%d,\"called\":%d,\"asleep\":%d,\"noteAt\":%lu}",
           (unsigned long)lastDrinkEpoch, drinks, bottles, totalBottles, called, asleep, (unsigned long)noteAt);
  tellApp(ROOM "/state", b, true);
}
void save() {
  store.putUInt("last", lastDrinkEpoch); store.putInt("drinks", drinks); store.putInt("bottles", bottles);
  store.putInt("total", totalBottles); store.putInt("day", today);
}

// ---------- things that happen ----------
// The future coaster should call drank() and bottleEmpty() too.
void drank() {
  if (dryMin < MIN_TUMMY_FULL && drinks > 0) { react(M_PROUD, 2000); say(PICK(FULL), 600); return; }
  dryMin = 0; stageBefore = 0; drinks++;
  if (clockSet()) lastDrinkEpoch = time(nullptr);
  react(M_PROUD, 4500);
  moveUntil = millis() + 1500;
  if (random(15) == 0) say(PICK(RARE), 1500); else say(PICK(DRANK), 1500);
  save(); sendState();
}

void bottleEmpty() {
  if (called) { say("Already called!"); return; }
  called = true; replied = false; calledAt = millis();
  notify(false, "Bottle empty! Refill mission for you \xF0\x9F\x92\xA7");
  react(M_EXCITED, 4000);
  say("Refill called!", 800);
  sendState();
}

void bottleFilled() {
  if (!called) return;
  called = false; bottles++; totalBottles++;
  dryMin = min(dryMin, (float)MIN_HINT - 10);   // fresh start, but she still has to sip
  stageBefore = stage();
  react(M_EXCITED, 5000); moveUntil = millis() + 2500;
  say("Full bottle! Cheers", 1500);
  save(); sendState();
}

void showSecret() {
  bool fresh = note.length() && clockSet() && noteDay >= dayOf(time(nullptr));
  if (note.length() && !clockSet()) fresh = true;
  int day = clockSet() ? dayOf(time(nullptr)) : random(1000);
  react(M_WINK, 1500);
  say(fresh ? note : String(NERDY[day % COUNT(NERDY)]), 1500, true);
  noteNew = false;
}

void fallAsleep() {
  asleep = true; sleepAt = millis(); bubble = ""; askUntil = 0; flashUntil = 0;
  sendState();
}
void wake() {
  bool newDay = clockSet() && today != dayOf(time(nullptr));
  asleep = false; stageBefore = stage(); lastNudge = millis();
  if (newDay) {
    today = dayOf(time(nullptr)); drinks = bottles = pokes = 0;
    dryMin = 0; stageBefore = 0; lastDrinkEpoch = time(nullptr);
    called = false;
    save();
    say(PICK(HELLO), 1200);
  }
  react(M_EXCITED, 3000); moveUntil = millis() + 1500;
  sendState();
}

void onNote(const NetIn &m) {
  if (m.time == noteAt) return;                // the server repeats the note at every reconnect
  note = m.text; noteAt = m.time;
  noteDay = dayOf(m.time + 6 * 3600);          // written after 6 pm counts for tomorrow
  noteNew = true;
  store.putString("note", note); store.putInt("noteDay", noteDay); store.putUInt("noteAt", noteAt);
  sendState();
}

void onMessage(const NetIn &m) {
  if (m.from == FROM_CONNECTED) { sendState(); return; }
  Serial.printf("[net] received %s\n", m.from == FROM_NOTE ? "a note" : m.text);
  if (m.from == FROM_NOTE) { onNote(m); return; }

  String s = m.text;
  if (m.from == FROM_NTFY) {                   // only the notification's three buttons
    if (clockSet() && time(nullptr) - (time_t)m.time > 600) return;
    if (s != "omw" && s != "filled" && s != "cant") return;
  } else {
    static String lastId;
    tellApp(ROOM "/ack", m.id, false);
    if (lastId == m.id) return;                // a repeat of one we already handled
    lastId = m.id;
  }

  if (s == "poke") {                           // works while asleep too
    if (++pokes <= MAX_POKES_A_DAY) notify(true, PICK(POKES));
    if (!asleep) { react(M_EXCITED, 1500); say("Poked him!", 300); }
    return;
  }
  if (asleep) wake();
  if (s == "drank") drank();
  else if (s == "empty") bottleEmpty();
  else if (s == "filled") bottleFilled();
  else if (s == "omw" && called) { replied = true; react(M_EXCITED, 6000); moveUntil = millis() + 3000; say("Refill incoming!", 1000); }
  else if (s == "cant" && called) { called = false; say("He's busy. Walk time?"); sendState(); }
  else if (s.startsWith("say|")) { react(M_EXCITED, 2000); say(s.substring(4), 1000); }
}

// ---------- touch ----------
void onTouch(uint32_t now) {
  bool wasDown = touch.down;
  Gesture g = touch.update(digitalRead(TOUCH_PIN), now);
  if (touch.down && !wasDown) {
    lastTouch = now;
    if (asleep) { touch.swallow(); wake(); return; }
    if (talking()) { bubble = ""; touch.swallow(); return; }   // any touch hides text instantly
    squishV = 0.05;
  }
  bool asking = askUntil && now < askUntil;
  if (asking && touch.down) askUntil = now + 1500;             // do not time out mid-hold

  static const char *const names[] = { "", "tap", "3 taps", "hold", "long hold" };
  if (g != G_NONE) Serial.printf("[touch] %s\n", names[g]);

  switch (g) {
    case G_TAP:
      if (asking) { askUntil = 0; touch.taps = 0; say("Ok, no refill"); break; }
      react(M_LOVE, 1800);
      if (touch.taps >= 5 && touch.taps % 5 == 0) say(PICK(PETTED));
      break;
    case G_TRIPLE:
      if (called) say("Already called!");
      else { bubble = ""; flashUntil = 0; askUntil = now + 7000; }
      break;
    case G_HOLD:
      if (asking) { askUntil = 0; bottleEmpty(); } else drank();
      break;
    case G_SECRET:
      if (asking) { askUntil = 0; bottleEmpty(); } else showSecret();
      break;
    default: break;
  }
}

// ---------- once per frame ----------
void live(uint32_t now, uint32_t dt) {
  if (!restored && clockSet()) {                 // first time we know the date
    restored = true;
    time_t t = time(nullptr);
    if (today == dayOf(t)) {
      if (lastDrinkEpoch && t > lastDrinkEpoch) dryMin = max(dryMin, min((t - lastDrinkEpoch) / 60.0f, (float)MIN_SULK));
      stageBefore = stage();
    } else if (workTime()) fallAsleep();         // a new day starts with her first touch
    sendState();
  }

  if (asleep) return;
  dryMin += dt / (float)MINUTE;
  if (!workTime() && now - lastTouch > 10 * MINUTE) { fallAsleep(); return; }

  if (called) {
    if (!replied && now - calledAt > MIN_NO_REPLY * MINUTE) { replied = true; say("No reply. Walk time?"); moveUntil = now + 2000; }
    if (now - calledAt > MIN_REFILL_LOCK * MINUTE) { called = false; sendState(); }
  }

  int s = stage();
  bool worse = s > stageBefore;
  if (s && !askUntil && (worse || now - lastNudge > MIN_NUDGE_EVERY * MINUTE) && !talking()) {
    lastNudge = now; moveUntil = now + 4000;
    say(s == 1 ? PICK(HINT) : s == 2 ? PICK(PUPPY) : s == 3 ? PICK(DRAMA) : PICK(SULK), 4000);
  }
  stageBefore = s;
}

void animate(uint32_t now) {
  face.t = now;
  // Eyes drain slowly, refill quickly, and preview the refill while she holds.
  float want = constrain(1 - dryMin / MIN_SULK, 0.0f, 1.0f);
  uint32_t held = touch.fired ? 0 : touch.heldMs(now);
  bool asking = askUntil && now < askUntil;
  bool filling = held > TAP_MAX_MS && !asking;
  if (filling) want = max(want, min(1.0f, (held - TAP_MAX_MS) / (float)(HOLD_MS - TAP_MAX_MS)));
  face.level += (want - face.level) * (filling ? 0.35f : 0.08f);

  static const Mood byStage[] = { M_HAPPY, M_HINT, M_PUPPY, M_DRAMA, M_SULK };
  if (asleep) face.mood = M_SLEEP;
  else if (asking) face.mood = M_ASK;
  else if (filling) face.mood = held >= HOLD_MS ? M_PROUD : M_HAPPY;
  else if (now < flashUntil) face.mood = flash;
  else face.mood = byStage[stage()];

  if (now > nextBlink) { blinkAt = now; nextBlink = now + random(2000, 6000); }
  uint32_t b = now - blinkAt;
  face.blink = b < 80 ? b / 80.0f : b < 180 ? 1 - (b - 80) / 100.0f : 0;

  if (now > nextLook) {
    nextLook = now + random(700, 3000);
    lookToX = random(3) ? 0 : random(-4, 5);
    lookToY = face.mood == M_HINT || face.mood == M_PUPPY ? 4 : random(-2, 3);   // glances at the bottle
  }
  face.lookX += (lookToX - face.lookX) * 0.2f;
  face.lookY += (lookToY - face.lookY) * 0.2f;

  // Jelly: a tap squashes it, then it wobbles back.
  squishV += -face.squish * 0.18f; squishV *= 0.86f;
  face.squish = constrain(face.squish + squishV, -0.15f, 0.22f);

  face.dx = sinf(now / 47000.0f * 2 * PI) * 2;               // slow drift against burn-in
  face.dy = sinf(now / 900.0f) * 0.8f;                        // breathing
  if (now < moveUntil) {
    if (stage() >= 2 && now >= flashUntil) face.dx += sinf(now / 45.0f) * 5;
    else { face.dy -= fabsf(sinf(now / 130.0f)) * 5; }
  }
  face.dot = noteNew && !asleep;
}

void draw(uint32_t now) {
  oled.clearDisplay();
  bool off = asleep && !workTime() && now - sleepAt > 60000;   // night: screen really off
  if (!off) {
    if (askUntil && now < askUntil && (now / 1600) % 2) drawTextPage(oled, "Bottle empty? HOLD = yes", 0);
    else if (talking()) {
      uint32_t age = now - bubbleAt;
      if (age >= bubbleFor) bubble = "";
      else drawTextPage(oled, bubble.c_str(), age / (bubbleSecret ? 3500 : 2500));
    }
    if (!bubble.length() || !talking()) {
      if (!(askUntil && now < askUntil && (now / 1600) % 2)) drawFace(oled, face);
    }
  }
  oled.display();

  static int shown = -1;
  int level = asleep ? 1 : 180;
  if (level != shown) { oled.setContrast(level); shown = level; }
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);   // never wait for a computer that is not listening
#endif
  Wire.begin(SDA_PIN, SCL_PIN);
  pinMode(TOUCH_PIN, INPUT);
  if (!oled.begin(0x3C, true)) Serial.println("[screen] not found, check SDA 8 / SCL 9");
  oled.setTextColor(1);

  // Start-up: eyes fill with water. Holding the pad now opens Wi-Fi setup.
  uint32_t held = 0, start = millis(), prev = start;
  while (millis() - start < 3500 || held) {
    uint32_t now = millis();
    held = digitalRead(TOUCH_PIN) ? held + (now - prev) + 1 : 0;
    prev = now;
    if (held > 2000) {
      oled.clearDisplay(); oled.setCursor(0, 8);
      oled.print("Wi-Fi setup\n\nJoin: " PORTAL_SSID "\nPass: " PORTAL_PASS "\nOpen: 192.168.4.1");
      oled.display();
      portalRun();
    }
    face.t = now; face.level = min(1.0f, (now - start) / 3000.0f);
    oled.clearDisplay(); drawFace(oled, face); oled.display();
  }

  store.begin("bonda", false);
  lastDrinkEpoch = store.getUInt("last", 0); drinks = store.getInt("drinks", 0); bottles = store.getInt("bottles", 0);
  totalBottles = store.getInt("total", 0); today = store.getInt("day", -1);
  note = store.getString("note", ""); noteDay = store.getInt("noteDay", -1); noteAt = store.getUInt("noteAt", 0);
  Serial.println("[bonda] awake");
  randomSeed(esp_random());
  lastTouch = lastNudge = millis();
  netStart();
}

void loop() {
  static uint32_t last = millis();
  uint32_t now = millis(), dt = now - last;
  last = now;
  onTouch(now);
  if (askUntil && now >= askUntil) askUntil = 0;
  wantReplies = called;
  NetIn in;
  if (xQueueReceive(inbox, &in, 0) == pdTRUE) onMessage(in);
  live(now, dt);
  animate(now);
  draw(now);
  delay(5);
}
