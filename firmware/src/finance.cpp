// Rynki: Yahoo Finance (akcje, WIG20, kryptowaluty, metale – bez klucza), NBP (złoto, kursy z 30 dni, stopy procentowe)
// Jedno zapytanie na wywołanie finLoop(), przerwa 2 s między zapytaniami; pełny obieg co 15 min (stopy co 6 h).
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
Mkt* mktP = nullptr;

static JsonDocument& XF() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
static int split(String s, String* out, int mx) { int n = 0; s += ","; while (s.length() && n < mx) { int p = s.indexOf(','); String c = s.substring(0, p); c.trim(); c.toUpperCase(); s = s.substring(p + 1); if (c.length()) out[n++] = c; } return n; }
static bool wants(const char* pre) { String on = onList(); return on.indexOf(String(",") + pre) >= 0 || on.indexOf(",x_") >= 0; }   // dashboardy mogą mieć widżety finansowe

static bool getDoc(const String& url, JsonDocument& doc, JsonDocument* filter) {
  WiFiClientSecure sc; HTTPClient http; sc.setInsecure(); sc.setHandshakeTimeout(12); http.begin(sc, url); http.setUserAgent("Mozilla/5.0 (DeskDots)"); http.setTimeout(9000);
  int code = hGET(http, "Finanse"); bool ok = false;
  if (code == 200) { DeserializationError e = filter ? hJson(http, doc, filter) : hJson(http, doc); ok = !e; }
  http.end(); return ok;
}
// Yahoo: cena, poprzednie zamknięcie i przebieg (do 40 punktów)
static bool yahoo(const String& sym, const char* range, const char* intv, Quote& q, float mul = 1, bool hist = true) {
  JsonDocument f; JsonObject r = f["chart"]["result"].add<JsonObject>(); r["meta"]["regularMarketPrice"] = true; r["meta"]["chartPreviousClose"] = true;
  if (hist) r["indicators"]["quote"][0]["close"] = true;
  JsonDocument d; String u = "https://query1.finance.yahoo.com/v8/finance/chart/" + sym + "?range=" + range + "&interval=" + intv;
  if (!getDoc(u, d, &f)) return false;
  JsonObject m = d["chart"]["result"][0]["meta"]; float v = m["regularMarketPrice"] | 0.0f; if (v <= 0) return false;
  q.v = v * mul; q.prev = (m["chartPreviousClose"] | v) * mul;
  if (hist) { JsonArray c = d["chart"]["result"][0]["indicators"]["quote"][0]["close"]; static float* tmp = psArr<float>(400); int n = 0;
    for (JsonVariant x : c) { if (n >= 400) break; if (!x.isNull()) tmp[n++] = x.as<float>() * mul; }
    if (!strcmp(range, "1mo") && n >= 2) q.prev = tmp[n - 2];                  // dzienne świece: zmiana = ostatnie vs poprzednie zamknięcie
    int k = min(n, 40); for (int i = 0; i < k; i++) q.h[i] = tmp[n <= 40 ? i : (long)i * (n - 1) / 39]; q.hn = k; }
  q.ok = true; return true;
}
static String stkSym(const String& s) { if (s.endsWith(".US")) return s.substring(0, s.length() - 3); if (s.indexOf('.') >= 0 || s.indexOf('=') >= 0 || s.startsWith("^")) return s; return s + ".WA"; }
static const char* HEAT[12] = {"PKO","PZU","PKN","KGH","PEO","CDR","ALE","LPP","DNP","SPL","MBK","CPS"};
static const float OZ = 31.1035f;

