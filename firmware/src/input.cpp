// Sterowanie bez telefonu: przyciski UP/DOWN na płytce, akcelerometr LIS3DH (wbudowany) i gesty APDS9960.
// Każde zdarzenie wywołuje akcję wybraną w panelu (Czujniki → Przyciski / Akcelerometr / Gesty).
#include "app.h"
#include <Wire.h>
#include <ArduinoJson.h>
#include <Adafruit_LIS3DH.h>
#include <Adafruit_APDS9960.h>

static Adafruit_LIS3DH lis(&Wire);
static Adafruit_APDS9960 apds;
static JsonDocument E; static uint32_t eRev = 0;
static String act(const char* k, const char* def) { if (eRev != cfgRev) { E.clear(); deserializeJson(E, cfg.extra); eRev = cfgRev; } return String((const char*)(E[k] | def)); }
static int num(const char* k, int def) { act("", ""); return E[k] | def; }
static bool flag(const char* k, bool def) { act("", ""); return E[k] | def; }

void inputBegin() {
  Wire.begin(16, 17);   // STEMMA QT (LIS3DH na płytce jest na tej samej magistrali)
  pinMode(PIN_BUTTON_UP, INPUT_PULLUP); pinMode(PIN_BUTTON_DOWN, INPUT_PULLUP);
  if (lis.begin(0x19) || lis.begin(0x18)) { sens.lis = true; lis.setRange(LIS3DH_RANGE_2_G); lis.setDataRate(LIS3DH_DATARATE_100_HZ);
    int th = map(constrain(num("tapSens", 5), 1, 10), 1, 10, 80, 15); lis.setClick(2, th); }              // 2 = pojedyncze i podwójne stuknięcia
  if (apds.begin()) { sens.apds = true; apds.enableProximity(true); apds.enableGesture(flag("gestOn", true)); apds.enableColor(flag("apdsColor", true)); }
}

// przyciski: krótko, przytrzymanie (powtarza co 300 ms), oba razem, oba przez 10 s = tryb konfiguracji WiFi
static void buttons() {
  static uint32_t tUp = 0, tDn = 0, tBoth = 0, rep = 0; static bool both = false;
  bool up = !digitalRead(PIN_BUTTON_UP), dn = !digitalRead(PIN_BUTTON_DOWN); uint32_t m = millis();
  if (up && dn) { if (!both) { both = true; tBoth = m; screenAction(act("bBoth", "ip")); }
    if (m - tBoth > 10000) { cfg.ssid = ""; saveSettings(); histSave(); delay(200); ESP.restart(); } tUp = tDn = 0; return; }
  if (both) { if (!up && !dn) both = false; return; }
  auto handle = [&](bool p, uint32_t& t0, const char* kS, const char* dS, const char* kL, const char* dL) {
    if (p && !t0) { t0 = m; rep = 0; }
    else if (p && m - t0 > 600 && m - rep > 300) { rep = m; screenAction(act(kL, dL)); }
    else if (!p && t0) { if (m - t0 <= 600 && m - t0 > 30) screenAction(act(kS, dS)); t0 = 0; } };
  handle(up, tUp, "bUp", "next", "bUpL", "bri+"); handle(dn, tDn, "bDn", "prev", "bDnL", "bri-");
}

// LIS3DH: stuknięcia, potrząśnięcie, orientacja (autoobrót)
static void accel() {
  if (!sens.lis) return; static uint32_t t = 0, shakeT = 0; static float last = 0; if (millis() - t < 20) return; t = millis();
  uint8_t c = lis.getClick(); if (c & 0x30) sens.tapAt = millis(); if (c & 0x30) screenAction(act((c & 0x20) ? "tap2" : "tap1", (c & 0x20) ? "dash" : "next"));
  sensors_event_t e; lis.getEvent(&e); sens.ax = e.acceleration.x; sens.ay = e.acceleration.y; sens.az = e.acceleration.z; float a = sqrtf(e.acceleration.x * e.acceleration.x + e.acceleration.y * e.acceleration.y + e.acceleration.z * e.acceleration.z);
  if (fabsf(a - last) > 12 && millis() - shakeT > 1500) { shakeT = millis(); sens.shakeAt = millis(); screenAction(act("shake", "ip")); } last = a;
  if (flag("autoRot", true)) { static int cnt = 0; String up = act("upAx", "y+");   // która oś pokazuje „w górę”, gdy DeskDots stoi prosto (kalibracja w panelu)
    float v = (up[0] == 'x' ? e.acceleration.x : up[0] == 'z' ? e.acceleration.z : e.acceleration.y) * (up[1] == '-' ? -1 : 1); bool ud = v < -6;
    if (ud != upsideDown) { if (++cnt > 25) { upsideDown = ud; cnt = 0; } } else cnt = 0; }
}

// APDS9960: gesty ręką
static void gestures() {
  if (!sens.apds || !flag("gestOn", true)) return; static uint32_t t = 0, nearT = 0; if (millis() - t < 50) return; t = millis();
  uint8_t g = apds.readGesture(); if (g) { sens.gest = g == APDS9960_LEFT ? "L" : g == APDS9960_RIGHT ? "R" : g == APDS9960_UP ? "U" : "D"; sens.gestAt = millis(); }
  if (g == APDS9960_LEFT) screenAction(act("gL", "next")); else if (g == APDS9960_RIGHT) screenAction(act("gR", "prev"));
  else if (g == APDS9960_UP) screenAction(act("gU", "bri+")); else if (g == APDS9960_DOWN) screenAction(act("gD", "bri-"));
  static uint32_t tc = 0; if (millis() - tc > 2000 && apds.colorDataReady()) { tc = millis(); uint16_t r, g, b, c; apds.getColorData(&r, &g, &b, &c);
    sens.cr = r; sens.cg = g; sens.cb = b; sens.cc = c; sens.cct = apds.calculateColorTemperature(r, g, b); sens.clux = apds.calculateLux(r, g, b); }
  uint8_t p = apds.readProximity(); sens.prox = p; int th = 255 - num("gestSens", 3) * 30;
  if (p > th) { if (!nearT) nearT = millis(); else if (millis() - nearT > 1000) { screenAction(act("gNear", "dash")); nearT = millis() + 4000; } } else if (millis() > nearT) nearT = 0;
}

void inputLoop() { buttons(); accel(); gestures(); }
