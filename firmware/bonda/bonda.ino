// BONDA: a tiny pet that gets thirsty when its human does.
// ESP32-C3 + 1.3" SH1106 OLED + TTP223 touch pad. Based on DeskBuddy by Edison Science Corner.
//
//   tap                 pet it: smile, then giggles, then hearts
//   7 taps              a surprise
//   hold 1.5 s, let go  "I drank"
//   exactly 3 taps      "Empty? Hold"  -> hold to confirm, tap to cancel
//   hold 8 s            secret note (any tap hides it at once)
//
// Settings: config.h   What it says: lines.h

#include "config.h"
#include "screen.h"
#include "gesture.h"
#include "face.h"
#include "lines.h"
#include "net.h"

// So that a config.h from an older version still works.
#ifndef MIN_CHAT
#define MIN_CHAT 4
#endif
#ifndef BIRTHDAY_DAY
#define BIRTHDAY_DAY 0
#define BIRTHDAY_MONTH 0
#endif

Screen oled;
GestureReader touch;
Preferences store;
Face face;

const uint32_t MINUTE = 60000;
const uint32_t FRAME = 16;        // milliseconds per picture: 62 a second
uint32_t clk = 0;                 // the time of the current picture. It never runs backwards.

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
int noteReads = 0;                // how often the secret was opened since the note came

Mood flash = M_HAPPY; uint32_t flashUntil = 0;          // short reaction on top of the mood
Mood act = M_CALM; uint32_t actUntil = 0, nextAct = 8000;   // little things it does by itself
String bubble; uint32_t bubbleAt = 0, bubbleFor = 0;    // text in the strip
bool bubbleSecret = false;
uint32_t moveUntil = 0, lastNudge = 0, nextChat = 0, nextBlink = 3000, blinkAt = 0, nextLook = 2000;
float lookToX = 0, lookToY = 0, squishV = 0;
int stageBefore = 0;

// ---------- lines ----------
// Every list is dealt like a pack of cards: nothing repeats until the others had a turn.
struct Deck { uint8_t order[48]; int left = 0; };
const char *deal(Deck &d, const char *const *list, int n) {
  n = min(n, 48);
  if (!d.left) {
    for (int i = 0; i < n; i++) d.order[i] = i;
    for (int i = n - 1; i > 0; i--) { int j = random(i + 1); uint8_t t = d.order[i]; d.order[i] = d.order[j]; d.order[j] = t; }
    d.left = n;
  }
  return list[d.order[--d.left]];
}
#define PICK(a) ([]() { static Deck d; return deal(d, a, COUNT(a)); }())

const char *chatLine() {
  if (clockSet()) {
    time_t n = time(nullptr); struct tm d; localtime_r(&n, &d);
    if (random(3) == 0) {
      if (d.tm_mday == BIRTHDAY_DAY && d.tm_mon + 1 == BIRTHDAY_MONTH) return PICK(HER_DAY);
      if (d.tm_mday == 1 && d.tm_mon == 8) return PICK(JK_DAY);
    }
    time_t week = n + 7 * 86400; struct tm w; localtime_r(&week, &w);
    if (w.tm_mon != d.tm_mon && random(8) == 0) return PICK(MONTH_END);
  }
  int r = random(100);
  return r < 8 ? PICK(FAN) : r < 45 ? PICK(INSIDE) : r < 80 ? PICK(RANDOM_LINES) : PICK(CUTE);
}

