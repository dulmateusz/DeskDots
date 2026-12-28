// Harmonogram wywozu śmieci dla adresu
//  • Gdańsk, Sopot i inne gminy z EcoHarmonogramu (ecoharmonogram.pl/api/api.php – to samo co czystemiasto.gdansk.pl)
//  • Gdynia: jeden plik CSV dla całego miasta (waste.um.gdynia.pl/api/v1/schedule/export-csv, ~43 MB) – czytany strumieniowo
// Terminy trzymamy osobno (NVS, 3 bajty na termin), bo nie mieszczą się w cfg.extra.
#include "app.h"
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

static const char* TRC[] = {"zm", "bio", "plas", "pap", "szk", "bioz", "gab", "pop"};
const int TR_MAX = 1200;
uint16_t* trD = nullptr; uint8_t *trF = nullptr, *trL = nullptr; int trN = 0;   // trL = numer adresu (0..7)
const char* trashCode(int i) { return TRC[i < 8 ? i : 0]; }
static int codeIdx(const char* c) { for (int i = 0; i < 8; i++) if (c && !strcmp(c, TRC[i])) return i; return 0; }
static long civil(int y, int m, int d) { if (m <= 2) { y--; m += 12; } return 365L * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 719469; }   // = dayNum() w screens.cpp
static long isoDn(const char* s) { if (!s || strlen(s) < 10) return 0; return civil(atoi(s), atoi(s + 5), atoi(s + 8)); }
static String dnIso(long dn) { time_t t = (time_t)dn * 86400 + 43200; struct tm a; gmtime_r(&t, &a); char b[12]; snprintf(b, sizeof b, "%04d-%02d-%02d", a.tm_year + 1900, a.tm_mon + 1, a.tm_mday); return b; }

static void trSort() { for (int i = 1; i < trN; i++) { uint16_t d = trD[i]; uint8_t f = trF[i], l = trL[i]; int j = i - 1; while (j >= 0 && trD[j] > d) { trD[j + 1] = trD[j]; trF[j + 1] = trF[j]; trL[j + 1] = trL[j]; j--; } trD[j + 1] = d; trF[j + 1] = f; trL[j + 1] = l; } }
static void trAdd(long dn, int f, int l = 0) { long td = time(nullptr) / 86400; if (dn < td - 1 || dn > td + 400 || trN >= TR_MAX) return;
  for (int i = 0; i < trN; i++) if (trD[i] == dn && trF[i] == f && trL[i] == l) return; trD[trN] = dn; trF[trN] = f; trL[trN] = l; trN++; }
static uint32_t trWhenEpoch = 0;
static void trSave() { Preferences p; p.begin("trash", false); trWhenEpoch = time(nullptr); p.putUInt("t", trWhenEpoch); uint8_t* b = (uint8_t*)malloc(trN * 3 + 1);
  for (int i = 0; i < trN; i++) { b[i * 3] = trD[i] & 255; b[i * 3 + 1] = trD[i] >> 8; b[i * 3 + 2] = (trF[i] & 7) | (trL[i] << 3); }
  if (trN) p.putBytes("d", b, trN * 3); else p.remove("d"); free(b); p.end(); }
void trashLoad() { Preferences p; p.begin("trash", true); size_t n = p.getBytesLength("d"); trN = 0;
  if (n) { uint8_t* b = (uint8_t*)malloc(n); p.getBytes("d", b, n); for (size_t i = 0; i + 2 < n && trN < TR_MAX; i += 3) { trD[trN] = b[i] | b[i + 1] << 8; trF[trN] = b[i + 2] & 7; trL[trN] = b[i + 2] >> 3; trN++; } free(b); }
  trWhenEpoch = p.getUInt("t", 0); p.end(); }
