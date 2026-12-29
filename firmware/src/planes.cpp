// Samoloty (ADS-B), trasy, lotnisko i jego pogoda (METAR). Pobieranie w zadaniu w tle, wynik przejmuje pętla główna.
// Źródła: FlyItalyADSB (darmowy klucz użytkownika; dane CC BY-SA 4.0), adsb.fi, adsb.lol, własny odbiornik; trasy adsbdb.com; METAR aviationweather.gov.
#include "app.h"
#include "lotniska.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
Planes planes; Metar metar; const Apt* apt = nullptr;
static const Apt APT[] = {{"GDN","EPGD","GDAŃSK",54.3776,18.4662,149,11},{"WAW","EPWA","WARSZAWA",52.1657,20.9671,110,0},{"WMI","EPMO","MODLIN",52.4511,20.6518,104,8},{"KRK","EPKK","KRAKÓW",50.0777,19.7848,241,7},{"KTW","EPKT","KATOWICE",50.4743,19.0800,303,0},{"WRO","EPWR","WROCŁAW",51.1027,16.8858,123,11},{"POZ","EPPO","POZNAŃ",52.4210,16.8263,94,10},{"RZE","EPRZ","RZESZÓW",50.1100,22.0190,211,9},{"SZZ","EPSC","SZCZECIN",53.5847,14.9022,47,13},{"LUZ","EPLB","LUBLIN",51.2403,22.7133,203,0},{"BZG","EPBY","BYDGOSZCZ",53.0968,17.9777,72,8},{"LCJ","EPLL","ŁÓDŹ",51.7219,19.3981,184,7},{"SZY","EPSY","OLSZTYN-MAZURY",53.4819,20.9377,142,1},{"RDO","EPRA","RADOM",51.3892,21.2133,186,7}};
static JsonDocument& XP() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
float plHav(float la1, float lo1, float la2, float lo2) { float r = PI / 180, a = sinf((la2 - la1) * r / 2), b = sinf((lo2 - lo1) * r / 2);
  float h = a * a + cosf(la1 * r) * cosf(la2 * r) * b * b; return 2 * 6371 * asinf(sqrtf(min(1.0f, h))); }
float plBrg(float la1, float lo1, float la2, float lo2) { float r = PI / 180, y = sinf((lo2 - lo1) * r) * cosf(la2 * r), x = cosf(la1 * r) * sinf(la2 * r) - sinf(la1 * r) * cosf(la2 * r) * cosf((lo2 - lo1) * r);
  float b = atan2f(y, x) / r; return b < 0 ? b + 360 : b; }
static float angd(float a, float b) { float d = fabsf(fmodf(a - b + 540, 360) - 180); return d; }
void plHome(float& la, float& lo) {   // dokładne miejsce domu z ustawień samolotów, a gdy go nie ma – główne miejsce pogody
  auto num = [](JsonVariant v) { return v.is<const char*>() ? (float)atof(v.as<const char*>()) : v | 0.0f; }; la = num(XP()["plLat"]); lo = num(XP()["plLon"]); if (fabsf(la) < .01f || fabsf(la) > 89 || fabsf(lo) > 180) { la = cfg.lat; lo = cfg.lon; } }
static const Apt* pickApt(float la, float lo) { String s = XP()["plAp"] | ""; const Apt* b = nullptr; float bd = 1e9; for (auto& a : APT) { if (s == a.c) return &a; float d = plHav(la, lo, a.la, a.lo); if (d < bd) { bd = d; b = &a; } } return bd < 150 ? b : nullptr; }

