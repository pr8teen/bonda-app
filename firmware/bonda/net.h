// Wi-Fi and messages (ntfy.sh). Runs in its own task so the face never freezes.
//   ROOM-cmd    phones -> pet
//   ROOM-state  pet -> app
//   ROOM-alert  pet -> notifications on your phone
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Arduino_JSON.h>
#include <time.h>
#include "config.h"

extern const uint8_t caStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caEnd[]   asm("_binary_x509_crt_bundle_end");

struct NetIn  { char text[200]; uint32_t time; };
struct NetOut { bool alert; char body[260]; };
static QueueHandle_t inbox, outbox;

static bool clockSet() { return time(nullptr) > 1700000000; }

// Returns the HTTP status, or a negative number when there was no connection.
static int publish(HTTPClient &http, NetworkClientSecure &tls, const NetOut &m) {
  if (!http.begin(tls, String("https://ntfy.sh/" ROOM) + (m.alert ? "-alert" : "-state"))) return -1;
  if (m.alert) {
    const String cmd = "https://ntfy.sh/" ROOM "-cmd, method=POST, body=";
    http.addHeader("Title", "Bonda says");
    http.addHeader("Priority", "high");
    http.addHeader("Tags", "droplet");
    http.addHeader("Actions", "http, On my way, " + cmd + "omw; http, Filled, " + cmd + "filled; http, Not now, " + cmd + "cant");
  }
  int code = http.POST((uint8_t *)m.body, strlen(m.body));
  Serial.printf("[net] %s sent, result %d%s\n", m.alert ? "alert" : "state", code, code == 200 ? " (ok)" : code == 429 ? " (daily limit reached)" : "");
  http.end();
  return code;
}

static void poll(HTTPClient &http, NetworkClientSecure &tls, Preferences &store, String &lastId) {
  String since = lastId.length() ? lastId : String("10m");
  if (!http.begin(tls, "https://ntfy.sh/" ROOM "-cmd/json?poll=1&since=" + since)) return;
  String body;
  bool ok = http.GET() == 200;
  if (ok) body = http.getString();
  http.end();
  if (!ok) return;

  String newest = lastId;
  for (int from = 0; from < (int)body.length();) {
    int nl = body.indexOf('\n', from);
    if (nl < 0) nl = body.length();
    JSONVar m = JSON.parse(body.substring(from, nl));
    from = nl + 1;
    if (JSON.typeof(m) != "object" || !m.hasOwnProperty("message")) continue;
    newest = (const char *)m["id"];
    NetIn in = {};
    strlcpy(in.text, (const char *)m["message"], sizeof in.text);
    in.time = (uint32_t)(double)m["time"];
    xQueueSend(inbox, &in, pdMS_TO_TICKS(2000));
  }
  if (newest != lastId) { lastId = newest; store.putString("lastId", lastId); }
}

static void netTask(void *) {
  Preferences store;
  store.begin("bondanet", false);
  String ssid = store.getString("ssid", WIFI_SSID), pass = store.getString("pass", WIFI_PASS);
  String lastId = store.getString("lastId", "");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), pass.c_str());
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");

  NetworkClientSecure tls;
  tls.setCACertBundle(caStart, caEnd - caStart);
  tls.setTimeout(8000);
  HTTPClient http;
  http.setReuse(true);
  http.setTimeout(8000);

  uint32_t lastPoll = 0, lastTry = millis();
  bool online = false;
  Serial.printf("[wifi] joining %s\n", ssid.c_str());
  for (;;) {
    if ((WiFi.status() == WL_CONNECTED) != online) {
      online = !online;
      Serial.println(online ? "[wifi] connected" : "[wifi] lost, will keep trying");
    }
    if (WiFi.status() != WL_CONNECTED) {
      if (millis() - lastTry > 30000) { lastTry = millis(); Serial.println("[wifi] not connected yet, trying again"); WiFi.disconnect(); WiFi.begin(ssid.c_str(), pass.c_str()); }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    NetOut out;
    // Peek first: a message leaves the queue only once it has really been sent.
    if (xQueuePeek(outbox, &out, pdMS_TO_TICKS(200)) == pdTRUE) {
      int code = publish(http, tls, out);
      // Alerts are retried until sent. A refused state update is dropped so it cannot hold up an alert.
      if (code == 200 || (code > 0 && !out.alert)) xQueueReceive(outbox, &out, 0);
      else vTaskDelay(pdMS_TO_TICKS(code == 429 ? 60000 : 5000));   // 429 = ntfy limit reached
    }
    if (millis() - lastPoll > 12000 || !lastPoll) { poll(http, tls, store, lastId); lastPoll = millis(); }
  }
}

void netStart() {
  inbox = xQueueCreate(8, sizeof(NetIn));
  outbox = xQueueCreate(8, sizeof(NetOut));
  xTaskCreate(netTask, "net", 12288, nullptr, 1, nullptr);
}

// Never blocks. If the queue is full (long time offline) the oldest state is dropped, never an alert.
void netSend(bool alert, const char *body) {
  NetOut m; m.alert = alert; strlcpy(m.body, body, sizeof m.body);
  if (xQueueSend(outbox, &m, 0) == pdTRUE || !alert) return;
  NetOut old[8]; int n = 0;
  while (n < 8 && xQueueReceive(outbox, &old[n], 0) == pdTRUE) n++;
  for (int i = 0; i < n; i++) if (old[i].alert) xQueueSend(outbox, &old[i], 0);
  xQueueSend(outbox, &m, 0);
}

// --- Wi-Fi setup page ---
static WebServer portal(80);

void portalRun() {   // never returns
  WiFi.mode(WIFI_AP);
  WiFi.softAP(PORTAL_SSID, PORTAL_PASS);
  portal.on("/", [] {
    portal.send(200, "text/html",
      "<meta name=viewport content='width=device-width'><body style='font:18px sans-serif;max-width:360px;margin:40px auto'>"
      "<h2>Bonda Wi-Fi</h2><form action=/save method=post><p>Name<br><input name=ssid required style='font:inherit;width:100%'>"
      "<p>Password<br><input name=pass type=password style='font:inherit;width:100%'><p><button style='font:inherit'>Save</button></form>");
  });
  portal.on("/save", HTTP_POST, [] {
    if (!portal.arg("ssid").length()) { portal.send(400, "text/plain", "Wi-Fi name is needed"); return; }
    Preferences store; store.begin("bondanet", false);
    store.putString("ssid", portal.arg("ssid")); store.putString("pass", portal.arg("pass"));
    store.end();
    portal.send(200, "text/plain", "Saved. Restarting...");
    delay(1500);
    ESP.restart();
  });
  portal.begin();
  for (;;) { portal.handleClient(); delay(2); }
}
