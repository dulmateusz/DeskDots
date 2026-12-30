// DeskDots – historia czujników: temperatura, wilgotność, CO₂, światło, obecność (% czasu), pobór prądu (INA260)
// Poziomy (jak w stacjach pogodowych): dzień co N min (1–30, z panelu), tydzień co 15 min, rok co 1 h, 5 lat dziennie min/śr./maks.
// Każdy poziom to bufor kołowy w PSRAM – rozmiar stały, pamięć nigdy się nie zapełnia. Co godzinę zapis do pliku /hist.bin (LittleFS),
// odczyt przy starcie. Wartości jako int16: CO₂ ppm, temp. ×10, wilg. ×10, światło lx.
#include "app.h"
#include <LittleFS.h>

static const int16_t MISS = INT16_MIN; static const int NM = 6;   // 0 CO₂, 1 temp., 2 wilg., 3 światło, 4 obecność [% ×10], 5 pobór [W ×10]
struct Tier { int16_t* v = nullptr; uint16_t cap = 0, n = 0, head = 0; uint32_t step = 0, last = 0; uint8_t ch = 1;
  double sum[NM]; int32_t cnt[NM]; float mn[NM], mx[NM]; uint32_t slot = 0; };   // rozmiar musi iść za NM: 5 zamiast 6 nadpisywało „slot” i psuło całą historię (do 26.002912.0952)
static Tier TR[5];                       // 0 dzień, 1 tydzień, 2 rok, 3 lata (dziennie: min, śr., maks.)
static bool fsOk = false, ready = false; static uint8_t every = 5; static uint32_t savedAt = 0; static bool dirty = false;

static int16_t enc(int m, float v) { if (isnan(v)) return MISS; float s = m == 1 || m == 2 || m == 4 || m == 5 ? v * 10 : v; return (int16_t)constrain(lroundf(s), -32000L, 32000L); }

static float metric(int m) { switch (m) { case 0: return sens.co2 > 0 ? (float)sens.co2 : NAN; case 1: return sens.t; case 2: return sens.h; case 3: return sens.lux; case 4: return sens.mot ? (sens.present ? 100.0f : 0.0f) : NAN; default: return sens.ina ? sens.pw : NAN; } }
static int16_t* cell(Tier& t, int idx, int m, int c = 0) { return &t.v[((size_t)idx * NM + m) * t.ch + c]; }
static void resetAcc(Tier& t) { for (int m = 0; m < NM; m++) { t.sum[m] = 0; t.cnt[m] = 0; t.mn[m] = INFINITY; t.mx[m] = -INFINITY; } }
static void clearTier(Tier& t) { t.n = 0; t.head = 0; t.last = 0; t.slot = 0; resetAcc(t); }
static void push(Tier& t, uint32_t slot) {                // zamyka slot: zapis średniej (albo min/śr./maks.), luki = brak danych
  if (t.n && t.last > slot + 86400 / t.step + 2) clearTier(t);   // zapis z przyszłości
  if (t.n && slot <= t.last) return;
  uint32_t gap = t.n ? slot - t.last : 1; if (gap > t.cap) { t.n = 0; t.head = 0; gap = 1; }
  for (uint32_t k = 1; k < gap; k++) { for (int m = 0; m < NM; m++) for (int c = 0; c < t.ch; c++) *cell(t, t.head, m, c) = MISS; t.head = (t.head + 1) % t.cap; if (t.n < t.cap) t.n++; }
  for (int m = 0; m < NM; m++) { bool has = t.cnt[m] > 0;
    if (t.ch == 1) *cell(t, t.head, m) = has ? enc(m, t.sum[m] / t.cnt[m]) : MISS;
    else { *cell(t, t.head, m, 0) = has ? enc(m, t.mn[m]) : MISS; *cell(t, t.head, m, 1) = has ? enc(m, t.sum[m] / t.cnt[m]) : MISS; *cell(t, t.head, m, 2) = has ? enc(m, t.mx[m]) : MISS; } }
  t.head = (t.head + 1) % t.cap; if (t.n < t.cap) t.n++; t.last = slot; dirty = true;
}
static uint8_t cfgEvery() { JsonDocument x; deserializeJson(x, cfg.extra); return constrain((int)(x["histEvery"] | 5), 1, 30); }