// pamięć lotów: trasa (pytana raz), ślad i stan względem lotniska
struct Fl { String cs, route, fr, to; bool done = false, has = false, ld = false, dp = false; float o1 = 0, o2 = 0, t1 = 0, t2 = 0, tla[6] = {0}, tlo[6] = {0}, ad = 999; uint8_t tn = 0; int alt = 0; char st = 0; uint32_t at = 0; };
enum { FLN = 48, PN = 24 };
static Fl* FL = nullptr; static Plane* TP = nullptr;
static Fl& fl(const String& cs, uint32_t m) { int o = 0; for (int i = 0; i < FLN; i++) { if (FL[i].cs == cs) return FL[i]; if (!FL[i].cs.length() || (FL[o].cs.length() && FL[i].at < FL[o].at)) o = i; } FL[o] = Fl(); FL[o].cs = cs; FL[o].at = m; return FL[o]; }
static struct { float la, lo; int r, ask; String url, key; const Apt* a; bool wantM; } J;
static volatile bool run = false, rdy = false; static bool good = false, mGood = false; static int tn = 0; static Metar M2; static uint32_t t0 = 0; static const char* srcN = "";

static bool getJ(const String& u, const String& key, const char* lab, JsonDocument& d, JsonDocument* f) {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); if (u.startsWith("https")) h.begin(sc, u); else h.begin(u); h.setUserAgent("DeskDots/1.0 (github.com/dulmateusz/DeskDots)"); h.setTimeout(9000); if (key.length()) h.addHeader("X-Api-Key", key);
  int c; if (lab) c = hGET(h, lab); else { h.useHTTP10(true); c = h.GET(); }   // bez nazwy: 404 jest normalną odpowiedzią (nieznana trasa)
  bool ok = c == 200 && !hJson(h, d, f); h.end(); return ok; }
static void askRoute(Fl& q) {   // trasa z adsbdb.com
  q.done = true; JsonDocument f; JsonObject fr = f["response"]["flightroute"].to<JsonObject>(); for (const char* e : {"origin","destination"}) for (const char* k : {"iata_code","municipality","latitude","longitude"}) fr[e][k] = true; fr["airline"]["name"] = true;
  JsonDocument d; if (!getJ("https://api.adsbdb.com/v0/callsign/" + q.cs, "", nullptr, d, &f)) return; JsonObject x = d["response"]["flightroute"], o = x["origin"], t = x["destination"]; if (o.isNull() || t.isNull()) return;
  q.fr = o["iata_code"] | ""; q.to = t["iata_code"] | ""; q.o1 = o["latitude"]; q.o2 = o["longitude"]; q.t1 = t["latitude"]; q.t2 = t["longitude"]; q.has = true;
  q.route = q.fr + "-" + q.to + "|" + (const char*)(o["municipality"] | "") + " - " + (const char*)(t["municipality"] | "") + "|" + (const char*)(x["airline"]["name"] | ""); q.route.toUpperCase(); }
static void setRoute(Plane& p, Fl& q, const char* f2, const char* t2) {
  p.route = ""; p.prog = p.togo = -1; if (q.has) { float od = plHav(q.o1, q.o2, q.t1, q.t2), a = plHav(q.o1, q.o2, p.la, p.lo), b = plHav(p.la, p.lo, q.t1, q.t2);
    if (a + b <= od * 1.15f + 150 && (!f2[0] || (q.fr == f2 && q.to == t2))) { p.route = q.route; p.prog = a + b > 1 ? a / (a + b) : -1; p.togo = b; p.fr = q.fr; p.to = q.to; return; } }   // samolot leży po drodze
  if (f2[0] && t2[0]) { p.fr = f2; p.to = t2; String al = q.has ? q.route.substring(q.route.lastIndexOf('|') + 1) : String(""); const ApG *A = apFind(f2), *B = apFind(t2);   // trasa z obserwacji FlyItalyADSB; położenie lotnisk z własnej tabeli
    if (B) p.togo = plHav(p.la, p.lo, B->la / 100.0f, B->lo / 100.0f); if (A && B) { float a = plHav(A->la / 100.0f, A->lo / 100.0f, p.la, p.lo); if (a + p.togo > 1) p.prog = a / (a + p.togo); }
    p.route = p.fr + "-" + p.to + "|" + (A ? A->n : f2) + " - " + (B ? B->n : t2) + "|" + al; } }