// ---------- small helpers ----------
void burst(char kind, int n) {
  for (int i = 0; i < SPARKS && n; i++) {
    Spark &s = face.sparks[i];
    if ((int32_t)(s.until - clk) > 0) continue;
    s = { kind, 20.0f + random(88), 34.0f + random(8), (random(50) - 25) / 1000.0f, -(35 + random(30)) / 1000.0f, clk + 900 + random(400) };
    n--;
  }
}
void react(Mood m, uint32_t ms) { flash = m; flashUntil = clk + ms; }
void say(const String &s, uint32_t delayMs = 0, bool secret = false) {
  bubble = s; bubbleSecret = secret;
  bubbleAt = clk + delayMs;
  bubbleFor = textTime(s.c_str()) + (secret ? 1500 : 0);
}
bool talking() { return bubble.length() && (int32_t)(clk - bubbleAt) >= 0; }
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
  snprintf(b, sizeof b, "{\"last\":%lu,\"drinks\":%d,\"bottles\":%d,\"total\":%d,\"called\":%d,\"asleep\":%d,\"noteAt\":%lu,\"face\":%d}",
           (unsigned long)lastDrinkEpoch, drinks, bottles, totalBottles, called, asleep, (unsigned long)noteAt, face.look);
  tellApp(ROOM "/state", b, true);
}
void save() {
  store.putUInt("last", lastDrinkEpoch); store.putInt("drinks", drinks); store.putInt("bottles", bottles);
  store.putInt("total", totalBottles); store.putInt("day", today);
}

// ---------- things that happen ----------
// The future coaster should call drank() and bottleEmpty() too.
void drank() {
  if (dryMin < MIN_TUMMY_FULL && drinks > 0) { react(M_HAPPY, 2000); say(PICK(FULL), 600); return; }
  dryMin = 0; stageBefore = 0; drinks++;
  if (clockSet()) lastDrinkEpoch = time(nullptr);
  react(M_HAPPY, 3500);
  moveUntil = clk + 1500;
  burst('d', 8);
  say(PICK(DRANK), 300);
  save(); sendState();
}

void bottleEmpty() {
  if (called) { say("Already called!"); return; }
  called = true; replied = false; calledAt = clk;
  notify(false, "Bottle empty! Refill mission for you \xF0\x9F\x92\xA7");
  react(M_HAPPY, 4000);
  say("Refill called!", 800);
  sendState();
}

void bottleFilled() {
  if (!called) return;
  called = false; bottles++; totalBottles++;
  dryMin = min(dryMin, (float)MIN_HINT - 10);   // fresh start, but she still has to sip
  stageBefore = stage();
  react(M_HAPPY, 5000); moveUntil = clk + 2500;
  say("Full bottle! Cheers", 1500);
  save(); sendState();
}

void showSecret() {
  bool fresh = note.length() && clockSet() && noteDay >= dayOf(time(nullptr));
  if (note.length() && !clockSet()) fresh = true;
  react(M_WINK, 1500);
  // Your note first, then two of the built-in ones, then yours again, and so on.
  say(fresh && noteReads % 3 == 0 ? note : String(PICK(NOTES)), 1500, true);
  noteReads++;
  noteNew = false;
}

void fallAsleep() {
  asleep = true; sleepAt = clk; bubble = ""; askUntil = 0; flashUntil = 0;
  sendState();
}
void wake() {
  bool newDay = clockSet() && today != dayOf(time(nullptr));
  asleep = false; stageBefore = stage(); lastNudge = clk; nextChat = clk + 90000;
  if (newDay) {
    today = dayOf(time(nullptr)); drinks = bottles = pokes = 0;
    dryMin = 0; stageBefore = 0; lastDrinkEpoch = time(nullptr);
    called = false;
    save();
    say(PICK(HELLO), 600);
  }
  react(M_HAPPY, 3000); moveUntil = clk + 1500;
  sendState();
}

