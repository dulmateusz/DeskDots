// DeskDots – dokładna historia obecności: każda minuta z ostatnich 7 dni (ruch, bezruch, odległość). Bufor 40 KB w PSRAM, plik /pres.bin co godzinę i przed restartem.
#include "app.h"
#include <LittleFS.h>
#include <rom/crc.h>
struct PM { uint8_t ok, mv, st, d; };   // ok: 1 = pomiar był; mv, st: % minuty w ruchu i w bezruchu; d: odległość co 4 cm (255 = nieznana)
static const int PN = 10080; static PM* P = nullptr; static uint32_t last = 0, savedAt = 0; static bool dirty = false, loaded = false;
static const uint32_t MG = 0x44445031;
static bool on(const PM& p) { return p.ok && p.mv + p.st >= 30; }
static const PM* at(uint32_t mi) { return P && last && mi <= last && last - mi < (uint32_t)PN ? &P[mi % PN] : nullptr; }
static void load() {
  loaded = true; P = (PM*)ps_calloc(PN, sizeof(PM)); if (!P) return; File f = LittleFS.open("/pres.bin", "r"); if (!f) return; uint32_t h[3];
  bool ok = f.read((uint8_t*)h, 12) == 12 && h[0] == MG && f.read((uint8_t*)P, PN * sizeof(PM)) == PN * sizeof(PM) && crc32_le(h[1], (uint8_t*)P, PN * sizeof(PM)) == h[2]; f.close();
  if (ok) last = h[1]; else memset(P, 0, PN * sizeof(PM)); }
void presSave() {   // tylko z pętli głównej
  if (noSave || !P || !dirty || !last) return; uint32_t h[3] = {MG, last, crc32_le(last, (uint8_t*)P, PN * sizeof(PM))}; File f = LittleFS.open("/pres.tmp", "w"); if (!f) return;
  size_t w = f.write((uint8_t*)h, 12); w += f.write((uint8_t*)P, PN * sizeof(PM)); f.close(); if (w == 12 + PN * sizeof(PM)) { LittleFS.rename("/pres.tmp", "/pres.bin"); dirty = false; } else LittleFS.remove("/pres.tmp"); savedAt = millis(); }
void presClear() { if (P) memset(P, 0, PN * sizeof(PM)); last = 0; dirty = false; LittleFS.remove("/pres.bin"); }
void presLoop() {
  if (!loaded) load(); if (!P || !ts.synced) return; static uint32_t tick = 0, slot = 0; static int n = 0, m = 0, s = 0, dn = 0; static uint32_t ds = 0; if (millis() - tick < 1000) return; tick = millis();
  uint32_t now = time(nullptr) / 60; if (!slot) slot = now;
  if (now != slot) {
    if (last > slot + 5) presClear();   // zapis z przyszłości
    if (n && slot > last) { if (last && slot - last > 1) { if (slot - last >= (uint32_t)PN) memset(P, 0, PN * sizeof(PM)); else for (uint32_t k = last + 1; k < slot; k++) P[k % PN] = PM{0, 0, 0, 255}; }
      P[slot % PN] = PM{1, (uint8_t)(m * 100 / n), (uint8_t)(s * 100 / n), (uint8_t)(dn ? min((uint32_t)254, ds / dn / 4) : 255)}; last = slot; dirty = true; }
    n = m = s = dn = 0; ds = 0; slot = now; }
  bool uart = cfg.motion == "ld2410u"; if (sens.mot && (!uart || sens.ldOk)) { n++; if (sens.present) { if (!uart || (sens.ldState & 1)) m++; else s++; if (uart && sens.ldDist > 0) { ds += sens.ldDist; dn++; } } }
  if (dirty && millis() - savedAt > 3600000UL) presSave(); }