static void getMetar() { JsonDocument f; JsonObject o = f.add<JsonObject>(); for (const char* k : {"temp","altim","rawOb","wxString","obsTime"}) o[k] = true; o["clouds"].add<JsonObject>()["cover"] = true; o["clouds"][0]["base"] = true;
  JsonDocument d; mGood = getJ(String("https://aviationweather.gov/api/data/metar?format=json&ids=") + J.a->ic, "", "Lotnisko", d, &f); JsonObject x = d[0]; if (!mGood || x.isNull()) { mGood = false; return; }
  M2 = Metar(); M2.t = lroundf(x["temp"] | 0.0f); M2.q = lroundf(x["altim"] | 0.0f); M2.sky = x["wxString"] | ""; M2.ceil = -1; for (JsonObject c : x["clouds"].as<JsonArray>()) { String v = c["cover"] | ""; if ((v == "BKN" || v == "OVC" || v == "VV") && !c["base"].isNull()) { M2.ceil = lroundf((c["base"] | 0) * .3048f / 10) * 10; break; } }
  String r = String(x["rawOb"] | "") + " "; M2.vis = r.indexOf("CAVOK") > 0 ? 10000 : -1; int i = 0; while (i < (int)r.length()) { int e = r.indexOf(' ', i); String w = r.substring(i, e); i = e + 1; if (w == "TEMPO" || w == "BECMG" || w == "NOSIG" || w == "RMK") break; float k = w.endsWith("KT") ? .5144f : w.endsWith("MPS") ? 1 : 0;
    if (k > 0 && w.length() >= 7) { M2.wd = w.startsWith("VRB") ? -1 : w.substring(0, 3).toInt(); M2.ws = lroundf(w.substring(3, 5).toInt() * k); int g = w.indexOf('G'); M2.wg = g > 0 ? (int)lroundf(w.substring(g + 1, g + 3).toInt() * k) : 0; }
    else if (w.length() == 4 && isdigit(w[0]) && isdigit(w[1]) && isdigit(w[2]) && isdigit(w[3])) M2.vis = w == "9999" ? 10000 : w.toInt(); }
  M2.ok = true; }
