// Kolorowa dioda NeoPixel na płytce: stan urządzenia, widoczny także bez paneli i gdy wyświetlacz śpi.
// Pomarańczowy = działa, zielony = udało się, niebieski = Wi-Fi (konfiguracja pulsuje, brak połączenia miga), żółty = czujnik, czerwony = błąd, biały = potwierdzenie.
#include "app.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
static struct { uint32_t rev = 0xFFFFFFFF; bool on = true; int bri = 30; char br = 's'; } lc;   // br: oddech – n nigdy, s gdy wyświetlacz śpi, a zawsze
static void ledCfg() { if (lc.rev == cfgRev) return; lc.rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); lc.on = x["ledOn"] | true; lc.bri = constrain((int)(x["ledBri"] | 30), 1, 100); const char* b = x["ledBr"] | "sleep"; lc.br = b[0]; }
static const uint8_t COL[6][3] = {{255,90,0},{0,255,0},{0,40,255},{255,170,0},{255,0,0},{255,255,255}};   // pomarańczowy, zielony, niebieski, żółty, czerwony, biały
static const uint8_t KOL[LED_N] = {0,0,0,1,1,1,2,2,3,4,4,4,5,5};
static float flash(uint32_t t, uint32_t T, int n) { t %= T; for (int i = 0; i < n; i++) if (t >= (uint32_t)i * 320 && t < (uint32_t)i * 320 + 160) return 1; return 0; }   // n błysków na początku każdego okresu T
static float sinB(uint32_t t, uint32_t T) { float s = sinf(PI * (t % T) / T); return s * s; }
// jasność 0–1 w chwili t od początku stanu; p = postęp aktualizacji
static float level(int s, uint32_t t, int p) {
  static float ph = 0; static uint32_t last = 0;
  switch (s) {
    case LED_BOOT: case LED_OK: return 1;
    case LED_WORK: return .08f + .5f * sinB(t, 4500);
    case LED_UPD: { uint32_t m = millis(), d = min(m - last, (uint32_t)500); last = m; ph += d / (900.0f - 7.8f * constrain(p, 0, 100)); if (ph >= 1) ph -= floorf(ph); return ph < .5f ? 1 : .12f; }   // coraz szybciej: od 0,9 s do 0,12 s
    case LED_CONN: return t % 700 < 350; case LED_DONE: return flash(t, 1300, 2);
    case LED_AP: return .15f + .85f * sinB(t, 2200);
    case LED_LOST: return t % 1000 < 500; case LED_SENS: return flash(t, 10000, 1);
    case LED_FAIL: return flash(t, 1300, 2); case LED_ERR: return flash(t, 5000, 2); case LED_RESET: return t % 200 < 100;
    default: return t < 160; } }   // białe błyski
static void show(int s, float v, float dim = 1) { float k = 255 * powf(lc.bri / 100.0f, 1.6f) * dim * v; const uint8_t* c = COL[KOL[s]]; auto q = [&](int i) { float z = c[i] / 255.0f * k * (KOL[s] == 5 ? .5f : 1); return (uint8_t)(z > .3f && z < 1 ? 1 : lroundf(z)); }; statusLed(q(0), q(1), q(2)); }
static volatile int ev = -1, tst = -1; static volatile uint32_t evAt = 0, tstAt = 0;
void ledEvent(int s) { ev = s; evAt = millis(); }           // jednorazowo: błysk biały, aktualizacja gotowa albo nieudana
void ledTest(int s) { if (s >= 0 && s < LED_N) { tst = s; tstAt = millis(); } }
void ledDone() { ledCfg(); if (lc.on) for (int i = 0; i < 4; i++) { show(LED_DONE, i % 2 ? 0 : 1); delay(160); } }   // tuż przed restartem po aktualizacji
static bool nocLed() { static int was = 0; int d = roomDark(was); was = d == 1; return nightActive() || d == 1; }
void ledLoop() {
  ledCfg(); uint32_t m = millis(); static int cur = -1; static uint32_t t0 = 0; static uint32_t okAt = 0; static bool conn = false;
  if (tst >= 0) { uint32_t t = m - tstAt; int s = tst, L = s == LED_SENS || s == LED_ERR ? 5000 : s >= LED_SAVE ? 1000 : s == LED_WORK ? 9000 : 4000; if (t < (uint32_t)L) { show(s, level(s, t, t / 40)); cur = -1; return; } tst = -1; }
  if (!lc.on) { statusLed(0, 0, 0); cur = -1; return; }
  extern bool resetting(); bool up = netState == NS_OK && WiFi.status() == WL_CONNECTED; if (up && !conn) okAt = m | 1; conn = up;
  static uint32_t hAt = 0; static bool lowMem = false; if (m - hAt > 5000) { hAt = m; lowMem = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < 30000; }
  static uint32_t nAt = 0; static bool noc = false; if (m - nAt > 1000) { nAt = m; noc = nocLed(); }
  int e = ev; if (e >= 0 && m - evAt > (e >= LED_SAVE ? 160U : 2600U)) ev = e = -1;
  int s = -1;
  if (resetting()) s = LED_RESET; else if (otaPct >= 0) s = otaPct >= 100 ? LED_DONE : LED_UPD; else if (e == LED_FAIL || e == LED_DONE) s = e;
  else if (e >= LED_SAVE && !noc) s = e;
  else if (netState == NS_AP) s = LED_AP;
  else if (lowMem || sens.vLow) s = LED_ERR;
  else if (netState == NS_OK && !up) s = LED_LOST;
  else if (sens.gone) s = LED_SENS;
  else if (!noc && netState != NS_OK) s = LED_CONN;
  else if (!noc && okAt && m - okAt < 5000) s = LED_OK;
  else if (!noc && (lc.br == 'a' || (lc.br == 's' && standbyActive()))) s = LED_WORK;
  if (s < 0) { statusLed(0, 0, 0); cur = -1; return; }
  if (s != cur) { cur = s; t0 = m; } bool al = s == LED_LOST || s == LED_SENS || s == LED_ERR; show(s, level(s, m - t0, otaPct), noc && al ? .4f : 1); }
