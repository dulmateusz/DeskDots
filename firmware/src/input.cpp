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

// akcja z zapamiętanym źródłem – panel pokazuje, co wykryto i co się stało
static void go(const char* src, const String& a) { sens.actSrc = src; sens.act = a; sens.actAt = millis(); screenAction(a); }
static const char* const TK[][2] = {{"tap1","next"},{"tap2","dash"},{"shake","ip"},{"gL","next"},{"gR","prev"},{"gU","bri+"},{"gD","bri-"},{"gNear","dash"},{"bUp","next"},{"bUpL","bri+"},{"bDn","prev"},{"bDnL","bri-"},{"bBoth","ip"}};
static volatile int testK = -1;
bool inputTest(const String& k) { for (int i = 0; i < 13; i++) if (k == TK[i][0]) { testK = i; return true; } return false; }   // „Testowanie akcji” w panelu; wykonuje pętla główna
// czułość stuknięć i praca czujnika gestów – od razu po zapisie, bez restartu
static void inputCfg() { if (testK >= 0) { int i = testK; testK = -1; go(TK[i][0], act(TK[i][0], TK[i][1])); }
  static uint32_t rev = 0xFFFFFFFF; if (rev == cfgRev) return; bool first = rev == 0xFFFFFFFF; rev = cfgRev; if (first) return;
  static int lt = -1, lg = -1, lc = -1; int t = constrain(num("tapSens", 5), 1, 10), g = flag("gestOn", true), c = flag("apdsColor", true);
  if (sens.lis && t != lt) lis.setClick(2, map(t, 1, 10, 80, 15)); if (sens.apds && g != lg) apds.enableGesture(g); if (sens.apds && c != lc) apds.enableColor(c); lt = t; lg = g; lc = c; }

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
    if (p && !t0) { t0 = m; rep = 0; ledEvent(LED_BTN); }
    else if (p && m - t0 > 600 && m - rep > 300) { rep = m; screenAction(act(kL, dL)); }
    else if (!p && t0) { if (m - t0 <= 600 && m - t0 > 30) screenAction(act(kS, dS)); t0 = 0; } };
  handle(up, tUp, "bUp", "next", "bUpL", "bri+"); handle(dn, tDn, "bDn", "prev", "bDnL", "bri-");
}

