// Wi-Fi and messages. Runs in its own task so the face never freezes.
// The message server (MQTT) carries everything between the pet and the app:
//   ROOM/cmd     app -> pet   "id|command" or "id|command|text"
//   ROOM/ack     pet -> app   "id", so the app knows the pet really got it
//   ROOM/note    app -> pet   "time|text", kept by the server until replaced
//   ROOM/state   pet -> app   JSON, kept
//   ROOM/online  pet -> app   1 or 0, kept
// ntfy only makes the phone buzz (ROOM-alert) and carries its three reply buttons (ROOM-cmd).
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Arduino_JSON.h>
#include <time.h>
#include <mqtt_client.h>
#include <esp_crt_bundle.h>
#include "config.h"

extern const uint8_t caStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caEnd[]   asm("_binary_x509_crt_bundle_end");

enum From { FROM_APP, FROM_NTFY, FROM_NOTE, FROM_CONNECTED };
struct NetIn  { From from; char id[12]; char text[200]; uint32_t time; };
struct NetOut { bool poke; char body[120]; };
static QueueHandle_t inbox, outbox;
static volatile bool wantReplies = false;      // a bottle alert is open: listen for ntfy buttons
static volatile bool mqttUp = false;
static esp_mqtt_client_handle_t mqtt = nullptr;

static bool clockSet() { return time(nullptr) > 1700000000; }

// Returns the HTTP status, or a negative number when there was no connection.
static int publish(HTTPClient &http, NetworkClientSecure &tls, const NetOut &m) {
  if (!http.begin(tls, "https://ntfy.sh/" ROOM "-alert")) return -1;
  if (m.poke) {
    http.addHeader("Title", "Poke");
    http.addHeader("Tags", "point_right");
  } else {
    const String cmd = "https://ntfy.sh/" ROOM "-cmd, method=POST, body=";
    http.addHeader("Title", "Bonda says");
    http.addHeader("Priority", "high");
    http.addHeader("Tags", "droplet");
    http.addHeader("Actions", "http, On my way, " + cmd + "omw; http, Filled, " + cmd + "filled; http, Not now, " + cmd + "cant");
  }
  int code = http.POST((uint8_t *)m.body, strlen(m.body));
  Serial.printf("[net] %s sent, result %d%s\n", m.poke ? "poke" : "alert", code, code == 200 ? " (ok)" : code == 429 ? " (daily limit reached)" : "");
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
    in.from = FROM_NTFY;
    strlcpy(in.text, (const char *)m["message"], sizeof in.text);
    in.time = (uint32_t)(double)m["time"];
    xQueueSend(inbox, &in, pdMS_TO_TICKS(2000));
  }
  if (newest != lastId) { lastId = newest; store.putString("lastId", lastId); }
}

static bool topicIs(esp_mqtt_event_handle_t e, const char *t) {
  return e->topic_len == (int)strlen(t) && !memcmp(e->topic, t, e->topic_len);
}

static void onMqtt(void *, esp_event_base_t, int32_t id, void *data) {
  auto e = (esp_mqtt_event_handle_t)data;
  if (id == MQTT_EVENT_CONNECTED) {
    mqttUp = true;
    Serial.println("[mqtt] connected");
    esp_mqtt_client_subscribe_single(mqtt, ROOM "/cmd", 1);
    esp_mqtt_client_subscribe_single(mqtt, ROOM "/note", 1);
    esp_mqtt_client_enqueue(mqtt, ROOM "/online", "1", 0, 1, 1, true);
    NetIn in = {}; in.from = FROM_CONNECTED;
    xQueueSend(inbox, &in, 0);
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    if (mqttUp) Serial.println("[mqtt] lost, will reconnect");
    mqttUp = false;
  } else if (id == MQTT_EVENT_ERROR) {
    if (e->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) Serial.println("[mqtt] refused, check MQTT_USER and MQTT_PASS");
    else Serial.println("[mqtt] cannot reach the server, check MQTT_HOST, MQTT_PORT and the internet");
  } else if (id == MQTT_EVENT_DATA) {
    if (e->data_len != e->total_data_len || e->data_len <= 0) return;   // too long, or an emptied note
    NetIn in = {};
    in.from = topicIs(e, ROOM "/note") ? FROM_NOTE : FROM_APP;
    // Both kinds start with a short field: "id|..." or "time|..."
    const char *bar = (const char *)memchr(e->data, '|', e->data_len);
    if (!bar || bar - e->data >= (int)sizeof in.id) return;
    memcpy(in.id, e->data, bar - e->data);
    int n = min(e->data_len - (int)(bar + 1 - e->data), (int)sizeof in.text - 1);
    memcpy(in.text, bar + 1, n);
    if (in.from == FROM_NOTE) in.time = strtoul(in.id, nullptr, 10);
    xQueueSend(inbox, &in, pdMS_TO_TICKS(500));
  }
}

static void mqttStart() {
  esp_mqtt_client_config_t c = {};
  c.broker.address.uri = "mqtts://" MQTT_HOST;
  c.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;
  c.broker.address.port = MQTT_PORT;
  c.credentials.username = MQTT_USER;
  c.credentials.authentication.password = MQTT_PASS;
  c.session.keepalive = 20;
  c.session.last_will.topic = ROOM "/online";
  c.session.last_will.msg = "0";
  c.session.last_will.qos = 1;
  c.session.last_will.retain = 1;
  mqtt = esp_mqtt_client_init(&c);
  if (!mqtt) { Serial.println("[mqtt] bad settings, check MQTT_HOST"); return; }
  esp_mqtt_client_register_event(mqtt, MQTT_EVENT_ANY, onMqtt, nullptr);
  esp_mqtt_client_start(mqtt);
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
  tls.setCACertBundle(caStart, caEnd - caStart);   // MQTT uses these certificates too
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
    if (!mqtt) mqttStart();
    NetOut out;
    // Peek first: a message leaves the queue only once it has really been sent.
    if (xQueuePeek(outbox, &out, pdMS_TO_TICKS(200)) == pdTRUE) {
      int code = publish(http, tls, out);
      // Alerts are retried until sent. A failed poke is dropped so it cannot hold up an alert.
      if (code == 200 || out.poke) xQueueReceive(outbox, &out, 0);
      else vTaskDelay(pdMS_TO_TICKS(code == 429 ? 60000 : 5000));   // 429 = ntfy limit reached
    }
    if (wantReplies && millis() - lastPoll > 8000) { poll(http, tls, store, lastId); lastPoll = millis(); }
  }
}

void netStart() {
  inbox = xQueueCreate(8, sizeof(NetIn));
  outbox = xQueueCreate(8, sizeof(NetOut));
  xTaskCreate(netTask, "net", 12288, nullptr, 1, nullptr);
}

// Makes the phone buzz. Never blocks. If the queue is full of pokes, they make way for an alert.
void notify(bool poke, const char *body) {
  NetOut m = {}; m.poke = poke; strlcpy(m.body, body, sizeof m.body);
  if (xQueueSend(outbox, &m, 0) == pdTRUE || poke) return;
  xQueueReset(outbox);
  xQueueSend(outbox, &m, 0);
}

// Tells the app. When offline nothing is queued: the state is sent again on reconnect.
void tellApp(const char *topic, const char *body, bool keep) {
  if (mqttUp) esp_mqtt_client_enqueue(mqtt, topic, body, 0, 1, keep, true);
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
