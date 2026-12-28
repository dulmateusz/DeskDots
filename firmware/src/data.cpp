// Pobieranie danych: pogoda i powietrze (Open-Meteo, bez klucza), kursy NBP
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
Weather* WX = nullptr; int wxi = 0; Loc LOCS[MAX_LOC]; int locN = 1; Air AIR[MAX_LOC]; static int airNext = 0; Fx fx;
static int wxNext = 0;
void parseLocs() {
  LOCS[0] = {cfg.city, cfg.lat, cfg.lon}; locN = 1; String s = cfg.locs;
  while (s.length() && locN < MAX_LOC) { int p = s.indexOf('|'); String it = p < 0 ? s : s.substring(0, p); s = p < 0 ? "" : s.substring(p + 1);
    int a = it.indexOf(';'), b = it.lastIndexOf(';'); if (a <= 0 || b <= a) continue;
    LOCS[locN].name = it.substring(0, a); LOCS[locN].lat = it.substring(a + 1, b).toFloat(); LOCS[locN].lon = it.substring(b + 1).toFloat(); WX[locN].ok = false; AIR[locN].ok = false; locN++; }
  if (wxi >= locN) wxi = 0;
}
static uint32_t lastWx = 0, lastAir = 0, lastFx = 0; static bool fWx = false, fAir = false, fFx = false;
void dataRefreshNow() { fWx = fAir = fFx = true; parseLocs(); wxNext = 0; }

static bool getJson(const String& url, JsonDocument& doc, JsonDocument* filter = nullptr) {
  WiFiClientSecure sc; HTTPClient http; sc.setInsecure(); sc.setHandshakeTimeout(12); bool https = url.startsWith("https");
  if (https) http.begin(sc, url); else http.begin(url);
  http.setTimeout(8000); int code = hGET(http, url.indexOf("air-quality") >= 0 ? "Powietrze" : url.indexOf("nbp") >= 0 ? "Kursy NBP" : url.indexOf("open-meteo") >= 0 ? "Pogoda" : "Odjazdy"); bool ok = false;
  if (code == 200) { DeserializationError e = filter ? hJson(http, doc, filter) : hJson(http, doc); ok = !e; if (e) devLog(2, "Dane", String("Nieczytelna odpowiedź serwera (") + e.c_str() + "): " + url.substring(0, 45)); }
  http.end(); return ok;
}
static String hhmm(const char* iso) { String s = iso ? iso : ""; int p = s.indexOf('T'); return p >= 0 ? s.substring(p + 1, p + 6) : "--:--"; }