// początek dnia: 0 = dziś, 1 = wczoraj… (minuty od 1970, z uwzględnieniem strefy i zmiany czasu)
static uint32_t dayStart(int ago) { time_t t = time(nullptr); struct tm q; localtime_r(&t, &q); q.tm_mday -= ago; q.tm_hour = q.tm_min = q.tm_sec = 0; q.tm_isdst = -1; return mktime(&q) / 60; }
PresDay presDay(int ago) {   // przerwa = co najmniej 5 minut bez nikogo
  PresDay r; if (!P || !last || !ts.synced) return r; uint32_t a = dayStart(ago), b = ago ? dayStart(ago - 1) : (uint32_t)(time(nullptr) / 60); int gap = 99, run = 0;
  for (uint32_t k = a; k < b; k++) { const PM* p = at(k); if (p && p->ok) r.any = true; if (p && on(*p)) { r.min++; if (r.first < 0) r.first = k - a; else if (gap >= 5) { r.breaks++; run = 0; } if (gap < 5) run += gap; run++; r.longest = max(r.longest, run); r.last = k - a; gap = 0; } else if (gap < 99) gap++; }
  return r; }
void presBand(int fromMin, int stepMin, uint8_t* o, int n) {   // dziś: 0 brak danych, 1 pusto, 2 bezruch, 3 ruch
  uint32_t a = ts.synced ? dayStart(0) + fromMin : 0; for (int i = 0; i < n; i++) { int k = 0, m = 0, s = 0; for (int j = 0; j < stepMin; j++) { const PM* p = at(a + i * stepMin + j); if (p && p->ok) { k++; m += p->mv; s += p->st; } } o[i] = !k ? 0 : (m + s) / k < 30 ? 1 : m >= s ? 3 : 2; } }
String presJson(int h) {
  int step = h <= 1 ? 1 : h <= 24 ? 5 : 30, n = h <= 1 ? 60 : h <= 24 ? 288 : 336; uint32_t e = ts.synced ? time(nullptr) / 60 : 0, a = (e / step + 1) * step - n * step; if (step == 1) a = e - n; String o; o.reserve(n * 11 + 400);
  o = "{\"t0\":" + String(a * 60) + ",\"step\":" + step * 60 + ",\"v\":["; for (int i = 0; i < n; i++) { int k = 0, m = 0, s = 0, dn = 0, d = 0; for (int j = 0; j < step; j++) { const PM* p = e ? at(a + i * step + j) : nullptr; if (p && p->ok) { k++; m += p->mv; s += p->st; if (p->d != 255 && on(*p)) { d += p->d * 4; dn++; } } }
    if (i) o += ','; if (!k) o += '0'; else { o += '['; o += m / k; o += ','; o += s / k; o += ','; o += dn ? d / dn : 0; o += ']'; } }
  o += "],\"days\":["; for (int i = 6; i >= 0; i--) { PresDay q = presDay(i); if (i < 6) o += ','; o += "[" + String(q.any ? q.min : -1) + "," + q.breaks + "," + q.longest + "," + q.first + "," + q.last + "]"; } return o + "]}"; }
#ifdef BK_TEST
void presTest() { load(); ts.synced = true; struct timeval tv = {1798640000, 0}; settimeofday(&tv, nullptr); uint32_t a = dayStart(0), e = 1798640000 / 60;   // 8:00–10:00 bezruch, 10 min przerwy, 10:10–11:00 ruch, luka 3 min w środku
  for (uint32_t k = a; k < e; k++) { int q = k - a; bool p = (q >= 480 && q < 600) || (q >= 610 && q < 660 && !(q >= 630 && q < 633)); P[k % PN] = PM{1, (uint8_t)(p && q >= 610 ? 90 : 0), (uint8_t)(p && q < 600 ? 95 : 0), (uint8_t)(p ? 20 : 255)}; } last = e - 1; dirty = true;
  PresDay d = presDay(0); Serial.printf("OBECNOSC: min %d (167), przerwy %d (1), najdluzej %d (120), od %d (480) do %d (659)\n", d.min, d.breaks, d.longest, d.first, d.last); uint8_t b[4]; presBand(480, 60, b, 4); Serial.printf("pasek %d%d%d%d (2231 albo 2213)\n", b[0], b[1], b[2], b[3]);
  presSave(); uint32_t l = last; free(P); P = nullptr; last = 0; load(); PresDay g = presDay(0); Serial.printf("po odczycie zgodne: %d, wczoraj bez danych: %d, json %d B\n", last == l && g.min == d.min, !presDay(1).any, presJson(24).length()); presClear(); }
#endif
