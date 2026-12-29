// Dziennik urządzenia: błędy serwerów, WiFi, czasu, restartu – pokazywany w panelu (Start → Status)
#include "app.h"
#include <HTTPClient.h>
struct LogE { uint32_t t; uint8_t lv; char src[14]; char msg[150]; uint16_t n; };   // t: czas unix (lub sekundy od startu, gdy brak czasu)
static LogE* L = nullptr; void logMem() { L = psArr<LogE>(40); } static int Ln = 0, Lh = 0; static uint32_t Lseq = 0;
#define failSrc (*failSrc_p)
static char PSVAR(char, [24][14], failSrc); static uint8_t failOn[24]; static int failN = 0;
static uint32_t nowT() { time_t t = time(nullptr); return t > 1600000000 ? (uint32_t)t : millis() / 1000; }
void devLog(uint8_t lv, const char* src, const String& msg) {
  int last = (Lh + 39) % 40;
  if (Ln && L[last].lv == lv && !strcmp(L[last].src, src) && msg == L[last].msg) { L[last].n++; L[last].t = nowT(); Lseq++; return; }
  LogE& e = L[Lh]; e.t = nowT(); e.lv = lv; strlcpy(e.src, src, sizeof e.src); strlcpy(e.msg, msg.c_str(), sizeof e.msg); e.n = 1;
  Lh = (Lh + 1) % 40; if (Ln < 40) Ln++; Lseq++;
  Serial.printf("[%s] %s\n", src, msg.c_str());
}
static uint32_t failAt[24];
static int failIdx(const char* src) { for (int i = 0; i < failN; i++) if (!strcmp(failSrc[i], src)) return i; if (failN < 24) { strlcpy(failSrc[failN], src, 14); failOn[failN] = 0; return failN++; } return -1; }
void devNetResult(const char* src, int code) {
  int i = failIdx(src); bool ok = code == 200 || code == 204 || code == 206;   // 204 = brak treści, np. w Spotify nic nie gra
  if (!ok) { String m = code < 0 ? String("Brak połączenia z serwerem (") + HTTPClient::errorToString(code) + ", wolna pamięć " + String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024) + "/" + String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + " KB)" : code == 401 || code == 403 ? "Odmowa dostępu (HTTP " + String(code) + ") – sprawdź klucz" : "Serwer odpowiedział błędem HTTP " + String(code);
    devLog(2, src, m); if (i >= 0) { if (!failOn[i]) failAt[i] = millis() | 1; failOn[i] = 1; } }
  else if (i >= 0 && failOn[i]) { failOn[i] = 0; devLog(0, src, "Działa ponownie"); }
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
  JsonArray a = d["log"].to<JsonArray>();
  for (int k = 0; k < Ln; k++) { const LogE& e = L[(Lh - 1 - k + 80) % 40]; JsonObject o = a.add<JsonObject>(); o["t"] = e.t; o["lv"] = e.lv; o["src"] = e.src; o["msg"] = e.msg; if (e.n > 1) o["n"] = e.n; }
  JsonArray f = d["failing"].to<JsonArray>(); for (int i = 0; i < failN; i++) if (failOn[i]) f.add(failSrc[i]);
  String s; serializeJson(d, s); return s;
}
void devLogClear() { for (int i = 0; i < failN; i++) failOn[i] = 0; Ln = 0; Lh = 0; Lseq++; }