static void job(void*) {
  uint32_t m = millis(); JsonDocument f; bool local = J.url.length(); JsonObject a = f[local ? "aircraft" : "ac"].add<JsonObject>(); for (const char* k : {"flight","t","r","alt_baro","gs","track","lat","lon","baro_rate","geom_rate"}) a[k] = true; a["route"]["from_iata"] = true; a["route"]["to_iata"] = true;
  JsonDocument d; good = false; tn = 0; static bool alt = false; String la = String(J.la, 2), lo = String(J.lo, 2), nm = String((int)ceilf((J.ask + 1) / 1.852f));   // do serwisów wysyłamy położenie z dokładnością ok. 1 km, resztę liczy urządzenie
  if (local) { good = getJ(J.url, "", "Samoloty", d, &f) && d["aircraft"].is<JsonArray>(); srcN = "odbiornik"; }
  else { if (J.key.length()) { good = getJ("https://api.flyitalyadsb.com/v2/lat/" + la + "/lon/" + lo + "/dist/" + String(J.ask + 1) + "?with=route&fields=flight,r,t,lat,lon,alt_baro,gs,track,baro_rate", J.key, "FlyItalyADSB", d, &f) && d["ac"].is<JsonArray>(); srcN = "FlyItalyADSB"; }
    for (int k = 0; k < 2 && !good; k++) { d.clear(); good = getJ(alt ? "https://api.adsb.lol/v2/point/" + la + "/" + lo + "/" + nm : "https://opendata.adsb.fi/api/v3/lat/" + la + "/lon/" + lo + "/dist/" + nm, "", "Samoloty", d, &f) && d["ac"].is<JsonArray>(); srcN = alt ? "adsb.lol" : "adsb.fi"; if (!good) alt = !alt; } }
  if (good) { int left = 3; for (JsonObject o : d[local ? "aircraft" : "ac"].as<JsonArray>()) { if (o["lat"].isNull() || !o["alt_baro"].is<int>()) continue; int ft = o["alt_baro"]; if (ft < 300) continue;
      Plane p; p.la = o["lat"]; p.lo = o["lon"]; p.dist = plHav(J.la, J.lo, p.la, p.lo); p.adist = J.a ? plHav(J.a->la, J.a->lo, p.la, p.lo) : 999; if (p.dist > J.r && p.adist > 70) continue;
      p.cs = o["flight"] | ""; p.cs.trim(); p.type = o["t"] | ""; p.reg = o["r"] | ""; if (!p.cs.length()) p.cs = p.reg.length() ? p.reg : String("?"); if (p.type == "TWR" || p.type == "GND") continue;
      p.alt = lroundf(ft * .3048f); p.spd = lroundf((o["gs"] | 0.0f) * 1.852f); p.trk = lroundf(o["track"] | 0.0f); p.brg = plBrg(J.la, J.lo, p.la, p.lo); p.vs = lroundf((o["baro_rate"].isNull() ? o["geom_rate"] | 0.0f : o["baro_rate"] | 0.0f) * .0508f); p.fr = o["route"]["from_iata"] | ""; p.to = o["route"]["to_iata"] | "";   // vs w 0,1 m/s
      if (tn == PN && p.dist >= TP[PN - 1].dist) continue; int k = tn < PN ? tn++ : PN - 1; TP[k] = p; for (int i = k; i > 0 && TP[i].dist < TP[i - 1].dist; i--) std::swap(TP[i], TP[i - 1]); }
    for (int i = 0; i < tn; i++) { Plane& p = TP[i]; Fl& q = fl(p.cs, m); if (!q.done && left && p.cs != "?" && p.cs != p.reg && (p.dist <= J.r || p.adist < 40)) { left--; askRoute(q); } String f2 = p.fr, t2 = p.to; p.fr = p.to = ""; setRoute(p, q, f2.c_str(), t2.c_str());
      if (!q.tn || plHav(q.tla[q.tn - 1], q.tlo[q.tn - 1], p.la, p.lo) > .8f) { if (q.tn == 6) { for (int j = 0; j < 5; j++) { q.tla[j] = q.tla[j + 1]; q.tlo[j] = q.tlo[j + 1]; } q.tn = 5; } q.tla[q.tn] = p.la; q.tlo[q.tn++] = p.lo; }
      p.tn = 0; for (int j = 0; j + 1 < q.tn; j++) { float D = plHav(J.la, J.lo, q.tla[j], q.tlo[j]), B = plBrg(J.la, J.lo, q.tla[j], q.tlo[j]) * PI / 180; p.tx[p.tn] = sinf(B) * D; p.ty[p.tn++] = cosf(B) * D; }
      p.st = 0; if (J.a) { float to = angd(p.trk, plBrg(p.la, p.lo, J.a->la, J.a->lo)); bool dn = p.vs <= -12, up = p.vs >= 12, dst = p.to == J.a->c, org = p.fr == J.a->c; int h = p.alt - J.a->el;   // przylot / podejście / odlot
        if (up && (org || (!dst && h < 4000 && p.adist < 45 && (to > 60 || p.adist < 8)))) p.st = 'd'; else if (dst && !up) p.st = 'a'; else if (org && !dst && p.adist < 80) p.st = 'd'; else if (!p.to.length() && h < 4500 && p.adist < 70 && ((dn && to < 60) || (h < 1500 && p.adist < 30 && !up && to < 80))) p.st = 'a';
        if (p.st == 'a' && h < 1300 && p.adist < 20 && to < 35) p.st = 'f'; } } }
  mGood = false; if (J.wantM && J.a) getMetar(); t0 = m; rdy = true; run = false; }

