// Dziennik urządzenia: błędy serwerów, WiFi, czasu, restartu – pokazywany w panelu (Start → Status)
#include "app.h"
#include <HTTPClient.h>
#include <LittleFS.h>
#include <rom/crc.h>
struct LogE { uint32_t t; uint8_t lv; char src[14]; char msg[150]; uint16_t n; };   // t: czas unix (lub sekundy od startu, gdy brak czasu)
static const int LMAX = 200; static LogE* L = nullptr; void logMem() { L = psArr<LogE>(LMAX); } static int Ln = 0, Lh = 0; static uint32_t Lseq = 0;
static SemaphoreHandle_t lM = xSemaphoreCreateMutex(); struct LLock { LLock() { xSemaphoreTake(lM, portMAX_DELAY); } ~LLock() { xSemaphoreGive(lM); } };   // wpisy dodają też zadania w tle
static bool lNew = false, lAny = false;   // do zapisania: od razu (uwaga, błąd) albo przy cogodzinnym zapisie
#define failSrc (*failSrc_p)
static char PSVAR(char, [24][14], failSrc); static uint8_t failOn[24]; static int failN = 0;
#define failMsg (*failMsg_p)
static char PSVAR(char, [24][64], failMsg); static uint32_t okT[24], erT[24];   // ostatnie udane i nieudane pobranie – Integracje → Ogólne
static uint32_t nowT() { time_t t = time(nullptr); return t > 1600000000 ? (uint32_t)t : millis() / 1000; }
void devLog(uint8_t lv, const char* src, const String& msg) {
  { LLock k; if (!L) return; int last = (Lh + LMAX - 1) % LMAX; lAny = true;
    if (Ln && L[last].lv == lv && !strcmp(L[last].src, src) && msg == L[last].msg) { L[last].n++; L[last].t = nowT(); Lseq++; return; }
    LogE& e = L[Lh]; e.t = nowT(); e.lv = lv; strlcpy(e.src, src, sizeof e.src); strlcpy(e.msg, msg.c_str(), sizeof e.msg); e.n = 1;
    Lh = (Lh + 1) % LMAX; if (Ln < LMAX) Ln++; Lseq++; if (lv) lNew = true; }
  Serial.printf("[%s] %s\n", src, msg.c_str());
}
// ---------- plik /log.bin: ostatnie wpisy przetrwają restart i aktualizację. Bez haseł i kluczy – dziennik ich nie zna ----------
static const uint32_t LMAGIC = 0x44444C31;
void logSave() {   // tylko z pętli głównej i przed restartem
  if (noSave || !L || !lAny) return; size_t cap = 16 + LMAX * 180, n = 6; uint8_t* b = (uint8_t*)ps_malloc(cap); if (!b) return;
  { LLock k; memcpy(b, &LMAGIC, 4); uint16_t c = Ln; memcpy(b + 4, &c, 2);
    for (int q = Ln - 1; q >= 0; q--) { const LogE& e = L[(Lh - 1 - q + 2 * LMAX) % LMAX]; uint8_t a = strlen(e.src), m = strlen(e.msg); memcpy(b + n, &e.t, 4); b[n + 4] = e.lv; memcpy(b + n + 5, &e.n, 2); b[n + 7] = a; b[n + 8] = m; memcpy(b + n + 9, e.src, a); memcpy(b + n + 9 + a, e.msg, m); n += 9 + a + m; }
    lNew = lAny = false; }
  uint32_t c = crc32_le(0, b, n); memcpy(b + n, &c, 4); n += 4; File f = LittleFS.open("/log.tmp", "w"); size_t w = f ? f.write(b, n) : 0; if (f) f.close(); free(b); if (w == n) { LittleFS.remove("/log.bin"); LittleFS.rename("/log.tmp", "/log.bin"); } else LittleFS.remove("/log.tmp"); }
static void logLoad() {   // wpisy sprzed restartu wchodzą przed tymi, które już są od startu
  File f = LittleFS.open("/log.bin", "r"); if (!f) return; size_t z = f.size(); uint8_t* b = z > 10 && z < 60000 ? (uint8_t*)ps_malloc(z) : nullptr; bool ok = b && f.read(b, z) == z; f.close(); uint32_t c = 0; if (ok) { memcpy(&c, b + z - 4, 4); ok = !memcmp(b, &LMAGIC, 4) && c == crc32_le(0, b, z - 4); }
  if (ok) { LLock k; LogE* o = psArr<LogE>(LMAX); int on = 0; uint16_t cnt = 0; memcpy(&cnt, b + 4, 2); int skip = max(0, (int)cnt + Ln - LMAX); size_t n = 6; for (int q = 0; q < cnt && n + 9 <= z - 4; q++) { uint8_t a = b[n + 7], m = b[n + 8]; if (n + 9 + a + m > z - 4 || a > 13 || m > 149) break; if (q >= skip && on < LMAX) { LogE& e = o[on++]; memcpy(&e.t, b + n, 4); e.lv = b[n + 4]; memcpy(&e.n, b + n + 5, 2); memcpy(e.src, b + n + 9, a); e.src[a] = 0; memcpy(e.msg, b + n + 9 + a, m); e.msg[m] = 0; } n += 9 + a + m; }
    for (int q = Ln - 1; q >= 0 && on < LMAX; q--) o[on++] = L[(Lh - 1 - q + 2 * LMAX) % LMAX]; memcpy(L, o, sizeof(LogE) * on); free(o); Ln = on; Lh = on % LMAX; Lseq++; }
  free(b); }