static void nbpGold(Quote& q) {
  JsonDocument d; if (!getDoc("https://api.nbp.pl/api/cenyzlota/last/30/?format=json", d, nullptr)) return; JsonArray a = d.as<JsonArray>(); int n = a.size(); if (n < 2) return;
  q.v = a[n - 1]["cena"] | 0.0f; q.prev = a[n - 2]["cena"] | q.v; q.hn = min(n, 30); for (int i = 0; i < q.hn; i++) q.h[i] = a[n - q.hn + i]["cena"] | q.v; q.ok = q.v > 0;
}
static void nbpFxHist(int i) {
  if (i >= fx.n) return; JsonDocument f; f["rates"][0]["mid"] = true; JsonDocument d;
  if (!getDoc("https://api.nbp.pl/api/exchangerates/rates/A/" + fx.code[i] + "/last/30/?format=json", d, &f)) return;
  JsonArray r = d["rates"]; int n = min((int)r.size(), 30); for (int k = 0; k < n; k++) mkt.fxH[i][k] = r[k]["mid"] | 0.0f; mkt.fxHN[i] = n;
}
static void nbpRates() {   // static.nbp.pl/dane/stopy/stopy_procentowe.xml – mały plik, szukamy atrybutów po id
  WiFiClientSecure sc; HTTPClient http; sc.setInsecure(); sc.setHandshakeTimeout(12); http.begin(sc, "https://static.nbp.pl/dane/stopy/stopy_procentowe.xml"); http.setTimeout(9000);
  if (hGET(http, "Kursy NBP") != 200) { http.end(); return; } String x = http.getString(); http.end();
  auto val = [&](const char* id, String* from) { int p = x.indexOf(String("id=\"") + id + "\""); if (p < 0) return 0.0f; int a = x.indexOf("oprocentowanie=\"", p); if (a < 0) return 0.0f; a += 16;
    String v = x.substring(a, x.indexOf('"', a)); v.replace(',', '.'); if (from) { int b = x.indexOf("obowiazuje_od=\"", p); if (b > 0) *from = x.substring(b + 15, b + 25); } return v.toFloat(); };
  mkt.ref = val("ref", &mkt.refFrom); mkt.lom = val("lom", nullptr); mkt.dep = val("dep", nullptr); mkt.ratesOk = mkt.ref > 0;
}

// lista zadań jednego obiegu
static int job = -1; static uint32_t cycleAt = 0, nextAt = 0, ratesAt = 0;
void finLoop() {
  if (!ts.synced) return; uint32_t m = millis();
  if (job < 0) { if (cycleAt && m - cycleAt < 15 * 60000UL) return; if (!wants("f_") && !wants("x_fin")) return; job = 0; cycleAt = m; }
  if (m < nextAt) return; nextAt = m + 2000;
  JsonDocument& X = XF(); String S[6];
  // 0: USD/PLN, 1: WIG20, 2–7: akcje, 8–10: krypto, 11–14: metale, 15–26: mapa WIG20, 27–30: kursy 30 dni, 31: stopy
  int j = job++;
  if (j == 0) { Quote q; if (yahoo("USDPLN=X", "1d", "1d", q, 1, false)) mkt.usd = q.v; else if (!mkt.usd) mkt.usd = 4.0f; return; }
  if (j == 1) { mkt.wig.sym = "WIG20"; yahoo("WIG20.WA", "1d", "15m", mkt.wig); return; }
  if (j >= 2 && j < 8) { int n = split(cfg.stk, S, 6); mkt.stkN = n; int i = j - 2; if (i < n) { mkt.stk[i].sym = S[i]; yahoo(stkSym(S[i]), "1d", "15m", mkt.stk[i]); } return; }
  if (j >= 8 && j < 11) { int n = split(X["crList"] | "BTC,ETH,SOL", S, 3); mkt.crN = n; int i = j - 8; if (i < n) { mkt.cr[i].sym = S[i];
      if (yahoo(S[i] + "-USD", "1mo", "1d", mkt.cr[i], mkt.usd) && i == 0 && mkt.cr[0].hn >= 8) { Quote& c = mkt.cr[0]; mkt.wk = (c.h[c.hn - 1] - c.h[c.hn - 8]) / c.h[c.hn - 8] * 100; } } return; }
  if (j >= 11 && j < 15) { int n = split(X["metList"] | "XAU,XAG", S, 4); mkt.metN = n; int i = j - 11; if (i >= n) return; Quote& q = mkt.met[i]; q.sym = S[i];
    if (S[i] == "XAU") nbpGold(q);
    else { const char* y = S[i] == "XAG" ? "SI=F" : S[i] == "XPT" ? "PL=F" : S[i] == "XPD" ? "PA=F" : nullptr; String sym = y ? String(y) : S[i];
      if (!y) sym.replace(".F", "=F"); yahoo(sym, "1mo", "1d", q, y ? mkt.usd / OZ : 1); } return; }
  if (j >= 15 && j < 27) { if (!wants("f_heat")) { job = 27; nextAt = 0; return; } int i = j - 15; mkt.heat[i].sym = HEAT[i]; yahoo(String(HEAT[i]) + ".WA", "1d", "1d", mkt.heat[i], 1, false); mkt.heatN = max(mkt.heatN, i + 1); return; }
  if (j >= 27 && j < 31) { nbpFxHist(j - 27); return; }
  if (j == 31) { if (!ratesAt || m - ratesAt > 6 * 3600000UL || !mkt.ratesOk) { ratesAt = m; nbpRates(); } mkt.at = m; job = -1; return; }
}

