#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>
#include "secrets.h"
#include "sun.h"
#include "light.h"
#include "ui.h"

#ifndef LED_PIN
#define LED_PIN 1
#endif
#ifndef NUM_LEDS
#define NUM_LEDS 220
#endif
#ifndef TZ_INFO
#define TZ_INFO "CET-1CEST,M3.5.0,M10.5.0/3"  // POSIX TZ string, Europe/Prague
#endif
#ifndef MAX_MA
#define MAX_MA 4000
#endif
#define MA_PER_CHANNEL 20  // calibration knob: WS2812B ~20 mA per channel at full

const char *ANIMS[] = {"none", "pulse", "blobs"};

struct Settings {
  uint8_t on = 1, bri = 128, autoColor = 1, anim = 0;
  uint32_t color = 0xFF8040;
  uint8_t alarm = 1, alarmAuto = 1, ramp = 30;
  uint16_t alarmMin = 7 * 60;
  uint8_t stayOn = 1, offAfter = 0, nightOff = 1;
  uint16_t offAfterMin = 60, nightOffMin = 0;
  uint32_t morning = 0xFFFEFA, evening = 0xFF9000;  // ~6500 K / ~2100 K without blue
  uint8_t offBefore = 1, offBeforeH = 8;
  // append-only: older saved blobs load as a prefix, new fields keep defaults
} S;

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);
Preferences prefs;

int sunrise = 6 * 60, sunset = 18 * 60, sunDay = -1;
bool alarmActive = false, autoOffPending = false;
int alarmTarget = 0, alarmDoneDay = -1;
RGB previewColor;
uint32_t previewUntil = 0;  // millis() deadline for showing a picked colour
float level = 0;  // smoothed output brightness 0..1

bool timeValid(tm &t) {
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return now > 1700000000;
}

float nowMinutes(tm &t) { return t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.f; }

int alarmTime() { return S.alarmAuto ? sunrise : S.alarmMin; }
int offBeforeTime() { return (alarmTime() - S.offBeforeH * 60 + 1440) % 1440; }

void save() { prefs.putBytes("s", &S, sizeof S); }

// "HH:MM" -> minutes, -1 if invalid
int parseHHMM(const String &a) {
  int c = a.indexOf(':'), h = a.toInt(), m = a.substring(c + 1).toInt();
  return c > 0 && h >= 0 && h < 24 && m >= 0 && m < 60 ? h * 60 + m : -1;
}

String hhmm(int m) {
  char b[6];
  snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60);
  return b;
}

void sendState() {
  tm t;
  bool ok = timeValid(t);
  char b[1024];
  snprintf(b, sizeof b,
           "{\"on\":%d,\"bri\":%d,\"auto\":%d,\"color\":\"%06lx\",\"anim\":\"%s\","
           "\"alarm\":%d,\"alarmAuto\":%d,\"alarmTime\":\"%s\",\"ramp\":%d,"
           "\"stayOn\":%d,\"offAfter\":%d,\"offAfterMin\":%d,\"nightOff\":%d,\"nightOffTime\":\"%s\","
           "\"offBefore\":%d,\"offBeforeH\":%d,\"offBeforeTime\":\"%s\","
           "\"synced\":%d,\"time\":\"%s\",\"sunrise\":\"%s\",\"sunset\":\"%s\","
           "\"nextAlarm\":\"%s\",\"alarmActive\":%d,\"morning\":\"%06lx\",\"evening\":\"%06lx\",\"mix\":%d}",
           S.on, S.bri, S.autoColor, (unsigned long)S.color, ANIMS[S.anim], S.alarm, S.alarmAuto,
           hhmm(S.alarmMin).c_str(), S.ramp, S.stayOn, S.offAfter, S.offAfterMin, S.nightOff,
           hhmm(S.nightOffMin).c_str(), S.offBefore, S.offBeforeH, hhmm(offBeforeTime()).c_str(), ok, ok ? hhmm(t.tm_hour * 60 + t.tm_min).c_str() : "--:--",
           hhmm(sunrise).c_str(), hhmm(sunset).c_str(), hhmm(alarmTime()).c_str(), alarmActive,
           (unsigned long)S.morning, (unsigned long)S.evening,
           (int)lroundf(100 * autoMix(ok ? t.tm_hour * 60 + t.tm_min : 720, sunset)));
  server.send(200, "application/json", b);
}