void logLoop() {   // błędy zapisuje od razu (najwyżej raz na minutę), resztę raz na godzinę
  static bool rd = false, tm_ = false; static uint32_t at = 0; if (!L) return; if (!rd) { rd = true; logLoad(); lAny = true; return; }
  if (!tm_ && time(nullptr) > 1600000000) { tm_ = true; LLock k; uint32_t b0 = (uint32_t)time(nullptr) - millis() / 1000; for (int q = 0; q < Ln; q++) if (L[q].t < 1600000000UL) L[q].t += b0; }   // wpisy sprzed ustawienia zegara dostają prawdziwą godzinę
  uint32_t m = millis(); if (tm_ && ((lNew && m - at > 60000UL) || (lAny && m - at > 3600000UL))) { at = m; logSave(); } }
static uint32_t failAt[24]; static bool failSk[24];
static int failIdx(const char* src) { for (int i = 0; i < failN; i++) if (!strcmp(failSrc[i], src)) return i; if (failN < 24) { strlcpy(failSrc[failN], src, 14); failOn[failN] = 0; return failN++; } return -1; }
void devNetResult(const char* src, int code) {
  int i = failIdx(src); bool ok = code == 200 || code == 204 || code == 206;   // 204 = brak treści, np. w Spotify nic nie gra
  // jedno potknięcie serwera, z którego dane przychodzą co chwilę, nie jest błędem – zapis dopiero, gdy nie uda się też drugi raz
  if (i >= 0) { if (ok) failSk[i] = false; else if ((code < 0 || code >= 500) && !failOn[i] && !failSk[i] && okT[i] && nowT() - okT[i] < 300) { failSk[i] = true; return; } }
  if (!ok) { String sh = code < 0 ? String("Brak połączenia z serwerem") : code == 401 || code == 403 ? "Odmowa dostępu (HTTP " + String(code) + ")" : code == 429 ? String("Za dużo zapytań (HTTP 429)") : "Serwer odpowiedział błędem HTTP " + String(code), m = code < 0 ? sh + " (" + HTTPClient::errorToString(code) + ", wolna pamięć " + String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024) + "/" + String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + " KB)" : code == 401 || code == 403 ? sh + " – sprawdź klucz" : sh;
    devLog(2, src, m); if (i >= 0) { if (!failOn[i]) failAt[i] = millis() | 1; failOn[i] = 1; erT[i] = nowT(); strlcpy(failMsg[i], sh.c_str(), 64); } }
  else if (i >= 0) { okT[i] = nowT(); if (failOn[i]) { failOn[i] = 0; devLog(0, src, "Działa ponownie"); } }
}
int hGET(HTTPClient& h, const char* src) { h.useHTTP10(true); int c = h.GET(); devNetResult(src, c); return c; }
// odpowiedź JSON: najpierw całość do PSRAM, potem analiza. Czytanie wprost z sieci urywało się przy wolnych serwerach (IncompleteInput)
DeserializationError hJson(HTTPClient& h, JsonDocument& d, JsonDocument* f) {
  WiFiClient* s = h.getStreamPtr(); int len = h.getSize(); size_t cap = len > 0 ? len + 1 : 16384, n = 0; if (cap > 1500000) return DeserializationError::NoMemory; char* b = (char*)ps_malloc(cap); if (!b || !s) { free(b); return DeserializationError::NoMemory; } uint32_t t0 = millis();
  while (len < 0 || (int)n < len) { int a = s->available(); if (a > 0) { if (n + a + 1 > cap) { size_t c2 = max(cap * 2, n + a + 1); char* q = c2 > 1500000 ? nullptr : (char*)ps_realloc(b, c2); if (!q) { free(b); return DeserializationError::NoMemory; } b = q; cap = c2; } int r = s->read((uint8_t*)b + n, a); if (r > 0) { n += r; t0 = millis(); } }
    else { if (!s->connected() && !s->available()) break; if (millis() - t0 > 8000) break; delay(2); } }
  DeserializationError e = f ? deserializeJson(d, (const char*)b, n, DeserializationOption::Filter(*f)) : deserializeJson(d, (const char*)b, n); free(b); return e; }