// portfel: linie „SYMBOL ILOŚĆ”, np. CDR 10, BTC 0.05, XAU 20 (gramy), EUR 500, PLN 2000
float portfolioValue(float* dayChg) {
  String p = XF()["portf"] | ""; float tot = 0, prev = 0; p += "\n";
  while (p.length()) { int e = p.indexOf('\n'); String l = p.substring(0, e); p = p.substring(e + 1); l.trim(); l.toUpperCase(); l.replace(',', '.'); int sp = l.indexOf(' '); if (sp < 1) continue;
    String s = l.substring(0, sp); float q = l.substring(sp + 1).toFloat(); if (q == 0) continue; float v = 0, v0 = 0;
    if (s == "PLN") v = v0 = 1;
    for (int i = 0; i < fx.n && !v; i++) if (fx.code[i] == s) { v = fx.val[i]; v0 = fx.prev[i]; }
    if (s == "USD" && !v) v = v0 = mkt.usd;
    for (int i = 0; i < mkt.stkN && !v; i++) if (mkt.stk[i].sym == s && mkt.stk[i].ok) { v = mkt.stk[i].v; v0 = mkt.stk[i].prev; }
    for (int i = 0; i < mkt.crN && !v; i++) if (mkt.cr[i].sym == s && mkt.cr[i].ok) { v = mkt.cr[i].v; v0 = mkt.cr[i].prev; }
    for (int i = 0; i < mkt.metN && !v; i++) if (mkt.met[i].sym == s && mkt.met[i].ok) { v = mkt.met[i].v; v0 = mkt.met[i].prev; }
    for (int i = 0; i < mkt.heatN && !v; i++) if (mkt.heat[i].sym == s && mkt.heat[i].ok) { v = mkt.heat[i].v; v0 = mkt.heat[i].prev; }
    tot += q * v; prev += q * v0; }
  if (dayChg) *dayChg = prev > 0 ? (tot - prev) / prev * 100 : 0; return tot;
}

// ---------- samoloty: sieci ADS-B adsb.fi i adsb.lol (bez klucza) albo własny odbiornik (readsb / dump1090 / tar1090 – aircraft.json) ----------
Planes planes;
static float hav(float la1, float lo1, float la2, float lo2) { float r = PI / 180, a = sinf((la2 - la1) * r / 2), b = sinf((lo2 - lo1) * r / 2);
  float h = a * a + cosf(la1 * r) * cosf(la2 * r) * b * b; return 2 * 6371 * asinf(sqrtf(min(1.0f, h))); }
static float brg(float la1, float lo1, float la2, float lo2) { float r = PI / 180, y = sinf((lo2 - lo1) * r) * cosf(la2 * r), x = cosf(la1 * r) * sinf(la2 * r) - sinf(la1 * r) * cosf(la2 * r) * cosf((lo2 - lo1) * r);
  float b = atan2f(y, x) / r; return b < 0 ? b + 360 : b; }
