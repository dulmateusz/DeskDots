// Sport: wyniki z TheSportsDB (klucz testowy 123, bez rejestracji): eventslast / eventsnext dla do 3 drużyn, co 30 min
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
SportT sport[3]; int sportN = 0;
static bool sget(const String& u, JsonDocument& d, JsonDocument& f) { HTTPClient http; WiFiClientSecure sc; sc.setInsecure(); http.begin(sc, u); http.setTimeout(8000);
  bool ok = hGET(http, "Sport") == 200 && !deserializeJson(d, http.getStream(), DeserializationOption::Filter(f)); http.end(); return ok; }
static String up(const char* s) { String x = s ? s : ""; x.toUpperCase(); return x; }
static time_t isoT(const char* s) {   // "2027-02-06T16:00:00" (UTC)
  if (!s || strlen(s) < 16) return 0; int y = atoi(s), m = atoi(s + 5), d = atoi(s + 8), h = atoi(s + 11), mi = atoi(s + 14); if (m <= 2) { y--; m += 12; }
  long days = 365L * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 719469; return (time_t)days * 86400 + h * 3600 + mi * 60; }
// mecz na żywo: od 10 min przed startem do 2,5 h po – co 60 s lookupevent (wynik, status 1H/HT/2H/FT, minuta)
static void liveCheck() { static uint32_t gap = 0; if (millis() - gap < 60000UL) return; time_t now = time(nullptr);
  for (int i = 0; i < sportN; i++) { SportT& s = sport[i]; bool win = s.nt && s.nid.length() && now > s.nt - 600 && now < s.nt + 9000; if (!win) { s.live = false; continue; } gap = millis();
    JsonDocument f; JsonObject a = f["events"].add<JsonObject>(); for (const char* k : {"intHomeScore","intAwayScore","strStatus","strProgress"}) a[k] = true; JsonDocument d;
    if (!sget("https://www.thesportsdb.com/api/v1/json/123/lookupevent.php?id=" + s.nid, d, f)) return; JsonObject e = d["events"][0]; if (e.isNull()) return;
    s.lst = e["strStatus"] | "NS"; s.lprog = e["strProgress"] | ""; s.lhs = e["intHomeScore"].isNull() ? 0 : (int)e["intHomeScore"].as<String>().toInt(); s.las = e["intAwayScore"].isNull() ? 0 : (int)e["intAwayScore"].as<String>().toInt();
    s.live = s.lst != "FT" && s.lst != "AET" && s.lst != "PEN" && s.lst != "CANC" && s.lst != "PST"; s.lat = millis();
    if (!s.live && (s.lst == "FT" || s.lst == "AET" || s.lst == "PEN")) { s.lh = s.nh; s.la = s.na; s.hs = s.lhs; s.as = s.las; s.ld = s.nt / 86400; s.nt = 0; }   // koniec meczu → ostatni wynik
    return; } }
void sportLoop() {
  static uint32_t last = 0; static int step = 0; uint32_t m = millis(); if (!ts.synced || WiFi.status() != WL_CONNECTED) return;
  String on = "," + cfg.on; if (on.indexOf(",p_") < 0) return; liveCheck();
  if (step == 0 && last && m - last < 30 * 60000UL) return; static uint32_t gap = 0; if (m - gap < 3000) return; gap = m;
  if (step == 0) { JsonDocument x; deserializeJson(x, cfg.extra); JsonDocument t; deserializeJson(t, String(x["sport"] | "[]")); sportN = 0;
    for (JsonObject o : t.as<JsonArray>()) { if (sportN >= 3) break; SportT& s = sport[sportN]; String id = o["id"] | ""; if (s.id != id) { s = SportT(); s.id = id; } s.name = up(o["n"] | ""); sportN++; }
    if (!sportN) { last = m; return; } }
  int i = step / 2; bool next = step % 2; if (i >= sportN) { step = 0; last = m; return; } step++;
  SportT& s = sport[i]; JsonDocument f, d; const char* arr = next ? "events" : "results";
  JsonObject a = f[arr].add<JsonObject>(); for (const char* k : {"idEvent","strHomeTeam","strAwayTeam","intHomeScore","intAwayScore","dateEvent","strTimestamp","strLeague"}) a[k] = true;
  if (!sget(String("https://www.thesportsdb.com/api/v1/json/123/") + (next ? "eventsnext" : "eventslast") + ".php?id=" + s.id, d, f)) return;
  JsonObject e = d[arr][0]; if (e.isNull()) { if (next) s.nt = 0; return; }
  if (next) { s.nh = up(e["strHomeTeam"]); s.na = up(e["strAwayTeam"]); s.nt = isoT(e["strTimestamp"] | ""); s.nid = e["idEvent"] | ""; }
  else { s.lh = up(e["strHomeTeam"]); s.la = up(e["strAwayTeam"]); s.hs = e["intHomeScore"].isNull() ? -1 : (int)e["intHomeScore"].as<String>().toInt(); s.as = e["intAwayScore"].isNull() ? -1 : (int)e["intAwayScore"].as<String>().toInt();
    const char* dd = e["dateEvent"] | ""; s.ld = strlen(dd) >= 10 ? isoT((String(dd) + "T12:00").c_str()) / 86400 : 0; s.lg = up(e["strLeague"]); s.ok = true; }
}