static void fetchWeather(int li) {
  Weather& w = WX[li];
  String u = "http://api.open-meteo.com/v1/forecast?latitude=" + String(LOCS[li].lat, 4) + "&longitude=" + String(LOCS[li].lon, 4) +
    "&current=temperature_2m,apparent_temperature,uv_index,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m,surface_pressure,is_day,dew_point_2m"
    "&hourly=temperature_2m,precipitation_probability,surface_pressure,snowfall,weather_code,is_day&forecast_hours=25&minutely_15=precipitation,snowfall&forecast_minutely_15=12&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,daylight_duration,"
    "snowfall_sum,precipitation_probability_max,wind_speed_10m_max&forecast_days=7&timezone=auto";
  JsonDocument d; if (!getJson(u, d)) return;
  JsonObject c = d["current"]; w.t = c["temperature_2m"]; w.feel = c["apparent_temperature"] | w.t; w.uv = c["uv_index"] | 0.0f; w.hum = c["relative_humidity_2m"]; w.code = c["weather_code"]; w.wind = c["wind_speed_10m"];
  w.wdir = c["wind_direction_10m"]; w.gust = c["wind_gusts_10m"]; w.press = c["surface_pressure"]; w.day = (int)c["is_day"]; w.dew = c["dew_point_2m"];
  JsonArray ht = d["hourly"]["temperature_2m"], hp = d["hourly"]["precipitation_probability"], hs = d["hourly"]["surface_pressure"], hn = d["hourly"]["snowfall"];
  for (int i = 0; i < 13; i++) { w.hourly[i] = ht[i] | w.t; w.rain[i] = hp[i] | 0; w.hpress[i] = hs[i] | w.press; w.hsnow[i] = hn[i] | 0.0f; }
  JsonArray hc = d["hourly"]["weather_code"], hd = d["hourly"]["is_day"]; for (int i = 0; i < 25; i++) { w.h24[i] = ht[i] | w.t; w.r24[i] = hp[i] | 0; w.c24[i] = hc[i] | w.code; w.d24[i] = (hd[i] | 1) != 0; }
  JsonArray np = d["minutely_15"]["precipitation"], ns = d["minutely_15"]["snowfall"]; w.ncOk = np.size() >= 8; w.ncSnow = false; for (int i = 0; i < 12; i++) { w.nc[i] = np[i] | 0.0f; if ((ns[i] | 0.0f) > 0) w.ncSnow = true; } w.ncAt = millis(); w.ncT0 = time(nullptr) / 900 * 900;
  String h0 = d["hourly"]["time"][0] | ""; w.hour0 = h0.length() > 12 ? h0.substring(11, 13).toInt() : 0;
  JsonObject dl = d["daily"];
  for (int i = 0; i < 7; i++) { w.dcode[i] = dl["weather_code"][i] | 0; w.dmax[i] = dl["temperature_2m_max"][i] | 0.0f; w.dmin[i] = dl["temperature_2m_min"][i] | 0.0f;
    w.dsnow[i] = dl["snowfall_sum"][i] | 0.0f; w.dpp[i] = dl["precipitation_probability_max"][i] | 0; w.dwind[i] = dl["wind_speed_10m_max"][i] | 0.0f; }
  w.tmin = w.dmin[0]; w.tmax = w.dmax[0]; w.sunrise = hhmm(dl["sunrise"][0]); w.sunset = hhmm(dl["sunset"][0]); w.daylen = (int)(dl["daylight_duration"][0] | 0.0f);
  w.ok = true; w.met = false; w.at = millis();
}
static bool fetchAir(int li) { Air& a = AIR[li];
  String u = "http://air-quality-api.open-meteo.com/v1/air-quality?latitude=" + String(LOCS[li].lat, 4) + "&longitude=" + String(LOCS[li].lon, 4) + "&current=european_aqi,pm2_5,pm10";
  JsonDocument d; if (!getJson(u, d)) return false; a.aqi = d["current"]["european_aqi"] | 0; a.pm25 = d["current"]["pm2_5"] | 0.0f; a.pm10 = d["current"]["pm10"] | 0.0f; a.ok = true;
  return true;
}
static bool fetchFx() {
  JsonDocument f; f[0]["rates"][0]["code"] = true; f[0]["rates"][0]["mid"] = true;
  JsonDocument d; if (!getJson("https://api.nbp.pl/api/exchangerates/tables/A/last/2/?format=json", d, &f)) return false;
  String want[4]; int wn = 0; String l = cfg.fxList + ",";
  while (wn < 4 && l.length()) { int p = l.indexOf(','); String c = l.substring(0, p); c.trim(); c.toUpperCase(); l = l.substring(p + 1); if (c.length() == 3) want[wn++] = c; }
  fx.n = 0;
  for (int w = 0; w < wn; w++) { float now = 0, prev = 0;
    for (JsonObject r : d[1]["rates"].as<JsonArray>()) if (String((const char*)r["code"]) == want[w]) now = r["mid"];
    for (JsonObject r : d[0]["rates"].as<JsonArray>()) if (String((const char*)r["code"]) == want[w]) prev = r["mid"];
    if (now > 0) { fx.code[fx.n] = want[w]; fx.val[fx.n] = now; fx.prev[fx.n] = prev > 0 ? prev : now; fx.n++; } }
  fx.ok = fx.n > 0;
  return true;
}
static bool autoDone = false;
static void fetchAutoLoc() {          // przybliżone miejsce z adresu IP (ip-api.com, bez klucza)
  JsonDocument d; if (!getJson("http://ip-api.com/json/?fields=status,city,lat,lon", d)) return;
  if (String((const char*)(d["status"] | "")) != "success") return;
  cfg.city = d["city"] | cfg.city; cfg.lat = d["lat"] | cfg.lat; cfg.lon = d["lon"] | cfg.lon; saveSettings(); parseLocs();
}
// ---------- odjazdy na żywo: ZTM Gdańsk (Tristar, ckan2.multimediagdansk.pl) i ZKM Gdynia (Tristar, api.zdiz.gdynia.pl) ----------
// linie ZKM Gdynia: route_id → numer i rodzaj (t = trolejbus, b = autobus), z GTFS api.zdiz.gdynia.pl/pt/gdynia-gtfs.zip (14.12.2026)
static const char* GD_ROUTES = "10021:21:t,10022:22:t,10023:23:t,10024:24:t,10025:25:t,10026:26:t,10027:27:t,10028:28:t,10029:29:t,10030:30:t,10031:31:t,10032:32:t,10033:33:t,10034:34:t,10083:83:b,10084:84:b,10085:85:b,10086:86:b,10087:87:b,10102:102:b,10104:104:b,10105:105:b,10109:109:b,10114:114:b,10119:119:b,10121:121:b,10128:128:b,10133:133:b,10134:134:b,10135:135:b,10137:137:b,10140:140:b,10141:141:b,10144:144:b,10145:145:b,10146:146:b,10147:147:b,10150:150:b,10152:152:b,10153:153:b,10159:159:b,10160:160:b,10163:163:b,10165:165:b,10171:171:b,10173:173:b,10177:177:b,10180:180:b,10181:181:t,10182:182:b,10185:185:b,10187:187:b,10190:190:b,10191:191:b,10192:192:b,10193:193:b,10194:194:b,10196:196:b,10197:197:b,10198:198:b,10203:203:b,10204:204:b,10209:209:b,10244:244:b,10252:252:b,10265:265:b,10282:282:b,10287:287:b,10288:288:b,10410:N10:b,10420:N20:b,10430:N30:b,10440:N40:b,10465:N65:b,10494:N94:b,10602:J:b,10603:K:b,10605:R:b,10606:S:b,10608:X:b,10609:Z:b,10700:700:b,10704:700:b,10707:700:t,10710:710:t,10723:723:t,10740:740:b,10741:740:b,10742:740:t,10760:760:b,10770:770:b,10772:770:b";
static String gdLine(int id, bool& trol) { String k = "," + String(id) + ":"; String all = String(",") + GD_ROUTES; int p = all.indexOf(k); trol = false;
  if (p < 0) return String(id > 10000 ? id - 10000 : id); int a = p + k.length(), b = all.indexOf(':', a); trol = all[b + 1] == 't'; return all.substring(a, b); }