// trasa lotu z adsbdb.com – tylko gdy pasuje do położenia samolotu (baza bywa nieaktualna)
static void route(Plane& p, float la, float lo) {
  static String lastCs, lastRt; static float o1 = 0, o2 = 0, t1 = 0, t2 = 0; auto prog = [&]() { float a = hav(o1, o2, la, lo), b = hav(la, lo, t1, t2); planes.prog = a + b > 1 ? a / (a + b) : -1; }; if (p.cs == lastCs) { p.route = lastRt; if (lastRt.length()) prog(); return; } lastCs = p.cs; lastRt = ""; planes.prog = -1;
  JsonDocument f; JsonObject fr = f["response"]["flightroute"].to<JsonObject>(); for (const char* e : {"origin","destination"}) { fr[e]["iata_code"] = true; fr[e]["municipality"] = true; fr[e]["latitude"] = true; fr[e]["longitude"] = true; }
  fr["airline"]["name"] = true; JsonDocument d; if (!getDoc("https://api.adsbdb.com/v0/callsign/" + p.cs, d, &f)) return;
  JsonObject o = d["response"]["flightroute"]["origin"], t = d["response"]["flightroute"]["destination"]; if (o.isNull() || t.isNull()) return;
  float od = hav(o["latitude"], o["longitude"], t["latitude"], t["longitude"]), a = hav(o["latitude"], o["longitude"], la, lo), b = hav(la, lo, t["latitude"], t["longitude"]);
  if (a + b > od * 1.15f + 150) return;   // samolot nie leży po drodze – trasa w bazie jest nieaktualna
  String c1 = o["municipality"] | "", c2 = t["municipality"] | ""; lastRt = String((const char*)(o["iata_code"] | "")) + "-" + String((const char*)(t["iata_code"] | "")) + "|" + c1 + " - " + c2 + "|" + String((const char*)(d["response"]["flightroute"]["airline"]["name"] | ""));
  lastRt.toUpperCase(); p.route = lastRt; o1 = o["latitude"]; o2 = o["longitude"]; t1 = t["latitude"]; t2 = t["longitude"]; prog();
}
void planesLoop() {
  static uint32_t last = 0; uint32_t m = millis(); String on = onList();
  if (on.indexOf(",t_pl") < 0) return; if (last && m - last < (standbyActive() ? 600000UL : 30000UL)) return; last = m;
  JsonDocument& X = XF(); int r = X["plR"] | 40; r = constrain(r, 3, 100); String url = X["plUrl"] | ""; bool local = url.length() > 0;
  JsonDocument f; JsonObject a = f[local ? "aircraft" : "ac"].add<JsonObject>(); for (const char* k : {"flight","t","r","alt_baro","gs","track","lat","lon"}) a[k] = true;
  JsonDocument d; bool ok;
  if (local) { HTTPClient http; http.begin(url); http.setTimeout(5000); ok = hGET(http, "Samoloty") == 200 && !hJson(http, d, &f); http.end(); }
  else { static bool alt = false; String la = String(cfg.lat, 4), lo = String(cfg.lon, 4), nm = String((int)ceilf(r / 1.852f)); ok = false;   // adsb.fi, a gdy nie odpowiada – adsb.lol (zostajemy przy tym, które działa)
    for (int k = 0; k < 2 && !ok; k++) { d.clear(); ok = getDoc(alt ? "https://api.adsb.lol/v2/point/" + la + "/" + lo + "/" + nm : "https://opendata.adsb.fi/api/v3/lat/" + la + "/lon/" + lo + "/dist/" + nm, d, &f); if (ok) ok = d["ac"].is<JsonArray>(); if (!ok) alt = !alt; } }
  if (!ok) { if (m - planes.at > 120000UL) planes.ok = false; return; }
  Plane best[8]; int n = 0; float bla = 0, blo = 0;
  for (JsonObject o : d[local ? "aircraft" : "ac"].as<JsonArray>()) { if (!o["alt_baro"].is<int>() || o["lat"].isNull()) continue;   // „ground” = na ziemi
    int alt = o["alt_baro"]; if (alt < 300) continue; float la = o["lat"], lo = o["lon"]; Plane p; p.dist = hav(cfg.lat, cfg.lon, la, lo); if (p.dist > r) continue;
    p.cs = o["flight"] | ""; p.cs.trim(); p.type = o["t"] | ""; p.reg = o["r"] | ""; if (!p.cs.length()) p.cs = p.reg.length() ? p.reg : String("?");
    p.alt = lroundf(alt * 0.3048f); p.spd = lroundf((o["gs"] | 0.0f) * 1.852f); p.trk = lroundf(o["track"] | 0.0f); p.brg = brg(cfg.lat, cfg.lon, la, lo);
    { static uint32_t* seen = nullptr; if (!seen) seen = psArr<uint32_t>(600); struct tm z; if (nowTm(&z)) { if (planes.day != z.tm_yday) { planes.day = z.tm_yday; planes.today = 0; memset(planes.hr, 0, sizeof planes.hr); for (int i = 0; i < 3; i++) planes.rc[i] = ""; }
        float v[3] = {p.dist, (float)p.alt, (float)p.spd}; for (int i = 0; i < 3; i++) if (!planes.rc[i].length() || (i ? v[i] > planes.rv[i] : v[i] < planes.rv[i])) { planes.rc[i] = p.cs; planes.rv[i] = v[i]; }   // rekordy dnia: najbliżej, najwyżej, najszybciej

        uint32_t h = 5381; for (char c : p.cs) h = h * 33 + c; bool k = false; for (int i = 0; i < min(planes.today, 600) && !k; i++) k = seen[i] == h; if (!k) { if (planes.today < 600) seen[planes.today] = h; planes.today++; planes.hr[z.tm_hour]++; } } }
    if (n == 8 && p.dist >= best[7].dist) continue; int k = n < 8 ? n++ : 7; best[k] = p; if (k == 0 || p.dist < best[0].dist) { bla = la; blo = lo; }
    for (int i = k; i > 0 && best[i].dist < best[i - 1].dist; i--) { Plane tmp = best[i]; best[i] = best[i - 1]; best[i - 1] = tmp; } }
  if (n && best[0].cs != "?") route(best[0], bla, blo);
  for (int i = 0; i < n; i++) planes.p[i] = best[i]; planes.n = n; planes.ok = true; planes.at = m;
}