// LIS3DH: stuknięcia, potrząśnięcie, orientacja (autoobrót)
static void accel() {
  if (!sens.lis) return; static uint32_t t = 0, shakeT = 0; if (millis() - t < 20) return; t = millis();
  sensors_event_t e; lis.getEvent(&e); float v3[3] = {e.acceleration.x, e.acceleration.y, e.acceleration.z}; sens.ax = v3[0]; sens.ay = v3[1]; sens.az = v3[2];
  // potrząśnięcie = co najmniej 3 zmiany kierunku w ciągu sekundy, każda mocniejsza niż próg (bez grawitacji)
  static float lp[3] = {0, 0, 0}, pk[3] = {0, 0, 0}; static bool init = false; static int turns = 0; static uint32_t turnT = 0, tapT = 0, moveT = 0; static uint8_t tapK = 0;
  if (!init) { init = true; memcpy(lp, v3, sizeof lp); } float d[3], m2 = 0, dot = 0, th = 8.0f - 0.7f * constrain(num("shakeSens", 5), 1, 10);
  for (int k = 0; k < 3; k++) { lp[k] += (v3[k] - lp[k]) * 0.04f; d[k] = v3[k] - lp[k]; m2 += d[k] * d[k]; dot += d[k] * pk[k]; }
  sens.accPk = max(sens.accPk, sqrtf(m2)); sens.rd[5] = millis();
  if (turns && millis() - turnT > 600) { turns = 0; pk[0] = pk[1] = pk[2] = 0; dot = 0; }
  if (m2 > th * th && (!turns || dot < 0)) { turns++; turnT = millis(); memcpy(pk, d, sizeof pk); if (turns >= 2) moveT = millis(); }
  if (turns >= 4 && millis() - shakeT > 1500) { shakeT = sens.shakeAt = millis(); turns = 0; tapK = 0; go("shake", act("shake", "ip")); }
  // stuknięcie: akcja po 0,35 s, żeby początek potrząsania nie przełączał ekranu
  uint8_t c = lis.getClick(); if ((c & 0x30) && millis() - shakeT > 1500) { tapK = (c & 0x20) ? 2 : max(tapK, (uint8_t)1); if (!tapT || !(tapK == 2)) tapT = millis(); }
  if (tapK && millis() - tapT > 350) { if (millis() - moveT > 700) { sens.tapAt = millis(); sens.tapKind = tapK; go(tapK == 2 ? "tap2" : "tap1", act(tapK == 2 ? "tap2" : "tap1", tapK == 2 ? "dash" : "next")); } tapK = 0; tapT = 0; }
  if (flag("moveAlert", false)) { static uint8_t mv = 0; static uint32_t quiet = 0, said = 0; static bool moved = false; uint32_t q = millis();   // przesunięcie: ruch trwający co najmniej pół sekundy, bez potrząsania; stuknięcie jest krótsze
    if (m2 > .25f) { if (mv < 40) mv++; quiet = q; if (mv >= 25) moved = true; } else if (mv && q - quiet > 200) mv--;
    if (moved && q - quiet > 1500) { moved = false; mv = 0; if (q > 60000UL && q - shakeT > 4000 && (!said || q - said > 60000UL)) { said = q; notifyShow(T("PRZESUNIĘTO DESKDOTS","DESKDOTS MOVED"), T("CZUJNIK POŁOŻENIA","POSITION SENSOR"), "", T("SYSTEM","SYSTEM"), false); } } }
  if (flag("autoRot", true)) { static int cnt = 0; String up = act("upAx", "y+");   // która oś pokazuje „w górę”, gdy DeskDots stoi prosto (kalibracja w panelu)
    float v = (up[0] == 'x' ? e.acceleration.x : up[0] == 'z' ? e.acceleration.z : e.acceleration.y) * (up[1] == '-' ? -1 : 1); bool ud = v < -6;
    if (ud != upsideDown) { if (++cnt > 25) { upsideDown = ud; cnt = 0; } } else cnt = 0; }
}

// APDS9960: gesty ręką
static void gestures() {
  if (!sens.apds) return; static uint32_t t = 0, nearT = 0; if (millis() - t < 50) return; t = millis(); sens.rd[4] = t;
  static uint32_t tc = 0; if (flag("apdsColor", true) && millis() - tc > 2000 && apds.colorDataReady()) { tc = millis(); uint16_t r, g, b, c; apds.getColorData(&r, &g, &b, &c);   // barwa światła działa też przy wyłączonych gestach
    sens.cr = r; sens.cg = g; sens.cb = b; sens.cc = c; sens.cct = apds.calculateColorTemperature(r, g, b); sens.clux = apds.calculateLux(r, g, b); }
  if (!flag("gestOn", true)) return;
  uint8_t g = apds.readGesture(); if (g) { sens.gest = g == APDS9960_LEFT ? "L" : g == APDS9960_RIGHT ? "R" : g == APDS9960_UP ? "U" : "D"; sens.gestAt = millis(); }
  if (g == APDS9960_LEFT) go("gL", act("gL", "next")); else if (g == APDS9960_RIGHT) go("gR", act("gR", "prev"));
  else if (g == APDS9960_UP) go("gU", act("gU", "bri+")); else if (g == APDS9960_DOWN) go("gD", act("gD", "bri-"));
  uint8_t p = apds.readProximity(); sens.prox = p; int th = 255 - num("gestSens", 3) * 30;
  if (p > th) { if (!nearT) nearT = millis(); else if (millis() - nearT > 1000) { go("gNear", act("gNear", "dash")); nearT = millis() + 4000; } } else if (millis() > nearT) nearT = 0;
}

void inputLoop() { inputCfg(); buttons(); accel(); gestures(); }
