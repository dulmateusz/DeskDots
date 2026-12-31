// Ostrzeżenia pogodowe: opady w najbliższej godzinie, burza, przymrozek, porywy wiatru (Open-Meteo) i ostrzeżenia IMGW dla powiatu.
// Progi jak w dashboardzie na Kindle. Ekran „Ostrzeżenia pogodowe” jest w pętli tylko wtedy, gdy lista nie jest pusta.
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
struct PsB : ArduinoJson::Allocator { void* allocate(size_t n) override { return ps_malloc(n); } void deallocate(void* p) override { free(p); } void* reallocate(void* p, size_t n) override { return ps_realloc(p, n); } };
static PsB psB;
struct Im { String n; int lv = 1; time_t a = 0, b = 0; };
#define im (*im_p)
#define imN (*imN_p)
static Im PSVAR(Im, [4], im); static Im PSVAR(Im, [4], imN); static int imC = 0, imNC = 0; static volatile bool run = false, rdy = false; static bool good = false; static String ter;
static time_t lt(const char* s) { if (!s || strlen(s) < 16) return 0; struct tm q = {}; q.tm_year = atoi(s) - 1900; q.tm_mon = atoi(s + 5) - 1; q.tm_mday = atoi(s + 8); q.tm_hour = atoi(s + 11); q.tm_min = atoi(s + 14); q.tm_isdst = -1; return mktime(&q); }
static void job(void*) {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://danepubliczne.imgw.pl/api/data/warningsmeteo"); h.setTimeout(12000); good = false; imNC = 0;
  if (hGET(h, "IMGW") == 200) { JsonDocument f; for (const char* k : {"nazwa_zdarzenia","stopien","obowiazuje_od","obowiazuje_do","teryt"}) f[0][k] = true; JsonDocument d(&psB); DeserializationError e = hJson(h, d, &f); good = !e;   // brak ostrzeżeń = pusta lista
    for (JsonObject x : d.as<JsonArray>()) { if (imNC >= 4) break; bool my = false; for (JsonVariant q : x["teryt"].as<JsonArray>()) if (q.as<String>() == ter) { my = true; break; } if (!my) continue;
      Im& w = imN[imNC++]; w.n = x["nazwa_zdarzenia"] | "OSTRZEŻENIE"; w.lv = x["stopien"].as<String>().toInt(); if (w.lv < 1) w.lv = 1; w.a = lt(x["obowiazuje_od"] | ""); w.b = lt(x["obowiazuje_do"] | ""); } }
  h.end(); rdy = true; run = false; }
// powiat: z ustawień albo według głównego miejsca pogody
static String terytNow(); static const String& teryt() { static String v; static uint32_t rv = 0xFFFFFFFF; if (rv != cfgRev) { rv = cfgRev; v = terytNow(); } return v; }
static String terytNow() { JsonDocument x; deserializeJson(x, cfg.extra); String t = x["teryt"] | ""; t.trim(); if (t.length()) return t; String c = cfg.city; c.toLowerCase();
  static const char* const M[][2] = {{"gdynia","2262"},{"gda","2261"},{"sopot","2264"},{"warsz","1465"},{"krak","1261"},{"wroc","0264"},{"pozna","3064"},{"szczecin","3262"},{"lublin","0663"},{"katowice","2469"},{"bydgoszcz","0461"},{"toru","0463"},{"rzesz","1863"},{"olsztyn","2862"},{"kielce","2661"},{"opole","1661"}}; for (auto& m : M) if (c.startsWith(m[0])) return m[1]; return ""; }