// ---------- plik ----------
static const uint32_t MAGIC = 0x44444833;   // "DDH3" (6 pomiarów)
void histSave() {   // także przed każdym restartem
  if (noSave) return; daySave(); logSave(); presSave();
  if (!fsOk || !ready) return; File f = LittleFS.open("/hist.tmp", "w"); if (!f) return; f.write((uint8_t*)&MAGIC, 4); f.write(&every, 1);
  for (int q = 0; q < 5; q++) { Tier& t = TR[q]; f.write((uint8_t*)&t.n, 2); f.write((uint8_t*)&t.head, 2); f.write((uint8_t*)&t.last, 4); f.write((uint8_t*)t.v, (size_t)t.cap * NM * t.ch * 2); }
  f.close(); LittleFS.remove("/hist.bin"); LittleFS.rename("/hist.tmp", "/hist.bin"); savedAt = millis(); dirty = false;
}
static void histLoad() {
  File f = LittleFS.open("/hist.bin", "r"); if (!f) return; uint32_t mg = 0; uint8_t ev = 0; f.read((uint8_t*)&mg, 4); f.read(&ev, 1);
  if (mg != MAGIC) { f.close(); return; }
  for (int i = 0; i < 5; i++) { Tier& t = TR[i]; size_t sz = (size_t)t.cap * NM * t.ch * 2; uint16_t n = 0, h = 0; uint32_t l = 0; if (!f.available()) break; f.read((uint8_t*)&n, 2); f.read((uint8_t*)&h, 2); f.read((uint8_t*)&l, 4);
    if (i == 0 && ev != every) { f.seek(f.position() + sz); continue; }       // zmieniony interwał – dzień od nowa
    if (n > t.cap || h >= t.cap || f.read((uint8_t*)t.v, sz) != sz) { clearTier(t); continue; } if (n && (l < 1700000000UL / t.step || l > 4000000000UL / t.step)) { clearTier(t); for (size_t k = 0; k < sz / 2; k++) t.v[k] = MISS; continue; } t.n = n; t.head = h; t.last = l; }   // zły czas w pliku = plik uszkodzony
  f.close();
}
static bool alloc() {
  every = cfgEvery(); const uint16_t caps[5] = {1440, 672, 8760, 1830, 180}; const uint32_t steps[5] = {(uint32_t)every * 60, 900, 3600, 86400, 20};   // 4 = ostatnia godzina co 20 s
  for (int i = 0; i < 5; i++) { Tier& t = TR[i]; t.cap = caps[i]; t.step = steps[i]; t.ch = i == 3 ? 3 : 1; size_t sz = (size_t)t.cap * NM * t.ch * 2;
    t.v = (int16_t*)ps_malloc(sz); if (!t.v) t.v = (int16_t*)malloc(sz); if (!t.v) return false; for (size_t k = 0; k < sz / 2; k++) t.v[k] = MISS; clearTier(t); }
  return true;
}
void histClear() { for (auto& t : TR) { clearTier(t); if (t.v) for (size_t k = 0; k < (size_t)t.cap * NM * t.ch; k++) t.v[k] = MISS; } if (fsOk) { LittleFS.remove("/hist.bin"); presClear(); } dirty = false; }

void histFormat() { fsOk = false; LittleFS.end(); LittleFS.format(); }
void histLoop() {
  if (!ready) { if (!alloc()) return; fsOk = LittleFS.begin(true); if (fsOk) histLoad(); ready = true; }
  if (fsOk) { logLoop(); presLoop(); }
  static uint32_t lastS = 0, rev = 0xFFFFFFFF; if (millis() - lastS < (rev == 0xFFFFFFFF ? 3000UL : 10000UL)) return; lastS = millis();
  if (rev != cfgRev) { rev = cfgRev; uint8_t e = cfgEvery(); if (e != every) { every = e; TR[0].step = (uint32_t)e * 60; clearTier(TR[0]); } }
  if (!ts.synced) return; uint32_t now = time(nullptr);
  for (auto& t : TR) { uint32_t s = now / t.step; if (!t.slot) t.slot = s; if (s != t.slot) { push(t, t.slot); resetAcc(t); t.slot = s; } }
  for (int m = 0; m < NM; m++) { float v = metric(m); if (isnan(v)) continue; for (auto& t : TR) { t.sum[m] += v; t.cnt[m]++; t.mn[m] = min(t.mn[m], v); t.mx[m] = max(t.mx[m], v); } }
  if (dirty && millis() - savedAt > 3600000UL) histSave();   // raz na godzinę
}

