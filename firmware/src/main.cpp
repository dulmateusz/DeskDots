// DeskDots – Adafruit Matrix Portal S3 + 1..3 panele HUB75 64x64 P2.5
#include <Preferences.h>
#include "app.h"
#include <mbedtls/platform.h>
SET_LOOP_TASK_STACK_SIZE(12 * 1024);   // domyślne 8 KB zostawiało niecałe 3 KB zapasu
// bufory TLS (2 × 16 KB na połączenie) w PSRAM – w pamięci wewnętrznej brakowało na nie miejsca obok obrazu i WiFi
static void* tlsCalloc(size_t n, size_t s) { void* p = n * s >= 512 ? heap_caps_calloc(n, s, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) : nullptr; return p ? p : heap_caps_calloc(n, s, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }
void webLoop();


// tryb nocny: "time" = godziny od–do, "auto" = od zachodu do wschodu słońca (z pogody), "light" = ciemno w pokoju (czujnik światła)
extern volatile float luxSim; extern volatile uint32_t luxSimAt; bool luxTest() { return luxSim >= 0 && millis() - luxSimAt < 15000UL; }
static bool rlSrc() { static uint32_t rev = 0xFFFFFFFF; static bool v = false; if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); v = !strcmp(x["lightSrc"] | "", "ld"); } return v; }   // źródło światła: radar zamiast TSL2591
bool nightActive() {
  if (!cfg.night) return false;
  if (luxTest() || (cfg.autoBri && (rlSrc() ? sens.rl >= 0 : !isnan(sens.lux)))) return false;                 // jasność z czujnika światła sama przyciemnia w nocy
  struct tm t; bool tOk = ts.synced && nowTm(&t);
  static uint32_t rev = 0xFFFFFFFF; static String mode = "auto";
  if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); mode = x["nightMode"] | "auto"; }
  auto byHours = [&]() { if (!tOk) return false; int h = t.tm_hour; return cfg.nightFrom > cfg.nightTo ? (h >= cfg.nightFrom || h < cfg.nightTo) : (h >= cfg.nightFrom && h < cfg.nightTo); };
  if (mode == "light" && roomDark(0) >= 0) {                         // 30 s zwłoki, żeby przejście ręką nie przełączało
    static bool st = false; static uint32_t since = 0; bool want = roomDark(st) == 1;
    if (want != st) { if (!since) since = millis(); if (millis() - since > 30000) { st = want; since = 0; } } else since = 0;
    return st; }
  if (mode == "auto" && tOk && WX[0].ok && WX[0].sunrise.length() >= 5 && WX[0].sunset.length() >= 5) {
    int m = t.tm_hour * 60 + t.tm_min, r = WX[0].sunrise.substring(0, 2).toInt() * 60 + WX[0].sunrise.substring(3, 5).toInt(), z = WX[0].sunset.substring(0, 2).toInt() * 60 + WX[0].sunset.substring(3, 5).toInt();
    return m < r || m >= z; }
  return byHours();                                                   // "time" albo brak danych (pogody / czujnika)
}