void onNote(const NetIn &m) {
  if (m.time == noteAt) return;                // the server repeats the note at every reconnect
  note = m.text; noteAt = m.time;
  noteDay = dayOf(m.time + 6 * 3600);          // written after 6 pm counts for tomorrow
  noteNew = true; noteReads = 0;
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
    if (!asleep) { react(M_HAPPY, 1500); say("Poked him!", 300); }
    return;
  }
  if (s.startsWith("face|")) {
    face.look = constrain((int)s.substring(5).toInt(), 0, LOOK_COUNT - 1);
    store.putInt("face", face.look);
    if (asleep) wake();
    react(M_WINK, 1500); say("New look!");
    sendState();
    return;
  }
  if (asleep) wake();
  if (s == "drank") drank();
  else if (s == "empty") bottleEmpty();
  else if (s == "filled") bottleFilled();
  else if (s == "omw" && called) { replied = true; react(M_HAPPY, 6000); moveUntil = clk + 3000; say("Refill incoming!", 1000); }
  else if (s == "cant" && called) { called = false; say("He's busy. Walk time?"); sendState(); }
  else if (s.startsWith("say|")) { react(M_HAPPY, 2000); say(s.substring(4), 1000); }
}

// ---------- touch ----------
// The pad is watched by its own small task, so no tap is lost while the screen is being drawn.
struct Edge { bool pin; uint32_t at; };
static QueueHandle_t edges;
void touchTask(void *) {
  bool was = false;
  for (;;) {
    Edge e = { (bool)digitalRead(TOUCH_PIN), (uint32_t)millis() };
    if (e.pin != was && xQueueSend(edges, &e, 0) == pdTRUE) was = e.pin;
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

void fingerDown(uint32_t now) {
  lastTouch = now;
  if (asleep) { touch.swallow(); wake(); return; }
  if (bubbleSecret && talking()) { bubble = ""; bubbleSecret = false; flashUntil = 0; touch.swallow(); return; }
  if (askUntil) return;
  // Something happens at once, and a bit more with every tap.
  int n = touch.taps + 1;
  react(n >= 5 ? M_HEART : n >= 3 ? M_GIGGLE : M_HAPPY, 900);
  burst(n >= 5 ? 'h' : 's', 2);
  squishV = 0.09f;
}

void onGesture(Gesture g, uint32_t now) {
  static const char *const names[] = { "", "tap", "3 taps", "short hold", "hold", "long hold" };
  if (g != G_NONE) Serial.printf("[touch] %s\n", names[g]);
  switch (g) {
    case G_TAP:
      if (askUntil) { askUntil = 0; touch.taps = 0; say("Ok, not empty"); break; }
      if (touch.taps == 7) { say("OT7! Borahae"); burst('h', 10); moveUntil = now + 1500; }
      else if (touch.taps == 2 || touch.taps % 5 == 0) say(PICK(PETTED));
      break;
    case G_TRIPLE:
      if (called) say("Already called!");
      else { flashUntil = 0; askUntil = now + 7000; say("Empty? Hold"); bubbleFor = 7000; }
      break;
    case G_SHORT: if (askUntil) askUntil = now + 5000; say("Hold longer!"); break;
    case G_HOLD:
    case G_SECRET:
      if (askUntil) { askUntil = 0; bottleEmpty(); }
      else if (g == G_HOLD) drank();
      else showSecret();
      break;
    default: break;
  }
}

void feed(bool pin, uint32_t at) {
  if ((int32_t)(at - clk) > 0) clk = at; else at = clk;
  bool wasDown = touch.down;
  Gesture g = touch.update(pin, at);
  if (touch.down && !wasDown) fingerDown(at);
  if (askUntil && touch.down) askUntil = at + 1500;             // do not time out mid-hold
  onGesture(g, at);
}
void onTouch() {
  Edge e;
  while (xQueueReceive(edges, &e, 0) == pdTRUE) { feed(touch.raw, e.at); feed(e.pin, e.at); }
  feed(touch.raw, millis());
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
    lastNudge = now; moveUntil = now + 2500;
    say(s == 1 ? PICK(HINT) : s < 4 ? PICK(ROAST) : PICK(SULK), 1500);
    nextChat = max(nextChat, now + 60000);
  }
  // Never just sits there: small moves often, a line now and then.
  bool busy = askUntil || touch.down || now < flashUntil;
  if (!busy && now > nextAct) {
    nextAct = now + random(10000, 20000);
    static const Mood acts[] = { M_CALM, M_YAWN, M_SING, M_HAPPY, M_WINK };
    int i = random(COUNT(acts));
    act = acts[i]; actUntil = now + (i ? 1900 : 0);
    if (act == M_SING) burst('n', 4);
    if (act == M_HAPPY) moveUntil = actUntil;
    if (i == 0) { lookToX = random(2) ? 7 : -7; nextLook = now + 1500; }        // peeks at something
  }
  if (!busy && s < 4 && now > nextChat && !talking()) { nextChat = now + MIN_CHAT * MINUTE + random(60000); say(chatLine()); }
  stageBefore = s;
}

void animate(uint32_t now, uint32_t dt) {
  face.t = now;
  // Eyes drain slowly, refill quickly, and preview the refill while she holds.
  uint32_t held = touch.fired ? 0 : touch.heldMs(now);
  bool holding = held > TAP_MAX_MS;
  float want = constrain(1 - dryMin / MIN_SULK, 0.0f, 1.0f);
  if (holding && !askUntil) want = max(want, min(1.0f, held / (float)HOLD_MS));

  static const Mood byStage[] = { M_CALM, M_FLAT, M_SAD, M_CRY, M_SULK };
  if (asleep) face.mood = M_SLEEP;
  else if (holding) face.mood = held >= HOLD_MS ? M_HAPPY : askUntil ? M_ASK : M_CALM;
  else if (now < flashUntil) face.mood = flash;
  else if (askUntil) face.mood = M_ASK;
  else if (now < actUntil) face.mood = act;
  else face.mood = byStage[stage()];
  face.blush = !asleep && now < flashUntil && (flash == M_HAPPY || flash == M_GIGGLE || flash == M_HEART);

  if (now > nextBlink) { blinkAt = now; nextBlink = now + random(2000, 5500); }
  uint32_t b = now - blinkAt;
  face.blink = b < 70 ? b / 70.0f : b < 150 ? 1 - (b - 70) / 80.0f : 0;

  if (now > nextLook) {
    nextLook = now + random(700, 2900);
    lookToX = random(2) ? 0 : random(-4, 5);
    lookToY = stage() > 0 ? 4 : random(-2, 3);                // thirsty: glances down at the bottle
  }
  if (stage() == 4) lookToX = 8;                              // sulking: looks away

  // Movement goes in equal steps of time, so it looks the same however fast the pictures come.
  static uint32_t stepped = 0;
  uint32_t steps = (now - stepped + FRAME / 2) / FRAME;
  if (steps > 6) { steps = 6; stepped = now; } else stepped += steps * FRAME;
  while (steps--) {
    face.level += (want - face.level) * (holding ? 0.3f : 0.12f);
    face.lookX += (lookToX - face.lookX) * 0.25f;
    face.lookY += (lookToY - face.lookY) * 0.25f;
    face.strip += ((talking() || holding ? 1 : 0) - face.strip) * 0.2f;
    // Jelly: flat while pressed, wobbles back when let go.
    if (touch.down) { face.squish += (0.2f - face.squish) * 0.5f; squishV = 0; }
    else {
      squishV = (squishV - face.squish * 0.22f) * 0.82f;
      face.squish = constrain(face.squish + squishV, -0.16f, 0.24f);
    }
  }

  face.dx = sinf(now / 47000.0f * 2 * PI) * 2;                // slow drift against burn-in
  face.dy = sinf(now / 700.0f) * 0.8f;
  if (now < moveUntil) {
    face.dx += sinf(now / 60.0f) * 4;
    face.dy -= fabsf(sinf(now / 110.0f)) * 4;
  }
  for (Spark &p : face.sparks) { p.x += p.vx * dt; p.y += p.vy * dt; }
  if (face.strip < 0.02f) face.strip = 0;
  face.dot = noteNew && !asleep;
}

void draw(uint32_t now) {
  oled.clear();
  bool off = asleep && !workTime() && now - sleepAt > 60000;   // night: screen really off
  if (!off) {
    drawFace(oled, face);
    static String shown; static uint32_t shownAt;              // kept so the strip can slide away
    uint32_t held = touch.fired ? 0 : touch.heldMs(now);
    if (held > TAP_MAX_MS) {
      if (held < HOLD_MS) drawBar(oled, held / (float)HOLD_MS);
      else drawStrip(oled, "Let go!", 0, 1);
    } else {
      if (talking()) {
        shown = bubble; shownAt = bubbleAt;
        if (now - bubbleAt >= bubbleFor) { bubble = ""; bubbleSecret = false; }
      }
      if (face.strip > 0) drawStrip(oled, shown.c_str(), now - shownAt, face.strip);
    }
  }
  oled.show();

  static int light = -1;
  int level = asleep ? 1 : 180;
  if (level != light) { oled.light(level); light = level; }
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);   // never wait for a computer that is not listening
#endif
  Wire.begin(SDA_PIN, SCL_PIN);
  pinMode(TOUCH_PIN, INPUT);
  if (!oled.start()) Serial.println("[screen] not found, check SDA 8 / SCL 9");
  oled.setTextColor(1);

  // Start-up: eyes fill with water. Holding the pad now opens Wi-Fi setup.
  store.begin("bonda", false);
  face.look = constrain((int)store.getInt("face", 3), 0, LOOK_COUNT - 1);
  uint32_t held = 0, start = millis(), prev = start;
  while (millis() - start < 3500 || held) {
    uint32_t now = millis();
    held = digitalRead(TOUCH_PIN) ? held + (now - prev) + 1 : 0;
    prev = now;
    if (held > 2000) {
      oled.clear(); oled.setCursor(0, 8);
      oled.print("Wi-Fi setup\n\nJoin: " PORTAL_SSID "\nPass: " PORTAL_PASS "\nOpen: 192.168.4.1");
      oled.show();
      portalRun();
    }
    face.t = now; face.level = min(1.0f, (now - start) / 3000.0f);
    oled.clear(); drawFace(oled, face); oled.show();
    delay(5);
  }

  lastDrinkEpoch = store.getUInt("last", 0); drinks = store.getInt("drinks", 0); bottles = store.getInt("bottles", 0);
  totalBottles = store.getInt("total", 0); today = store.getInt("day", -1);
  note = store.getString("note", ""); noteDay = store.getInt("noteDay", -1); noteAt = store.getUInt("noteAt", 0);
  Serial.println("[bonda] awake");
  randomSeed(esp_random());
  clk = millis();
  nextChat = clk + 90000;
  edges = xQueueCreate(64, sizeof(Edge));
  xTaskCreate(touchTask, "touch", 2048, nullptr, 5, nullptr);
  vTaskPrioritySet(nullptr, 2);                // the face goes before the network
  lastTouch = lastNudge = millis();
  netStart();
}

void loop() {
  static uint32_t last = millis(), next = last;
  uint32_t start = millis();
  onTouch();
  uint32_t now = clk, dt = now - last;
  last = now;
  if (askUntil && now >= askUntil) askUntil = 0;
  wantReplies = called;
  NetIn in;
  if (xQueueReceive(inbox, &in, 0) == pdTRUE) onMessage(in);
  live(now, dt);
  animate(now, dt);
  draw(now);

  // One report a minute, for the Serial Monitor.
  static uint32_t frames = 0, slowest = 0, since = now;
  frames++;
  slowest = max(slowest, (uint32_t)millis() - start);
  if (now - since >= MINUTE) {
    Serial.printf("[screen] %lu pictures a second, slowest took %lu ms\n", (unsigned long)((frames * 1000 + 500) / (now - since)), (unsigned long)slowest);
    frames = slowest = 0; since = now;
  }

  // Wait for the next beat, so the pictures come evenly. Always a short rest, so Wi-Fi gets its turn.
  next += FRAME;
  int32_t rest = next - millis();
  if (rest < 1) { rest = 1; next = millis() + 1; }
  delay(rest);
}