// ---------- odpowiedzi dla panelu ----------
static int tierFor(int hours) { return hours <= 1 ? 4 : hours <= 24 ? 0 : hours <= 168 ? 1 : hours <= 744 ? 2 : 3; }
static int pointsFor(int ti, int hours) { const Tier& t = TR[ti]; if (!t.step || !t.cap) return 1; int want = ti == 3 ? 365 : (int)((uint32_t)hours * 3600 / t.step); return constrain(want, 1, (int)t.cap); }
// i = 0 najstarszy … N-1 najnowszy; zwraca indeks w buforze albo -1 (brak)
static int at(const Tier& t, int N, int i) { int back = N - 1 - i; if (back >= t.n) return -1; return (t.head + t.cap - 1 - back) % t.cap; }
static int nowGap(const Tier& t) { return t.n && ts.synced ? max(0, (int)((uint32_t)time(nullptr) / t.step - t.last) - 1) : 0; }   // przerwa od ostatniego zapisu
// widok „Godzina”: brakujące miejsca (np. po restarcie) uzupełnia historia dobowa, wygładzona między jej punktami
static int16_t fromDay(uint32_t when, int m) { const Tier& d = TR[0]; if (!d.n) return MISS; auto g = [&](int64_t sl) { int64_t b = (int64_t)d.last - sl; return b < 0 || b >= d.n ? MISS : *cell(TR[0], (d.head + d.cap - 1 - (int)b) % d.cap, m); };
  int64_t c = (int64_t)when - d.step / 2; int64_t s0 = c / d.step; float f = (c - s0 * d.step) / (float)d.step; int16_t a = g(s0), b = g(s0 + 1); if (a != MISS && b != MISS) return (int16_t)lroundf(a + (b - a) * f); return g(when / d.step); }
static uint32_t lastSlot(const Tier& t) { return t.n ? t.last : (ts.synced ? (uint32_t)time(nullptr) / t.step : 0); }
static void num(String& o, int m, int16_t v) { if (v == MISS) { o += "null"; return; } if (m == 1 || m == 2 || m == 4 || m == 5) o += String(v / 10.0f, 1); else o += String((int)v); }
String histJson(const String& metricId, int hours) {
  if (!ready) return "{\"step\":60,\"every\":5,\"t0\":0,\"v\":[]}";   // pierwsze sekundy po starcie: krok = 0, a dzielenie przez zero restartowało urządzenie
  int m = metricId == "co2" ? 0 : metricId == "t" ? 1 : metricId == "h" ? 2 : metricId == "mot" ? 4 : metricId == "pw" ? 5 : 3, ti = tierFor(hours); Tier& t = TR[ti]; int N = pointsFor(ti, hours);
  int gp = nowGap(t); uint32_t ls = lastSlot(t) + gp; String o; o.reserve(N * 7 * (t.ch == 3 ? 3 : 1) + 80);
  o = "{\"step\":" + String(t.step) + ",\"every\":" + String(every) + ",\"t0\":" + String((long)((int64_t)(ls - (N - 1)) * t.step)) + ",\"v\":[";
  for (int i = 0; i < N; i++) { if (i) o += ','; int k = i + gp < N ? at(t, N, i + gp) : -1; int16_t vv = k < 0 ? MISS : *cell(t, k, m, t.ch == 3 ? 1 : 0); if (ti == 4 && vv == MISS) vv = fromDay((ls - (N - 1 - i)) * t.step, m); if (i == N - 1 && ti != 3 && vv == MISS && t.cnt[m]) vv = enc(m, t.sum[m] / t.cnt[m]); num(o, m, vv); }
  o += "]";
  if (t.ch == 3) for (int c : {0, 2}) { o += c ? ",\"hi\":[" : ",\"lo\":["; for (int i = 0; i < N; i++) { if (i) o += ','; int k = i + gp < N ? at(t, N, i + gp) : -1; num(o, m, k < 0 ? MISS : *cell(t, k, m, c)); } o += "]"; }
  return o + "}";
}
// dane do wykresów na wyświetlaczu: m = 0 CO₂, 1 temperatura; ostatnie „hours” godzin w n słupkach (średnie, NAN = brak)
int histPoints(int hours) { return ready ? pointsFor(tierFor(hours), hours) : 1; }
int histSpan(int m) {   // ile godzin danych jest naprawdę: 1, 3, 6, 12 albo 24
  if (!ready) return 1; Tier& t = TR[0]; int N = pointsFor(0, 24), g = nowGap(t);
  for (int i = 0; i < N; i++) { int k = i + g < N ? at(t, N, i + g) : -1; if (k >= 0 && *cell(t, k, m) != MISS) { float h = (N - i) * (float)t.step / 3600; return h <= 0.6f ? 1 : h <= 3 ? 3 : h <= 6 ? 6 : h <= 12 ? 12 : 24; } }
  return 1; }