int devState(const char* src) { for (int i = 0; i < failN; i++) if (!strcmp(failSrc[i], src)) return failOn[i] ? 0 : 1; return -1; }   // -1 jeszcze nie łączono, 0 błąd, 1 działa
const char* devBad(uint32_t ms) { for (int i = 0; i < failN; i++) if (failOn[i] && failAt[i] && millis() - failAt[i] > ms) return failSrc[i]; return nullptr; }   // źródło, które nie odpowiada dłużej niż ms
int devErrCount() { int n = 0; for (int i = 0; i < failN; i++) n += failOn[i]; return n; }
String devLogJson() {
  JsonDocument d; d["seq"] = Lseq; d["now"] = nowT(); d["synced"] = time(nullptr) > 1600000000; d["err"] = devErrCount();
  { LLock lk; JsonArray a = d["log"].to<JsonArray>();
  for (int k = 0; k < Ln; k++) { const LogE& e = L[(Lh - 1 - k + 2 * LMAX) % LMAX]; JsonObject o = a.add<JsonObject>(); o["t"] = e.t; o["lv"] = e.lv; o["src"] = e.src; o["msg"] = e.msg; if (e.n > 1) o["n"] = e.n; } }
  JsonArray q = d["src"].to<JsonArray>(); uint32_t nw = nowT(); auto ago = [&](uint32_t t) { return t < 1600000000UL ? (long)(millis() / 1000 - min((uint32_t)(millis() / 1000), t)) : (long)(nw - t); };   // stan źródeł danych
  for (int i = 0; i < failN; i++) { JsonObject o = q.add<JsonObject>(); o["n"] = failSrc[i]; o["ok"] = !failOn[i]; if (okT[i]) o["ago"] = ago(okT[i]); if (failOn[i]) { o["e"] = failMsg[i]; o["ea"] = ago(erT[i]); } }
  JsonArray f = d["failing"].to<JsonArray>(); for (int i = 0; i < failN; i++) if (failOn[i]) f.add(failSrc[i]);
  String s; serializeJson(d, s); return s;
}
void devLogClear() { LLock k; for (int i = 0; i < failN; i++) failOn[i] = 0; Ln = 0; Lh = 0; Lseq++; lNew = lAny = true; }
#ifdef BK_TEST
void logTest() {   // emulator płytki: zapis, „restart”, wczytanie
  for (int i = 0; i < 230; i++) devLog(i % 3, i % 2 ? "UniFi" : "Finanse", "Wpis żółty " + String(i)); logSave(); int n0 = Ln; LogE last = L[(Lh + LMAX - 1) % LMAX]; File f = LittleFS.open("/log.bin", "r"); int z = f.size(); f.close();
  Ln = Lh = 0; devLog(0, "System", "Start: test"); devLog(1, "WiFi", "drugi"); logLoad(); LogE& a = L[(Lh + LMAX - 3) % LMAX]; LogE& o = L[(Lh + LMAX - Ln) % LMAX];
  Serial.printf("DZIENNIK: przed %d, po %d (ma byc 200), plik %d B, ostatni sprzed restartu zgodny: %d, najstarszy: %s, nowe na koncu: %d\n", n0, Ln, z, !strcmp(a.msg, last.msg) && a.t == last.t, o.msg, !strcmp(L[(Lh + LMAX - 1) % LMAX].msg, "drugi"));
  f = LittleFS.open("/log.bin", "r+"); f.seek(50); f.write('X'); f.close(); Ln = Lh = 0; logLoad(); Serial.printf("DZIENNIK: uszkodzony plik odrzucony: %d\n", Ln == 0); devLogClear();
  struct { const char* s; int m, r; } H[] = {{"05:00-07:00+19:00-20:00", 300, 1}, {"05:00-07:00+19:00-20:00", 420, 0}, {"05:00-07:00+19:00-20:00", 1150, 1}, {"05:00-07:00+19:00-20:00", 1200, 0}, {"22:00-06:00", 100, 2}, {"22:00-06:00", 1330, 1}, {"22:00-06:00", 700, 0}, {"08:00-08:00", 5, 1}, {"10:00-11:00,c_ana=05:00-06:00", 310, 0}, {"10:00-11:00+12:00-13:00,x", 750, 1}}; int bad = 0; for (auto& h : H) if (hrIn(h.s, h.m) != h.r) { bad++; Serial.printf("GODZINY ZLE: %s %d\n", h.s, h.m); } Serial.printf("GODZINY: bledow %d\n", bad); }
#endif