static void logMove(const String& cs, const String& rt, bool arr) { for (int i = 3; i > 0; i--) planes.lg[i] = planes.lg[i - 1]; planes.lg[0].cs = cs; planes.lg[0].rt = rt; planes.lg[0].arr = arr; planes.lg[0].at = time(nullptr); if (planes.ln < 4) planes.ln++; if (arr) planes.mvA++; else planes.mvD++; }
static void commit() {
  uint32_t m = millis(); if (mGood) { metar = M2; metar.at = m; } if (!good) { if (m - planes.at > 120000UL) planes.ok = false; return; }
  struct tm z; if (plSeen && nowTm(&z)) { if (planes.day != z.tm_yday) { if (planes.day >= 0) plDaySync(true); planes.day = z.tm_yday; planes.today = planes.mvA = planes.mvD = 0; memset(planes.hr, 0, sizeof planes.hr); for (int i = 0; i < 3; i++) planes.rc[i] = ""; }
    for (int i = 0; i < tn; i++) { Plane& p = TP[i]; if (p.dist > J.r) continue; float v[3] = {p.dist, (float)p.alt, (float)p.spd}; for (int k = 0; k < 3; k++) if (!planes.rc[k].length() || (k ? v[k] > planes.rv[k] : v[k] < planes.rv[k])) { planes.rc[k] = p.cs; planes.rv[k] = v[k]; }   // rekordy dnia
      uint32_t h = 5381; for (char c : p.cs) h = h * 33 + c; bool k = false; for (int j = 0; j < planes.today && !k; j++) k = plSeen[j] == h; if (!k && planes.today < PL_SEEN) { plSeen[planes.today] = h; planes.today++; planes.hr[z.tm_hour]++; plAirline(p.cs.c_str()); } } }
  int n = 0, an = 0; for (int i = 0; i < tn; i++) { if (TP[i].dist <= J.r && n < PL_MAX) planes.p[n++] = TP[i]; if (TP[i].st && an < PL_MAX) planes.ap[an++] = TP[i]; }
  for (int i = 1; i < an; i++) for (int j = i; j > 0 && planes.ap[j].adist < planes.ap[j - 1].adist; j--) std::swap(planes.ap[j], planes.ap[j - 1]);
  for (int i = 0; i < tn; i++) { Plane& p = TP[i]; Fl& q = fl(p.cs, t0); q.at = t0; q.st = p.st; q.ad = p.adist; q.alt = p.alt; if (p.st == 'd' && !q.dp && p.adist < 14 && J.a && p.alt - J.a->el < 2200) { q.dp = true; q.ld = false; logMove(p.cs, p.to, false); } }
  if (J.a) for (int i = 0; i < FLN; i++) { Fl& q = FL[i]; if (q.cs.length() && q.at != t0 && !q.ld && (q.st == 'f' || q.st == 'a') && q.ad < 9 && q.alt - J.a->el < 700 && t0 - q.at < 600000UL) { q.ld = true; q.dp = false; logMove(q.cs, q.fr, true); } }   // zniknął tuż nad lotniskiem = wylądował
  planes.n = n; planes.an = an; planes.prog = n ? planes.p[0].prog : -1; planes.src = srcN; planes.ok = true; planes.at = t0; }
void planesLoop() {
  if (rdy) { rdy = false; commit(); } if (run) return; static uint32_t last = 0; uint32_t m = millis(); String on = onList(); if (on.indexOf(",t_pl") < 0) return; if (last && m - last < (standbyActive() ? 600000UL : 15000UL)) return;
  if (!FL) { FL = psArr<Fl>(FLN); TP = psArr<Plane>(PN); } last = m; plHome(J.la, J.lo); J.r = constrain((int)(XP()["plR"] | 40), 3, 100); J.a = apt = pickApt(J.la, J.lo); J.url = XP()["plUrl"] | ""; J.key = ""; if ((XP()["plSrc"] | String("")) != "open") { Preferences p; p.begin("pl", true); J.key = p.getString("k", ""); p.end(); }
  bool ap = on.indexOf(",t_plap") >= 0; J.ask = J.r; if (ap && J.a) J.ask = constrain((int)(plHav(J.la, J.lo, J.a->la, J.a->lo) + 45), J.r, 150); static uint32_t mT = 0; J.wantM = ap && (!mT || m - mT > (metar.ok ? 600000UL : 120000UL)); if (J.wantM) mT = m;
  run = true; if (!netRun(job, "samoloty", 2)) run = false; }
