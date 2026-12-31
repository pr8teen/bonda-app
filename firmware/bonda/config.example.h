// Copy this file, name the copy config.h, and fill it in. Never upload config.h.
#pragma once

#define WIFI_SSID   "your-wifi-name"
#define WIFI_PASS   "your-wifi-password"

// Message server login (see docs, Setup Part B). Works with any MQTT server that uses TLS.
// The host has no https:// in front. The username and password are the ones you add for devices,
// not the login for the website.
#define MQTT_HOST   "xxxxxxxx.emqxsl.com"
#define MQTT_PORT   8883
#define MQTT_USER   "your-mqtt-username"
#define MQTT_PASS   "your-mqtt-password"

// Secret room code shared by the pet and both phones.
// Make your own: pet- followed by 20 or so random letters and numbers.
#define ROOM        "pet-change-me"

#define TIMEZONE    "IST-5:30"

// Pet's working hours (24h). Outside these it sleeps with the screen off; a touch wakes it.
#define WORK_START  9
#define WORK_END    19
#define WEEKEND_OFF true

// Minutes since the last drink at which the mood changes.
#define MIN_HINT    40
#define MIN_PUPPY   60
#define MIN_DRAMA   90
#define MIN_SULK    120    // the eyes are fully empty here

#define MIN_TUMMY_FULL    10   // another drink sooner than this is "Tummy full!"
#define MIN_NUDGE_EVERY   10   // how often a thirsty pet wiggles for attention
#define MIN_CHAT          4    // says something by itself about this often
#define MIN_REFILL_LOCK   45   // bottle alert unlocks by itself after this
#define MAX_POKES_A_DAY   100  // keeps room in ntfy's daily limit for bottle alerts
#define MIN_NO_REPLY      10   // no reply to a bottle alert: suggests a walk

// Hold the pad during the start-up animation to open this Wi-Fi setup hotspot (192.168.4.1).
#define PORTAL_SSID "Bonda-Setup"
#define PORTAL_PASS "12345678"

// Her birthday, for example 14 and 2 for 14 February. 0 = off.
#define BIRTHDAY_DAY    0
#define BIRTHDAY_MONTH  0

#define SDA_PIN   8
#define SCL_PIN   9
#define TOUCH_PIN 7