volatile float luxSim = -1; volatile uint32_t luxSimAt = 0;   // „Sprawdź działanie” w panelu: udawane światło, wygasa po 15 s
const char* volatile briWhy = "man";   // skąd bierze się bieżąca jasność (panel pokazuje powód)
volatile int briOut = -1; volatile int briLive = -1; uint32_t briLiveAt = 0;
static void applyBrightness() {
  static int last = -1; int b = cfg.bri; struct tm t;
  bool sim = luxTest(); float lux = sim ? (float)luxSim : sens.lux; if (sim) briLive = -1;
  bool rs = rlSrc(); if (sim || (cfg.autoBri && (rs ? sens.rl >= 0 : !isnan(sens.lux)))) {   // skala logarytmiczna (tak widzi oko): do abLo (5 lx) → „Najciemniej”, od abLx (500 lx) → „Najjaśniej”, płynnie i bez migania
    static uint32_t rev = 0xFFFFFFFF; static int mn = 3, mx = 100; static float full = 500, lo = 5; static int rLo = 5, rHi = 150; static float lf = -1, bs = -1;
    if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); mn = constrain((int)(x["abMin"] | 3), 1, 100); mx = constrain((int)(x["abMax"] | 100), mn, 100); lo = constrain((int)(x["abLo"] | 5), 0, 5000); full = max(lo * 1.3f + 5, (float)constrain((int)(x["abLx"] | 500), 5, 50000)); rLo = constrain((int)(x["rlLo"] | 5), 0, 250); rHi = constrain((int)(x["rlHi"] | 150), rLo + 5, 255); }
    float rv = sim ? lux : (float)sens.rl;
    float lk = rs ? constrain((rv - rLo) / (rHi - rLo), 0.0f, 1.0f) : constrain((log10f(max(0.0f, lux) + 1) - log10f(lo + 1)) / (log10f(full + 1) - log10f(lo + 1)), 0.0f, 1.0f);
    lf = lf < 0 ? lk : lf + (lk - lf) * (fabsf(lk - lf) > 0.06f ? 0.18f : 0.04f);                       // duża zmiana (lampa) – ok. pół sekundy, małe wahania – spokojnie
    float k = lf, tb = mn + (mx - mn) * k;
    if (bs < 0 || fabsf(tb - bs) >= 2 || (int)tb == mn || (int)tb == mx) bs = tb;                     // histereza 2 %
    b = (int)lroundf(bs); briWhy = sim ? "test" : "auto"; } else briWhy = "man";
  if (testOn()) { if (last != testBri) { last = testBri; displaySetBrightness(testBri); } briWhy = "pat"; briOut = last; return; }
  if (briLive >= 0) { if (millis() - briLiveAt > 120000UL) briLive = -1; else { if (briLive != last) { last = briLive; displaySetBrightness(briLive); } briWhy = "live"; briOut = last; return; } }   // suwak w panelu – od razu, także w nocy
  if (nightActive()) { b = cfg.nightBri; briWhy = "night"; }
  if (previewId.startsWith("z_") && millis() < previewUntil) b = previewId == "z_off" ? 0 : standbyBri();
  else if (standbyActive()) { b = standbyDark() ? 0 : standbyBri(); briWhy = sleepNow ? "slp" : "stby"; }   // czuwanie: wygaszony albo ekran czuwania z własną jasnością
  if (forceDim && !sim) { b = forceDim == 1 ? 0 : cfg.nightBri; briWhy = forceDim == 1 ? "off" : "night"; }   // z przycisku / gestu
  if (b != last) { last = b; displaySetBrightness(b); }
  briOut = b;
}
void setup() {
  Serial.begin(115200); 
#ifndef BK_TEST
  Serial.setTxTimeoutMs(0);
#endif
#ifdef BK_TEST
  Serial.println("T0"); memBegin(); Serial.println("T1"); loadSettings(); { extern void bkTest(); bkTest(); }
#endif
  wdtRelax(); String crumb = crumbText();
  mbedtls_platform_set_calloc_free(tlsCalloc, heap_caps_free); memBegin(); netWorker();
  statusLed(30, 11, 0); Serial.printf("\n[DeskDots] %s, reset %d\n", FW_VERSION, (int)esp_reset_reason()); memLog("start");
  loadSettings(); ledBoot(true); trashLoad();
  displayBegin(); memLog("po wyswietlaczu"); { extern void offMode(); offMode(); }   // „Wyłącz” z panelu
  parseLocs();
  sensorsBegin(); memLog("po czujnikach");
  { esp_reset_reason_t r = esp_reset_reason(); const char* rs = r == ESP_RST_POWERON ? "włączenie zasilania" : r == ESP_RST_SW ? "restart z panelu / po aktualizacji" : r == ESP_RST_PANIC ? "błąd programu (crash)" : r == ESP_RST_BROWNOUT ? "za niskie napięcie zasilania" : r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT ? "zawieszenie (watchdog)" : "inny powód";
    devLog(r == ESP_RST_PANIC || r == ESP_RST_BROWNOUT || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT ? 2 : 0, "System", String("Start: ") + rs + (crumb.length() && r != ESP_RST_SW && r != ESP_RST_POWERON ? " " + crumb : String(""))); }
  {   // historia startów w pamięci stałej: „P.S.X” – litera = powód, kropka = działało co najmniej minutę; bez kropki = start szybko się powtórzył
    Preferences p; p.begin("boots", false); String b = p.getString("b", ""); esp_reset_reason_t r = esp_reset_reason(); int q = 0; for (int i = b.length() - 1; i >= 0 && b[i] != '.'; i--) q++;
    if (q && b.length()) devLog(q > 1 ? 2 : 1, "System", String("Poprzedni start trwał krócej niż minutę (") + q + (q == 1 ? " raz" : " razy") + " z rzędu, powody: " + b.substring(b.length() - q) + "; W zasilanie, R restart, B błąd, N za niskie napięcie, Z zawieszenie)");
    b += r == ESP_RST_POWERON ? 'W' : r == ESP_RST_SW ? 'R' : r == ESP_RST_PANIC ? 'B' : r == ESP_RST_BROWNOUT ? 'N' : r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT ? 'Z' : 'I'; if (b.length() > 24) b = b.substring(b.length() - 24); p.putString("b", b); p.end(); }
  netBegin(); memLog("po WiFi");
  webBegin(); memLog("po panelu WWW");
  inputBegin();
  ledBoot(false); memLog("gotowe");
}
// płynność: klatki na sekundę i najdłuższa przerwa pętli (z ostatnich ok. 10 s) – pokazywane w panelu
#ifdef DEV_MODE
uint32_t pfSum[PF_N], pfMax[PF_N]; String pfText;
#endif
volatile uint8_t fpsNow = 0; volatile uint16_t lagMax = 0;
static void perf(bool frame) { static uint32_t t0 = 0, last = 0; static uint16_t n = 0, a = 0, b = 0; static uint8_t k = 0; uint32_t m = millis(); if (last) a = max((uint32_t)a, min(m - last, 60000UL)); last = m; if (frame) n++;
  if (m - t0 >= 2000) { fpsNow = min(255UL, n * 1000UL / (m - t0));
#ifdef DEV_MODE
    { static const char* N[PF_N] = {"net","data","sens","uni","bg","draw","nt","list","flush"}; String o; for (int i = 0; i < PF_N; i++) { o += String(i ? " " : "") + N[i] + ":" + String(pfSum[i] / 1000.0f / max(1, (int)n), 1) + "/" + String(pfMax[i] / 1000); pfSum[i] = pfMax[i] = 0; } pfText = o; }
#endif
    n = 0; t0 = m; lagMax = max(a, b); if (++k >= 5) { k = 0; b = a; a = 0; } } }