void histBins(int m, int hours, float* out, int n) {
  for (int i = 0; i < n; i++) out[i] = NAN; if (!ready) return; int ti = tierFor(hours); Tier& t = TR[ti]; int N = pointsFor(ti, hours), g = nowGap(t), c = 0, b0 = -1; float sum = 0;
  for (int i = 0; i < N; i++) { int b = (int)((int64_t)i * n / N); if (b != b0) { if (c) out[b0] = sum / c; b0 = b; c = 0; sum = 0; }
    int k = i + g < N ? at(t, N, i + g) : -1; if (k >= 0) { int16_t v = *cell(t, k, m); if (v != MISS) { sum += m ? v / 10.0f : v; c++; } } }
  if (c) out[b0] = sum / c; }
// CSV z czterema czujnikami (dla roku: min;śr.;maks.) – w PSRAM, wysyłany kawałkami
size_t histCsv(int hours, char** out) {
  if (!ready) { *out = nullptr; return 0; }
  int ti = tierFor(hours); Tier& t = TR[ti]; int N = pointsFor(ti, hours); uint32_t ls = lastSlot(t); size_t cap = (size_t)N * (t.ch == 3 ? 170 : 72) + 200;
  char* b = (char*)ps_malloc(cap); if (!b) { *out = nullptr; return 0; } size_t p = 0;
  const char* nm[NM] = {"co2_ppm", "temp_C", "hum_pct", "light_lx", "presence_pct", "power_W"}; static const int ord[NM] = {1, 2, 0, 3, 4, 5};
  p += snprintf(b + p, cap - p, "time"); for (int q = 0; q < NM; q++) { int m = ord[q]; if (t.ch == 3) p += snprintf(b + p, cap - p, ";%s_min;%s_avg;%s_max", nm[m], nm[m], nm[m]); else p += snprintf(b + p, cap - p, ";%s", nm[m]); } p += snprintf(b + p, cap - p, "\n");
  for (int i = 0; i < N && p < cap - 120; i++) { int k = at(t, N, i); if (k < 0) continue; bool any = false; for (int m = 0; m < NM; m++) if (*cell(t, k, m, t.ch == 3 ? 1 : 0) != MISS) any = true; if (!any) continue;
    time_t ts2 = (time_t)(ls - (N - 1 - i)) * t.step; struct tm tm; localtime_r(&ts2, &tm); p += strftime(b + p, cap - p, ti == 3 ? "%Y-%m-%d" : "%Y-%m-%d %H:%M", &tm);
    for (int q = 0; q < NM; q++) for (int c = 0; c < t.ch; c++) { int m = ord[q]; int16_t v = *cell(t, k, m, c); if (v == MISS) p += snprintf(b + p, cap - p, ";"); else if (m == 1 || m == 2 || m == 4 || m == 5) p += snprintf(b + p, cap - p, ";%s%d,%d", v < 0 ? "-" : "", abs(v) / 10, abs(v) % 10); else p += snprintf(b + p, cap - p, ";%d", (int)v); }
    p += snprintf(b + p, cap - p, "\n"); }
  *out = b; return p;
}