WxAl PSVAR(WxAl, [6], wxAl); int wxAlN = 0;
static String up(String s) { s.toUpperCase(); return s; }
static void build() {
  Weather& w = WX[0]; time_t t0 = time(nullptr); struct tm q; localtime_r(&t0, &q); int n = 0; auto add = [&](char k, const String& a, const String& b, const String& c, int lv) { if (n < 6) { wxAl[n].k = k; wxAl[n].a = a; wxAl[n].b = b; wxAl[n].c = c; wxAl[n++].lv = lv; } };
  auto pc = [](int c) { return (c >= 51 && c <= 67) || (c >= 71 && c <= 77) || (c >= 80 && c <= 86); }; auto sn = [](int c) { return (c >= 71 && c <= 77) || c == 85 || c == 86; };
  bool fresh = w.ok && millis() - w.at < 5400000UL, nowW = fresh && pc(w.code); if (w.ok && w.ncOk && w.ncT0 && t0 - w.ncT0 < 5400) { int i0 = max(0, (int)((t0 - w.ncT0) / 900)), last = min(11, i0 + 4); auto wet = [&](int i) { return w.nc[i] >= 0.05f; }; auto mins = [&](int i) { return max(5, (int)lroundf((w.ncT0 + i * 900 - t0) / 300.0f) * 5); };
    const char* K = w.ncSnow ? T("ŚNIEG","SNOW") : T("DESZCZ","RAIN"); char kk = w.ncSnow ? 's' : 'r'; if (i0 < 12 && !wet(i0) && nowW) { bool z = sn(w.code); add(z ? 's' : 'r', z ? T("PADA ŚNIEG","SNOWING") : T("PADA","RAINING"), w.code == 80 || w.code == 85 ? T("PRZELOTNIE","SHOWERS") : w.code <= 57 ? T("MŻAWKA","DRIZZLE") : T("SŁABY OPAD","LIGHT"), "", 0); }   // rozpiska co 15 minut bywa pusta mimo opadu
    else if (i0 < 12 && wet(i0)) { int e = -1; for (int j = i0 + 1; j <= last; j++) if (!wet(j)) { e = j; break; } add(kk, w.ncSnow ? T("PADA ŚNIEG","SNOWING") : T("PADA","RAINING"), e > 0 ? String(T("JESZCZE OK. ","FOR ABOUT ")) + mins(e) + " MIN" : String(T("JESZCZE PONAD 1 H","FOR OVER AN HOUR")), "", 0); }
    else for (int j = i0 + 1; j <= last; j++) if (wet(j)) { float s = 0; for (int i = j; i < 12; i++) s += w.nc[i]; char b[12]; snprintf(b, sizeof b, "%.1f", s); String v = b; add(kk, K, String(T("ZA OK. ","IN ABOUT ")) + mins(j) + " MIN", String(T("RAZEM ","TOTAL ")) + v + " MM / 3 H", 0); break; } }
  else if (nowW) { bool z = sn(w.code); add(z ? 's' : 'r', z ? T("PADA ŚNIEG","SNOWING") : T("PADA","RAINING"), T("TERAZ","NOW"), "", 0); }   // serwis zapasowy nie ma danych co 15 minut
  else if (fresh && !w.ncOk && pc(w.c24[1]) && w.r24[1] >= 50) { bool z = sn(w.c24[1]); add(z ? 's' : 'r', z ? T("ŚNIEG","SNOW") : T("DESZCZ","RAIN"), String(T("OK. GODZ. ","AROUND ")) + String((w.hour0 + 1) % 24) + ":00", "", 0); }
  if (w.ok) { for (int i = 0; i < 4; i++) if (w.c24[i] >= 95) { add('b', T("BURZA","STORM"), i ? String(T("OK. GODZ. ","AROUND ")) + String((w.hour0 + i) % 24) + ":00" : String(T("TERAZ","NOW")), "", 2); break; }
    if (w.gust >= 60) add('w', T("WIATR","WIND"), String(T("PORYWY DO ","GUSTS TO ")) + String((int)lroundf(w.gust)) + " KM/H", "", w.gust >= 85 ? 3 : 1);
    if (q.tm_hour >= 18 && q.tm_hour < 22) { float m = 99; int e = min(24, 24 - q.tm_hour + 9); for (int i = 0; i <= e; i++) m = min(m, w.h24[i]); if (m <= 0) add('f', T("PRZYMROZEK","FROST"), String(T("W NOCY ","TONIGHT ")) + String((int)lroundf(m)) + "°", T("RANO SKROB SZYBY","SCRAPE THE WINDSCREEN"), 0); } }
  for (int i = 0; i < imC; i++) if (im[i].b > t0 && im[i].a < t0 + 12 * 3600) { struct tm z; time_t e = im[i].a > t0 ? im[i].a : im[i].b; localtime_r(&e, &z); char b[8]; snprintf(b, 8, "%02d:%02d", z.tm_hour, z.tm_min); String d = z.tm_yday == q.tm_yday ? String("") : String(T("JUTRO ","TOMORROW ")); add('i', String("IMGW ") + im[i].lv, up(im[i].n), String(im[i].a > t0 ? T("OD ","FROM ") : T("DO ","UNTIL ")) + d + b, im[i].lv); }
  wxAlN = n; }

void alertsLoop() {
  static uint32_t last = 0, bAt = 0, rainAt = 0; static bool had = false; static uint32_t seenI = 0; uint32_t m = millis();
  if (rdy && !run) { rdy = false; if (good) { imC = imNC; for (int i = 0; i < imNC; i++) im[i] = imN[i]; } bAt = 0; }
  if (!ts.synced) return;
  if (!bAt || m - bAt > 10000) { bAt = m | 1; build();
    // jednorazowe powiadomienia: opad za maks. 30 min i nowe ostrzeżenie IMGW
    bool r = false; for (int i = 0; i < wxAlN; i++) { WxAl& a = wxAl[i]; if (a.k == 'r' || a.k == 's') { r = true; int p = a.b.lastIndexOf(" MIN"), v = p > 0 ? a.b.substring(a.b.lastIndexOf(' ', p - 1) + 1, p).toInt() : 0; bool soon = a.a == T("DESZCZ","RAIN") || a.a == T("ŚNIEG","SNOW");
          if (soon && v && v <= 30 && !had && (!rainAt || m - rainAt > 5400000UL)) { had = true; rainAt = m | 1; notifyShow(a.a + " " + a.b, a.c, a.k == 's' ? "wxw.snow" : "wxw.rain", T("POGODA","WEATHER"), false); } }
      if (a.k == 'i') { uint32_t h = 5381; for (char c : a.b) h = h * 33 + c; h += a.lv; if (h != seenI) { seenI = h; notifyShow(a.a + ": " + a.b, a.c, "wxw.imgw", "IMGW", a.lv > 1); } } }
    if (!r) had = false; }
  if (millis() < 75000UL || run || WiFi.status() != WL_CONNECTED || (last && m - last < 1800000UL && ter == teryt())) return;
  String t = teryt(); last = m | 1; if (t != ter) { ter = t; imC = 0; } if (!ter.length()) return; run = true; if (!netRun(job, "imgw")) run = false; }