Deps deps;
static time_t isoUtc(const char* s) {   // "2026-12-14T21:49:12Z" → sekundy UTC
  if (!s || strlen(s) < 19) return 0; struct tm a = {}; a.tm_year = atoi(s) - 1900; a.tm_mon = atoi(s + 5) - 1; a.tm_mday = atoi(s + 8); a.tm_hour = atoi(s + 11); a.tm_min = atoi(s + 14); a.tm_sec = atoi(s + 17);
  int y = a.tm_year + 1900, m = a.tm_mon + 1; if (m <= 2) { y--; m += 12; } long days = 365L * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + a.tm_mday - 719469;
  return (time_t)days * 86400 + a.tm_hour * 3600 + a.tm_min * 60 + a.tm_sec; }
static void fetchStop(const String& first, Deps& deps) {
  int h = first.indexOf('#');
  deps.stop = first.substring(0, h < 0 ? first.length() : h); int pp = deps.stop.indexOf(" ("); if (pp > 0) deps.stop = deps.stop.substring(0, pp); deps.stop.toUpperCase();
  if (h < 0) { deps.ok = false; deps.note = "rozklad"; return; }                                     // stacja SKM/PKM – rozkład (jeszcze nie w urządzeniu)
  String ids = first.substring(h + 1) + ","; time_t nowUtc = time(nullptr);
  if (ids[0] == 'R') { String stn = ids.substring(1, ids.indexOf(','));            // stacja kolejowa – rozkład GTFS liczony na urządzeniu
    if (railDeps(stn, deps)) { deps.ok = true; deps.note = ""; deps.updated = millis(); } else { deps.ok = false; deps.n = 0; deps.note = "rozklad"; } return; }
  JsonDocument f; JsonObject fd = f["departures"].add<JsonObject>(); fd["routeShortName"] = true; fd["headsign"] = true; fd["estimatedTime"] = true; fd["status"] = true; fd["delayInSeconds"] = true;
  bool gdy = first.indexOf("ZKM Gdynia") >= 0; deps.n = 0;
  if (gdy) { struct tm lt; nowTm(&lt); int nowM = lt.tm_hour * 60 + lt.tm_min; JsonDocument g; JsonObject gd = g["delay"].add<JsonObject>(); gd["routeId"] = true; gd["headsign"] = true; gd["estimatedTime"] = true; gd["status"] = true;
    int c2 = 0; while (ids.length() && c2 < 6) { int c = ids.indexOf(','); String id = ids.substring(0, c); ids = ids.substring(c + 1); if (!id.length()) continue; c2++;
      JsonDocument doc; if (!getJson("https://api.zdiz.gdynia.pl/pt/delays?stopId=" + id, doc, &g)) continue;
      for (JsonObject o : doc["delay"].as<JsonArray>()) { if (deps.n >= 12) break; const char* et = o["estimatedTime"] | ""; if (strlen(et) < 5) continue;
        int mins = atoi(et) * 60 + atoi(et + 3) - nowM; if (mins < -720) mins += 1440; if (mins < 0 || mins > 90) continue;
        bool trol; Dep& d = deps.d[deps.n++]; d.line = gdLine(o["routeId"] | 0, trol); if (trol) d.line = "T" + d.line;   // „T” = trolejbus (inny kolor)
        String hs = o["headsign"] | ""; int sp = hs.lastIndexOf(' '); if (sp > 0 && isdigit(hs[sp + 1])) hs = hs.substring(0, sp); hs.toUpperCase(); d.dest = hs;   // bez numeru słupka
        d.at = time(nullptr) + mins * 60; d.rt = !strcmp(o["status"] | "", "REALTIME"); } }
    ids = ""; }
  int cnt = 0; while (ids.length() && cnt < 6) { int c = ids.indexOf(','); String id = ids.substring(0, c); ids = ids.substring(c + 1); if (!id.length()) continue; cnt++;
    JsonDocument doc; if (!getJson("https://ckan2.multimediagdansk.pl/departures?stopId=" + id, doc, &f)) continue;
    for (JsonObject o : doc["departures"].as<JsonArray>()) { if (deps.n >= 12) break; time_t et = isoUtc(o["estimatedTime"] | ""); int mins = et ? (int)((et - nowUtc) / 60) : -1; if (mins < 0 || mins > 90) continue;
      Dep& d = deps.d[deps.n++]; d.line = o["routeShortName"] | "?"; d.dest = o["headsign"] | ""; d.dest.toUpperCase(); d.at = et; d.rt = !strcmp(o["status"] | "", "REALTIME"); d.delay = o["delayInSeconds"] | 0; } }
  for (int i = 0; i < deps.n; i++) for (int j = i + 1; j < deps.n; j++) if (deps.d[j].at < deps.d[i].at) { Dep t = deps.d[i]; deps.d[i] = deps.d[j]; deps.d[j] = t; }
  deps.ok = true; deps.note = ""; deps.updated = millis();
}
Deps deps2;
static void fetchDeps() {
  JsonDocument x; deserializeJson(x, cfg.extra); String st = x["depStops"] | ""; if (!st.length()) { deps.ok = false; deps2.ok = false; return; }
  int p = st.indexOf('|'); fetchStop(p < 0 ? st : st.substring(0, p), deps);
  if (p > 0 && (onList()).indexOf(",t_two") >= 0) { String r = st.substring(p + 1); int q = r.indexOf('|'); fetchStop(q < 0 ? r : r.substring(0, q), deps2); } else deps2.ok = false;
}
static uint32_t lastDepOk = 0;
void dataAges(JsonDocument& d) { uint32_t m = millis(); auto ag = [&](uint32_t t) { return t ? (long)((m - t) / 1000) : -1L; };
  d["wxAgo"] = ag(WX[0].ok ? (lastWx ? lastWx : m) : 0); d["wxMet"] = WX[0].ok && WX[0].met; d["fxAgo"] = fx.ok ? ag(lastFx) : -1; d["airAgo"] = AIR[0].ok ? ag(lastAir) : -1; d["depAgo"] = deps.ok ? ag(deps.updated) : -1; }