long trashAgo() { return trWhenEpoch && time(nullptr) > 1700000000 ? (long)(time(nullptr) - trWhenEpoch) : -1; }
// z panelu: "[[\"2026-12-21\",\"bio\"],…]" (tekst) albo tablica
void trashSetJson(JsonVariantConst v) {
  JsonDocument tmp; JsonArrayConst a; if (v.is<const char*>()) { deserializeJson(tmp, v.as<const char*>()); a = tmp.as<JsonArrayConst>(); } else a = v.as<JsonArrayConst>();
  trN = 0; for (JsonArrayConst r : a) trAdd(isoDn(r[0] | ""), codeIdx(r[1] | "zm"), min(7, (int)(r[2] | 0))); trSort(); trSave(); cfgRev++; }
String trashJson() { String s = "["; for (int i = 0; i < trN; i++) { if (i) s += ','; s += "[\"" + dnIso(trD[i]) + "\",\"" + TRC[trF[i]] + "\"," + String(trL[i]) + "]"; } return s + "]"; }

// ---------- pomocnicze ----------
static String fold(const String& in) {    // małe litery, bez polskich znaków i zbędnych spacji
  String o; o.reserve(in.length());
  for (size_t i = 0; i < in.length(); i++) { uint8_t c = in[i];
    if (c < 128) { char ch = tolower(c); if (ch == ' ' && (!o.length() || o[o.length() - 1] == ' ')) continue; o += ch; continue; }
    if (i + 1 < in.length()) { uint16_t cp = ((c & 0x1F) << 6) | (in[i + 1] & 0x3F); i++;
      const char* m = nullptr; switch (cp) { case 0x104: case 0x105: m = "a"; break; case 0x106: case 0x107: m = "c"; break; case 0x118: case 0x119: m = "e"; break;
        case 0x141: case 0x142: m = "l"; break; case 0x143: case 0x144: m = "n"; break; case 0xD3: case 0xF3: m = "o"; break; case 0x15A: case 0x15B: m = "s"; break;
        case 0x179: case 0x17A: case 0x17B: case 0x17C: m = "z"; break; }
      if (m) o += m; } }
  o.trim(); return o; }