void handleSet() {
  auto has = [](const char *k) { return server.hasArg(k); };
  auto num = [](const char *k) { return server.arg(k).toInt(); };
  if (has("on")) S.on = num("on") != 0, autoOffPending = false;
  if (has("bri")) S.bri = constrain(num("bri"), 0, 255);
  if (has("auto")) S.autoColor = num("auto") != 0;
  auto hex = [](const char *k) { return strtoul(server.arg(k).c_str() + (server.arg(k)[0] == '#'), nullptr, 16) & 0xFFFFFF; };
  auto preview = [](uint32_t c) { previewColor = hexToRGB(c), previewUntil = millis() + 5000; };
  if (has("preview")) {  // live picker colour, not saved
    preview(hex("preview"));
    server.send(204);
    return;
  }
  if (has("color")) preview(S.color = hex("color"));
  if (has("morning")) preview(S.morning = hex("morning"));
  if (has("evening")) preview(S.evening = hex("evening"));
  if (has("anim"))
    for (int i = 0; i < 3; i++)
      if (server.arg("anim") == ANIMS[i]) S.anim = i;
  if (has("alarm")) S.alarm = num("alarm") != 0;
  if (has("alarmAuto")) S.alarmAuto = num("alarmAuto") != 0;
  if (has("alarmTime") && parseHHMM(server.arg("alarmTime")) >= 0) S.alarmMin = parseHHMM(server.arg("alarmTime"));
  if (has("ramp")) S.ramp = constrain(num("ramp"), 1, 120);
  if (has("stayOn")) S.stayOn = num("stayOn") != 0;
  if (has("offAfter")) S.offAfter = num("offAfter") != 0;
  if (has("offAfterMin")) S.offAfterMin = constrain(num("offAfterMin"), 1, 600);
  if (has("nightOff")) S.nightOff = num("nightOff") != 0;
  if (has("nightOffTime") && parseHHMM(server.arg("nightOffTime")) >= 0) S.nightOffMin = parseHHMM(server.arg("nightOffTime"));
  if (has("offBefore")) S.offBefore = num("offBefore") != 0;
  if (has("offBeforeH")) S.offBeforeH = constrain(num("offBeforeH"), 1, 16);
  alarmActive = false;  // any interaction ends a running alarm
  save();
  sendState();
}

// Updates alarm state; returns ramp progress 0..1 while active, -1 otherwise.
float updateAlarm(tm &t) {
  int day = t.tm_yday;
  float now = nowMinutes(t);
  int target = alarmTime();
  if (!alarmActive && S.alarm && !S.on && alarmDoneDay != day && now >= target - S.ramp && now < target) {
    alarmActive = true;
    alarmTarget = target;
    alarmDoneDay = day;
  }
  if (!alarmActive) return -1;
  if (S.stayOn && now >= alarmTarget) {  // hand over to normal light
    alarmActive = false;
    S.on = 1;
    autoOffPending = true;
    save();
    return -1;
  }
  if (now > alarmTarget + 30 || now < alarmTarget - S.ramp) {  // 30 min hold after target
    alarmActive = false;
    return -1;
  }
  return constrain((now - (alarmTarget - S.ramp)) / S.ramp, 0.f, 1.f);
}

