// Kolorowa dioda NeoPixel na płytce: stan urządzenia, widoczny także bez paneli i gdy wyświetlacz śpi.
// Zielony = działa, niebieski = Wi-Fi, żółty = ostrzeżenie, pomarańczowy = uruchamianie, magenta = aktualizacja i reset, czerwony = błąd, biały = potwierdzenie.
#include "app.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
static struct { uint32_t rev = 0xFFFFFFFF; bool on = true; int bri = 20; } lc;
static void ledCfg() { if (lc.rev == cfgRev) return; lc.rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); lc.on = x["ledOn"] | true; lc.bri = constrain((int)(x["ledBri"] | 20), 1, 100); }
static const uint8_t COL[7][3] = {{255,80,0},{0,255,0},{0,0,255},{255,255,0},{255,0,0},{255,255,255},{255,0,255}};   // pomarańczowy, zielony, niebieski, żółty, czerwony, biały, magenta
static const uint8_t KOL[LED_N] = {0,1,6,2,1,1,2,3,3,4,4,6,5,5};
static float flash(uint32_t t, uint32_t T, int n) { t %= T; return t < (uint32_t)n * 350 && t % 350 < 150; }   // n błysków po 150 ms co 200 ms na początku każdego okresu T
static float puls(uint32_t t, uint32_t T) { float s = sinf(PI * (t % T) / T); return .3f + .7f * s * s; }       // płynnie między 30 a 100 % jasności
// jasność 0–1 w chwili t od początku stanu
static float level(int s, uint32_t t) {
  switch (s) {
    case LED_BOOT: case LED_CONN: return puls(t, 2000); case LED_WORK: return flash(t, 10000, 1); case LED_UPD: return puls(t, 1000); case LED_RESET: return puls(t, 500);
    case LED_OK: return 1; case LED_AP: return flash(t, 3000, 2); case LED_LOST: return flash(t, 5000, 1); case LED_SENS: return flash(t, 10000, 2);
    case LED_FAIL: return flash(t, 5000, 3); case LED_ERR: return flash(t, 3000, 5); case LED_DONE: return flash(t, 1500, 3); case LED_SAVE: return t < 500 && flash(t, 10000, 2); default: return t < 150; } }
static void show(int s, float v, float dim = 1) { float k = 255 * powf(lc.bri / 100.0f, 1.6f) * dim * v; const uint8_t* c = COL[KOL[s]]; auto q = [&](int i) { float z = c[i] / 255.0f * k * (KOL[s] == 5 ? .5f : 1); return (uint8_t)(z > .3f && z < 1 ? 1 : lroundf(z)); }; int r = q(0), g = q(1), b = q(2); if (!KOL[s] && r) { r = max(r, 7); g = max(2, (int)lroundf(r * .31f)); } statusLed(r, g, b); }   // pomarańczowy: stała proporcja, żeby nie zmieniał odcienia przy małej jasności
static volatile int ev = -1, tst = -1; static volatile uint32_t evAt = 0, tstAt = 0;
void ledEvent(int s) { ev = s; evAt = millis(); }           // jednorazowo: błysk biały, aktualizacja gotowa albo nieudana
void ledTest(int s) { if (s >= 0 && s < LED_N) { tst = s; tstAt = millis(); } }
// podczas uruchamiania pętla główna jeszcze nie działa – miga zegar systemowy
static esp_timer_handle_t bt = nullptr;
void ledBoot(bool on) { if (!on) { if (bt) { esp_timer_stop(bt); esp_timer_delete(bt); bt = nullptr; } return; } ledCfg(); if (!lc.on) { statusLed(0, 0, 0); return; }
  esp_timer_create_args_t a = {}; a.callback = [](void*) { show(LED_BOOT, level(LED_BOOT, millis())); }; a.name = "led"; if (esp_timer_create(&a, &bt) == ESP_OK) esp_timer_start_periodic(bt, 100000); }
void ledDone() { ledCfg(); if (lc.on) for (int i = 0; i < 6; i++) { show(LED_DONE, i % 2 ? 0 : 1); delay(i % 2 ? 200 : 150); } }   // tuż przed restartem po aktualizacji
static bool nocLed() { static int was = 0; int d = roomDark(was); was = d == 1; return nightActive() || d == 1; }
void ledLoop() {
  ledCfg(); uint32_t m = millis(); static int cur = -1; static uint32_t t0 = 0; static uint32_t okAt = 0; static bool conn = false;
  if (tst >= 0) { uint32_t t = m - tstAt; int s = tst, L = s == LED_WORK || s == LED_SENS || s == LED_LOST || s == LED_FAIL ? 6000 : s >= LED_SAVE ? 900 : 5000; if (t < (uint32_t)L) { show(s, level(s, t)); cur = -1; return; } tst = -1; }
  if (!lc.on) { statusLed(0, 0, 0); cur = -1; return; }
  extern bool resetting(); bool up = netState == NS_OK && WiFi.status() == WL_CONNECTED; if (up && !conn) okAt = m | 1; conn = up;
  static uint32_t hAt = 0; static bool lowMem = false; if (m - hAt > 5000) { hAt = m; lowMem = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < 30000; }
  static uint32_t nAt = 0; static bool noc = false; if (m - nAt > 1000) { nAt = m; noc = nocLed(); }
  int e = ev; if (e >= 0 && m - evAt > (e == LED_SAVE ? 520U : e == LED_BTN ? 160U : 10500U)) ev = e = -1;
  int s = -1;
  if (resetting()) s = LED_RESET; else if (otaPct >= 0) s = otaPct >= 100 ? LED_DONE : LED_UPD; else if (e == LED_FAIL || e == LED_DONE) s = e;
  else if (e >= LED_SAVE && !noc) s = e;
  else if (netState == NS_AP) s = LED_AP;
  else if (lowMem || sens.vLow) s = LED_ERR;
  else if (netState == NS_OK && !up) s = LED_LOST;
  else if (sens.gone) s = LED_SENS;
  else if (!noc && !up && m < 4500) s = LED_BOOT;   // logo na ekranie
  else if (!noc && netState != NS_OK) s = LED_CONN;
  else if (!noc && okAt && m - okAt < 3000) s = LED_OK;
  else if (!noc) s = LED_WORK;
  if (s < 0) { statusLed(0, 0, 0); cur = -1; return; }
  if (s != cur) { cur = s; t0 = m; } show(s, level(s, m - t0)); }