SemaphoreHandle_t bigLock = nullptr;   // panel WWW działa na innym zadaniu – bez blokady mógł zmienić tekst ustawień w chwili, gdy ekran go czytał
void loop() {
  if (bigLock) xSemaphoreTakeRecursive(bigLock, portMAX_DELAY);
  static uint32_t lastFrame = 0;
  { PfT pf(PF_NET); netLoop(); webLoop(); inputLoop(); ledLoop(); } if (!introOn) { static uint32_t nw = 0; dayLoop();
    static uint32_t dl = 0; if (millis() - dl >= 80 && (!netBusy() || millis() - nw > 20000UL)) { dl = millis(); PfT pf(PF_DATA); nw = millis(); dataLoop(); commuteLoop(); sportLoop(); socialLoop(); extrasLoop(); mediaLoop(); }   // nie pobieraj równocześnie z kolejką w tle (najwyżej 20 s czekania)
    { PfT pf(PF_SENS); sensorsLoop(); } static uint32_t bg = 0; if (millis() - bg >= 80) { bg = millis(); { PfT pf(PF_UNI); trashLoop(); uniLoop(); alertsLoop(); calLoop(); } PfT pf(PF_BG); histLoop(); spotLoop(); pingLoop(); newsLoop(); } }   // rzeczy liczone w sekundach nie muszą być sprawdzane przy każdej klatce
  { static bool ok1 = false; if (!ok1 && millis() > 60000) { ok1 = true; Preferences p; p.begin("boots", false); p.putString("b", p.getString("b", "") + "."); p.end(); } }
  bool fr = millis() - lastFrame >= 40; if (fr) { lastFrame = millis() - lastFrame < 80 ? lastFrame + 40 : millis();   // stały rytm: spóźniona klatka nie opóźnia następnych
    previewTick(); { PfT pf(PF_DRAW); applyBrightness(); screensLoop(); } { PfT pf(PF_FLUSH); displayFlush(); } crumbFrame(); } perf(fr);
  if (bigLock) xSemaphoreGiveRecursive(bigLock);
  delay(1);
}