void render() {
  tm t;
  bool ok = timeValid(t);
  if (ok && t.tm_yday != sunDay) {
    time_t now = time(nullptr);
    tm u;
    gmtime_r(&now, &u);
    int off = (t.tm_hour - u.tm_hour) * 60 + t.tm_min - u.tm_min;  // local - UTC, minutes
    float tz = (off > 720 ? off - 1440 : off < -720 ? off + 1440 : off) / 60.f;
    int r = sunEvent(t.tm_yday, true, tz), s = sunEvent(t.tm_yday, false, tz);
    if (r >= 0 && s >= 0) sunrise = r, sunset = s;
    sunDay = t.tm_yday;
  }
  int m = ok ? t.tm_hour * 60 + t.tm_min : 720;
  float p = ok ? updateAlarm(t) : -1;
  // scheduled turn-offs fire once per day; turning back on afterwards sticks
  auto offAt = [&](bool enabled, int minute, int &doneDay) {
    if (ok && enabled && m == minute && doneDay != t.tm_yday) {
      doneDay = t.tm_yday;
      if (S.on) S.on = 0, save();
    }
  };
  static int nightOffDay = -1, beforeOffDay = -1;
  offAt(S.nightOff, S.nightOffMin, nightOffDay);
  offAt(S.offBefore && S.alarm, offBeforeTime(), beforeOffDay);
  if (ok && autoOffPending && S.offAfter && m >= alarmTarget + S.offAfterMin) {
    autoOffPending = false;
    S.on = 0;
    save();
  }

  RGB base;
  float target;
  uint8_t anim = S.anim;
  if (p >= 0) {
    base = kelvinToRGB(alarmKelvin(p));
    target = alarmLevel(p);
    anim = 0;
  } else {
    base = S.autoColor ? autoColor(m, sunset, S.morning, S.evening) : hexToRGB(S.color);
    target = S.on ? powf(S.bri / 255.f, 2.2f) : 0;
    if ((int32_t)(previewUntil - millis()) > 0) {  // shown even when the strip is off
      base = previewColor;
      target = powf(max<int>(S.bri, 60) / 255.f, 2.2f);
      anim = 0;
    }
  }
  level += (target - level) * 0.05f;

  static RGB px[NUM_LEDS];
  float secs = millis() / 1000.f, total = 0;
  for (int i = 0; i < NUM_LEDS; i++) {
    float f = 1;
    if (anim == 1) f = 0.55f + 0.45f * sinf(secs * 2 * PI / 6);
    if (anim == 2) {
      f = 0.12f;
      for (int b = 0; b < 4; b++) {
        float c = fmodf(secs * (3 + 2.3f * b) + b * NUM_LEDS / 4.f, NUM_LEDS);
        float d = fabsf(i - c);
        d = fminf(d, NUM_LEDS - d);
        f += expf(-d * d / 60);
      }
      f = fminf(f, 1);
    }
    f *= level;
    px[i] = {base.r * f, base.g * f, base.b * f};
    total += px[i].r + px[i].g + px[i].b;
  }
  float scale = fminf(1, MAX_MA / (total * MA_PER_CHANNEL + 1e-6f));
  for (int i = 0; i < NUM_LEDS; i++)
    strip.setPixelColor(i, px[i].r * scale * 255 + .5f, px[i].g * scale * 255 + .5f, px[i].b * scale * 255 + .5f);
  strip.show();
}

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.show();
  prefs.begin("ambiled");
  size_t n = prefs.getBytesLength("s");
  if (n && n <= sizeof S) prefs.getBytes("s", &S, n);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname("ambiled");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // C3 SuperMini antenna won't associate at full power
  configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");

  server.on("/", [] { server.send(200, "text/html", UI); });
  server.on("/state", sendState);
  server.on("/set", handleSet);
  // OTA: curl -F "firmware=@firmware.bin" http://ambiled.local/update
  server.on(
      "/update", HTTP_POST,
      [] {
        bool ok = !Update.hasError();
        server.send(ok ? 200 : 500, "text/plain", ok ? "OK, rebooting\n" : Update.errorString());
        if (ok) {
          delay(300);
          ESP.restart();
        }
      },
      [] {
        HTTPUpload &u = server.upload();
        if (u.status == UPLOAD_FILE_START) Update.begin(UPDATE_SIZE_UNKNOWN);
        else if (u.status == UPLOAD_FILE_WRITE) Update.write(u.buf, u.currentSize);
        else if (u.status == UPLOAD_FILE_END) Update.end(true);
        else if (u.status == UPLOAD_FILE_ABORTED) Update.abort();
      });
  server.begin();
}

void loop() {
  static bool netUp = false;
  if (!netUp && WiFi.status() == WL_CONNECTED) {
    netUp = true;
    MDNS.begin("ambiled");
    MDNS.addService("http", "tcp", 80);
    Serial.printf("AmbiLED at http://%s  (http://ambiled.local)\n", WiFi.localIP().toString().c_str());
  }
  server.handleClient();

  static uint32_t last = 0;
  if (millis() - last >= 20) {
    last = millis();
    render();
  }
}