void dataLoop() {
  if (netState != NS_OK || WiFi.status() != WL_CONNECTED) return;
  uint32_t m = millis(); metLoop();
  planesLoop(); finLoop();   // własne harmonogramy, każdy robi co najwyżej jedno zapytanie na raz
  if (cfg.autoLoc && !autoDone) { autoDone = true; fetchAutoLoc(); dataRefreshNow(); return; }
  if (fWx || !lastWx || m - lastWx > 10 * 60000UL) { static bool bad = false; uint32_t a0 = WX[wxNext].at; fetchWeather(wxNext); if (WX[wxNext].at == a0) { bad = true; metStart(wxNext); } if (++wxNext >= locN) { wxNext = 0; lastWx = bad ? m - 9 * 60000UL : m; bad = false; fWx = false; } return; }   // po błędzie ponów za minutę
  if (fAir || !lastAir || m - lastAir > 30 * 60000UL) { static bool bad = false; if (!fetchAir(airNext)) bad = true; if (++airNext >= locN) { airNext = 0; lastAir = bad ? m - 29 * 60000UL : m; bad = false; fAir = false; } return; }   // kolejno wszystkie miejsca
  if (fFx || !lastFx || m - lastFx > 60 * 60000UL) { lastFx = m; fFx = false; if (!fetchFx()) lastFx = m - 59 * 60000UL; return; }
  static uint32_t lastDep = 0; auto depOn = [] { String o = onList(); for (int i = 0; i < SCREEN_COUNT; i++) { const Screen& q = SCREENS[i]; if (strcmp(q.grp, "trans") || !strncmp(q.id, "t_pl", 4) || !strcmp(q.id, "t_bike") || !strcmp(q.id, "t_alert")) continue; if (o.indexOf(String(",") + q.id + ",") >= 0) return true; } return o.indexOf(",x_m") >= 0 || o.indexOf(",x_com") >= 0 || o.indexOf(",x_cust") >= 0; };
  if (ts.synced && (!lastDep || m - lastDep > (standbyActive() ? 600000UL : 30000UL)) && depOn()) { lastDep = m; fetchDeps(); return; }
}