static String urlEnc(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (size_t i = 0; i < s.length(); i++) { uint8_t c = s[i];
  if (isalnum(c) || c == '-' || c == '.' || c == '_') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }
struct NoBom { Stream& s; bool first = true;   // ecoharmonogram zaczyna odpowiedź od BOM UTF-8
  int read() { int c = s.read(); if (first) { first = false; if (c == 0xEF) { s.read(); s.read(); c = s.read(); } } return c; }
  size_t readBytes(char* b, size_t n) { size_t k = 0; while (k < n) { int c = read(); if (c < 0) break; b[k++] = c; } return k; } };
static bool ecoGet(const String& q, JsonDocument& d) {
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://ecoharmonogram.pl/api/api.php?" + q); h.setUserAgent("Mozilla/5.0 DeskDots"); h.setTimeout(15000);
  bool ok = false; if (hGET(h, "Śmieci") == 200) { NoBom r{h.getStream()}; ok = !deserializeJson(d, r); } h.end(); return ok; }
static int ecoFrac(String n) { n = fold(n);
  if (n.indexOf("platn") >= 0) return -1; if (n.indexOf("zielon") >= 0) return 5; if (n.indexOf("bio") >= 0) return 1;
  if (n.indexOf("metal") >= 0 || n.indexOf("tworzyw") >= 0 || n.indexOf("plast") >= 0) return 2; if (n.indexOf("papier") >= 0) return 3;
  if (n.indexOf("szk") >= 0) return 4; if (n.indexOf("gabaryt") >= 0) return 6; if (n.indexOf("popi") >= 0) return 7;
  if (n.indexOf("resztk") >= 0 || n.indexOf("zmiesz") >= 0 || n.indexOf("pozosta") >= 0) return 0; return -1; }

// ---------- zadanie w tle (nie blokuje ekranu) ----------
static volatile int jobState = 0;   // 0 nic, 1 trwa, 2 gotowe, 3 błąd
static String jobMsg, jStreet, jNo, jCity, jTown; static bool jWielo = false; static uint32_t lastOk = 0;
static uint16_t* nD = nullptr; static uint8_t *nF = nullptr, *nL = nullptr; void trashMem() { trD = psArr<uint16_t>(TR_MAX); trF = psArr<uint8_t>(TR_MAX); trL = psArr<uint8_t>(TR_MAX); nD = psArr<uint16_t>(TR_MAX); nF = psArr<uint8_t>(TR_MAX); nL = psArr<uint8_t>(TR_MAX); } static int nN = 0;
static bool locDone[8]; static int jOnly = -1;   // które adresy pobrano w tym zadaniu (reszta terminów zostaje)
static void nAdd(long dn, int f, int l) { long td = time(nullptr) / 86400; if (f < 0 || dn < td - 1 || dn > td + 400 || nN >= TR_MAX) return; for (int i = 0; i < nN; i++) if (nD[i] == dn && nF[i] == f && nL[i] == l) return; nD[nN] = dn; nF[nN] = f; nL[nN] = l; nN++; }
struct TLoc { String n, c, s, no, town; bool wielo, lock; };
static TLoc JL[8]; static int jlN = 0;
static void loadLocs() {   // adresy z panelu (trashLocs); starsze ustawienia = jeden adres
  JsonDocument x; deserializeJson(x, cfg.extra); jlN = 0; String raw = x["trashLocs"] | "";
  if (raw.length()) { JsonDocument a; deserializeJson(a, raw); for (JsonObject o : a.as<JsonArray>()) { if (jlN >= 8) break; TLoc& l = JL[jlN++]; l.n = o["n"] | ""; l.c = o["c"] | "gdansk"; l.s = o["s"] | ""; l.no = o["no"] | ""; l.town = o["townId"] | ""; l.wielo = String((const char*)(o["ty"] | "jedno")).startsWith("wielo"); l.lock = o["lock"] | false; } }
  else if (String((const char*)(x["trashStreet"] | "")).length()) { TLoc& l = JL[jlN++]; l.n = ""; l.c = x["trashCity"] | "gdansk"; l.s = x["trashStreet"] | ""; l.no = x["trashNo"] | ""; l.town = x["trashTownId"] | ""; l.wielo = String((const char*)(x["trashType"] | "jedno")).startsWith("wielo"); l.lock = false; }
  }   // bez adresu w panelu nic nie pobieramy
static bool runEco(int L) {   // jeden adres z EcoHarmonogramu
  String town = jCity == "gdansk" ? "2149" : jCity == "sopot" ? "6633" : jTown; if (!town.length()) { jobMsg = "Nie znam miejscowości – pobierz raz z panelu"; return false; }
  JsonDocument P; if (!ecoGet("action=getSchedulePeriods&townId=" + town, P)) { jobMsg = "EcoHarmonogram nie odpowiada"; return false; }
  String td = dnIso(time(nullptr) / 86400), per; for (JsonObject p : P["schedulePeriods"].as<JsonArray>()) { String a = p["startDate"] | "", b = p["endDate"] | ""; per = p["id"] | ""; if (a <= td && b >= td) break; }
  if (!per.length()) { jobMsg = "Brak harmonogramu"; return false; }
  JsonDocument S; if (!ecoGet("action=getStreets&townId=" + town + "&streetName=" + urlEnc(jStreet) + "&number=" + urlEnc(jNo) + "&schedulePeriodId=" + per, S)) { jobMsg = "Błąd pobierania ulic"; return false; }
  const char* want = jWielo ? "wielorodzin" : "jednorodzin"; JsonDocument best; bool got = false, match = false;
  for (JsonObject st : S["streets"].as<JsonArray>()) { String ids = String((const char*)(st["id"] | "")) + ",";
    while (ids.length() > 1 && !match) { String id = ids.substring(0, ids.indexOf(',')); ids = ids.substring(ids.indexOf(',') + 1); if (!id.length()) continue;
      JsonDocument d; if (!ecoGet("action=getSchedules&townId=" + town + "&streetId=" + id + "&number=" + urlEnc(jNo) + "&schedulePeriodId=" + per + "&streetName=" + urlEnc(jStreet), d)) continue;
      bool m = fold(d["groupname"] | "").indexOf(want) >= 0; if (!got || m) { best = d; got = true; match = m; } }
    if (match) break; }
  if (!got) { jobMsg = "Nie znalazłem adresu"; return false; }
  for (JsonObject x : best["schedules"].as<JsonArray>()) { String desc; for (JsonObject o : best["scheduleDescription"].as<JsonArray>()) if (String((const char*)(o["id"] | "")) == String((const char*)(x["scheduleDescriptionId"] | ""))) desc = o["name"] | "";
    int f = ecoFrac(desc); if (f < 0) continue; int y = atoi(x["year"] | "0"), mo = atoi(x["month"] | "0"); String days = String((const char*)(x["days"] | "")) + ";";
    while (days.length() > 1) { int c = days.indexOf(';'); int dd = days.substring(0, c).toInt(); days = days.substring(c + 1); if (dd > 0 && y && mo) nAdd(civil(y, mo, dd), f, L); } }
  return true; }

static bool runGdynia() {        // jeden przebieg przez plik miasta dla wszystkich adresów w Gdyni (kolumny: dzielnica;uzup.;ulica;numer;…;10 = wielorodzinne, 106 = jednorodzinne)
  int want[8], nw = 0; for (int i = 0; i < jlN; i++) if (JL[i].c == "gdynia" && (jOnly < 0 ? !JL[i].lock : jOnly == i) && JL[i].s.length()) want[nw++] = i; if (!nw) return true;
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://waste.um.gdynia.pl/api/v1/schedule/export-csv"); h.setTimeout(20000);
  if (hGET(h, "Śmieci") != 200) { h.end(); jobMsg = "Serwer Gdyni nie odpowiada"; return false; }
  static const int FRG[] = {1, 0, 3, 2, 4, 5, 6, 7};   // BIO-kuchenne, pozostałości, papier, metale i tworzywa, szkło, BIO-zielone, gabaryty, popiół
  String fs[8], fn[8]; bool got[8] = {0}; int left = nw; for (int k = 0; k < nw; k++) { fs[k] = fold(JL[want[k]].s); fn[k] = fold(JL[want[k]].no); }
  WiFiClient* s = h.getStreamPtr(); char* line = (char*)ps_malloc(4096); int len = 0, year = 0; uint32_t t0 = millis(), lastRx = millis();
  uint8_t* chunk = (uint8_t*)malloc(4096); int cn = 0, cp = 0;
  while (left && millis() - t0 < 600000UL) {
    if (cp >= cn) { int av = s->available(); if (av <= 0) { if (!s->connected() || millis() - lastRx > 20000) break; delay(2); continue; }
      cn = s->read(chunk, min(av, 4096)); cp = 0; if (cn <= 0) { cn = 0; continue; } lastRx = millis(); }
    int c = chunk[cp++];
    if (c != '\n') { if (len < 4095) line[len++] = c; continue; }
    line[len] = 0; int Ln = len; len = 0;
    char* F[210]; int nf = 0; F[nf++] = line; for (int i = 0; i < Ln && nf < 210; i++) if (line[i] == ';') { line[i] = 0; F[nf++] = line + i + 1; }
    if (!year) { for (int i = 0; i + 1 < nf; i++) if (!strcmp(F[i], "Rok:")) year = atoi(F[i + 1]); continue; }
    if (nf < 202) continue; String st = fold(F[2]), st2 = fold(String(F[1]) + " " + F[2]), nr = fold(F[3]);
    for (int k = 0; k < nw; k++) { if (got[k] || nr != fn[k] || !(st == fs[k] || st2 == fs[k] || (st.length() > 2 && fs[k].endsWith(" " + st)))) continue;
      got[k] = true; left--; int L = want[k], base = JL[L].wielo ? 10 : 106; locDone[L] = true;
      for (int fi = 0; fi < 8; fi++) for (int m = 0; m < 12; m++) { char* v = F[base + fi * 12 + m]; while (*v) { int d = atoi(v); if (d > 0) nAdd(civil(year, m + 1, d), FRG[fi], L); char* q = strchr(v, ','); if (!q) break; v = q + 1; } } } }
  free(chunk); free(line); h.end(); if (left) jobMsg = "Nie znalazłem adresu w harmonogramie Gdyni"; return left < nw; }

static void job(void*) { nN = 0; memset(locDone, 0, sizeof locDone); bool any = false;
  for (int i = 0; i < jlN; i++) { if (JL[i].c == "gdynia" || (jOnly >= 0 && jOnly != i) || (jOnly < 0 && JL[i].lock) || !JL[i].s.length()) continue;
    jCity = JL[i].c; jTown = JL[i].town; jStreet = JL[i].s; jNo = JL[i].no; jWielo = JL[i].wielo; if (runEco(i)) { locDone[i] = true; any = true; } }
  if (runGdynia()) any = true;
  jobState = any && nN ? 2 : 3; if (any && !nN) jobMsg = "Brak terminów dla adresu"; }

bool trashFetchStart(int only) {
  if (jobState == 1 || WiFi.status() != WL_CONNECTED) return false; loadLocs(); if (!jlN) return false; jOnly = only; jobMsg = ""; jobState = 1;
  if (!netRun(job, "trash")) { jobState = 3; jobMsg = "Urządzenie jest zajęte – spróbuj za chwilę"; return false; } return true; }
String trashStatusJson() { JsonDocument d; d["state"] = jobState == 1 ? "busy" : jobState == 2 ? "ok" : jobState == 3 ? "err" : "idle"; d["msg"] = jobMsg; d["n"] = trN;
  String s; serializeJson(d, s); if (jobState == 2) s = s.substring(0, s.length() - 1) + ",\"dates\":" + trashJson() + "}"; return s; }

void trashLoop() {   // wyniki z zadania + odświeżanie raz w tygodniu (gmina potrafi zmienić terminy)
  if (jobState == 2 && nN) {   // podmieniamy terminy tylko pobranych adresów, reszta zostaje
    int k = 0; for (int i = 0; i < trN; i++) if (!(trL[i] < 8 && locDone[trL[i]])) { trD[k] = trD[i]; trF[k] = trF[i]; trL[k] = trL[i]; k++; } trN = k;
    for (int i = 0; i < nN && trN < TR_MAX; i++) { trD[trN] = nD[i]; trF[trN] = nF[i]; trL[trN] = nL[i]; trN++; } nN = 0; trSort(); trSave(); cfgRev++; lastOk = millis(); }
  static uint32_t lastTry = 0; if (jobState == 1 || !ts.synced || WiFi.status() != WL_CONNECTED) return;
  if (cfg.on.indexOf("h_trash") < 0 && cfg.on.indexOf("x_") < 0) return;
  JsonDocument x; deserializeJson(x, cfg.extra); if (!(x["trashAuto"] | true)) return;
  // co poniedziałek po 3:00; gdy brak terminów – 2 min po starcie. Zapisujemy tylko terminy Twoich adresów, nie cały plik.
  struct tm lt; if (!nowTm(&lt)) return; long day = time(nullptr) / 86400; static long doneDay = -1; uint32_t m = millis();
  bool monday = lt.tm_wday == 1 && lt.tm_hour >= 3 && doneDay != day && (!lastTry || m - lastTry > 3600000UL);
  bool empty = !trN && m > 120000UL && (!lastTry || m - lastTry > 6UL * 3600000UL);
  if (!monday && !empty) return; lastTry = m; if (monday) doneDay = day; trashFetchStart(-1); }
int trashLocCount() { loadLocs(); int mx = 0; for (int i = 0; i < trN; i++) mx = max(mx, (int)trL[i] + 1); return max(jlN, mx); }
String trashLocName(int i) { return i < jlN ? JL[i].n : String(""); }
