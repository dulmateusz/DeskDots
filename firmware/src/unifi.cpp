// UniFi: Integration API konsoli (Network i Protect), tylko odczyt. Dwie drogi, te same dane:
//  – konsola w sieci lokalnej: https://<konsola>/proxy/…
//  – chmura: https://api.ui.com/v1/connector/consoles/<id>/proxy/… (Site Manager) + historia łącza z 24 h (isp-metrics)
// Pobieranie idzie w osobnym zadaniu, żeby nie zatrzymywać animacji na wyświetlaczu.
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
Uni* uniP = nullptr; UniWan uwan; UniIsp PSVAR(UniIsp, , uisp); UniTraf PSVAR(UniTraf, , utraf); UniMore* umoreP = nullptr;
static JsonDocument& XU() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
// duże odpowiedzi rozkładane w PSRAM
struct PsA : ArduinoJson::Allocator { void* allocate(size_t n) override { return ps_malloc(n); } void deallocate(void* p) override { free(p); } void* reallocate(void* p, size_t n) override { return ps_realloc(p, n); } };
static PsA psA;
struct Job { String key, url, site, want, whoJ; bool cloud = false, chk = false, wantProt = false, wantIsp = false, wantDev = false, wantWk = false, wantSe = false; };   // ustawienia skopiowane przed startem zadania
struct Res { Uni u; UniWan w; UniIsp i; bool hasIsp = false; String base; UniMore m; bool hasDev = false, hasWk = false, hasSe = false; };
static Job J; static Res* R = nullptr; static volatile bool run = false, rdy = false, busy = false; static bool force = false; static uint32_t last = 0;
static String hostL;   // nazwy konsol widocznych dla klucza (podpowiedź, gdy wpisana nazwa się nie zgadza)
static String gwKeep;
static String conId, conKey, siteId;   // znaleziona konsola w chmurze i strona (site)
static SemaphoreHandle_t snM = xSemaphoreCreateMutex(); static String snap;

static int getU(const String& u, JsonDocument& doc, JsonDocument& f, const String& key = J.key) {
  WiFiClientSecure sc; HTTPClient http; sc.setInsecure(); sc.setHandshakeTimeout(12); if (u.startsWith("https")) http.begin(sc, u); else http.begin(u);
  http.addHeader("X-API-KEY", key); http.addHeader("Accept", "application/json"); http.setTimeout(10000);
  int c = hGET(http, "UniFi"); if (c == 200 && hJson(http, doc, &f)) c = 299; http.end(); return c; }   // 299 = odpowiedź nieczytelna
static bool get(const String& u, JsonDocument& doc, JsonDocument& f) { int c = getU(u, doc, f); if (c != 200) R->u.err = "HTTP " + String(c == 299 ? 200 : c); return c == 200; }
static uint32_t h32(const char* s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
static bool isGwM(const String& m) { for (const char* k : {"UDM","UCG","UXG","USG","UDR","UDW","UX","EFG"}) if (m.startsWith(k) || m.startsWith(String("UNIFI ") + k)) return true; for (const char* k : {"DREAM","GATEWAY","EXPRESS","UDM","UCG"}) if (m.indexOf(k) >= 0) return true; return false; }
static bool isSwM(const String& m) { for (const char* k : {"USW","US-","US ","USP","USF","USL"}) if (m.startsWith(k)) return true; return m.indexOf("SWITCH") >= 0; }
static bool isApM(const String& m) { for (const char* k : {"U6","U7","UAP","UAL","E7","UWB"}) if (m.startsWith(k)) return true; return m.indexOf("AP") >= 0; }
static time_t isoT(const char* s) { if (!s || strlen(s) < 19) return 0; int y = atoi(s), mo = atoi(s + 5), d = atoi(s + 8), h = atoi(s + 11), mi = atoi(s + 14), se = atoi(s + 17);   // czas UTC
  y -= mo <= 2; long era = y / 400; unsigned yo = y - era * 400, dy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1, de = yo * 365 + yo / 4 - yo / 100 + dy; return (time_t)(era * 146097L + (long)de - 719468L) * 86400 + h * 3600 + mi * 60 + se; }
static void addDev(JsonObject x, String md, char t, bool on, bool keepAp) { Uni& u = R->u; if (u.dlN < 40) { UniDev& q = u.dl[u.dlN++]; q.n = x["name"] | ""; q.m = x["model"] | ""; if (!q.n.length()) q.n = q.m; q.id = x["id"] | ""; q.t = t; q.on = on; }
  u.dev++; u.devOn += on; if (keepAp && t == 'a' && u.apN < 8) { UniAp& p = u.ap[u.apN++]; p.name = x["name"] | ""; p.name.toUpperCase(); p.model = md; p.id = x["id"] | ""; p.on = on; p.cl = 0; } }

// własna konsola: najpierw nazwa z ustawień, potem pierwsza, do której klucz wpuszcza
static bool findConsole() {
  if (conId.length() && conKey == J.key + J.want) return true; conId = ""; siteId = "";
  JsonDocument f; JsonObject a = f["data"].add<JsonObject>(); a["id"] = true; a["owner"] = true; a["reportedState"]["name"] = true; a["reportedState"]["hostname"] = true; JsonDocument d(&psA);
  if (!get("https://api.ui.com/v1/hosts", d, f)) return false; bool any = false; { String l; int k = 0; for (JsonObject x : d["data"].as<JsonArray>()) { String n = x["reportedState"]["name"] | (x["reportedState"]["hostname"] | ""); if (n.length() && k++ < 20) l += (l.length() ? "|" : "") + n; } hostL = l; }
  for (int pass = 0; pass < 2 && !conId.length(); pass++) for (JsonObject x : d["data"].as<JsonArray>()) {
    String n = x["reportedState"]["name"] | (x["reportedState"]["hostname"] | ""), id = x["id"] | ""; if (!id.length() || (x["owner"] | true) == (pass == 1)) continue; if (J.want.length() && !n.equalsIgnoreCase(J.want)) continue; any = true;
    id.replace(":", "%3A"); JsonDocument f2; f2["data"][0]["id"] = true; JsonDocument d2(&psA); if (getU("https://api.ui.com/v1/connector/consoles/" + id + "/proxy/network/integration/v1/sites", d2, f2) == 200) { conId = id; conKey = J.key + J.want; R->u.err = ""; break; } }
  if (!conId.length()) R->u.err = any ? "NO CONNECTOR" : "NO HOST"; return conId.length() > 0; }

static bool network(const String& base) {
  Uni& u = R->u; String gwId;
  if (!siteId.length()) { JsonDocument f; for (const char* k : {"id","internalReference","name"}) f["data"][0][k] = true; JsonDocument d(&psA); if (!get(base + "network/integration/v1/sites", d, f)) return false;
    for (JsonObject s : d["data"].as<JsonArray>()) if (!siteId.length() || J.site == (const char*)(s["internalReference"] | "") || J.site == (const char*)(s["name"] | "")) siteId = s["id"] | ""; if (!siteId.length()) { u.err = "NO SITE"; return false; } }
  String S = base + "network/integration/v1/sites/" + siteId;
  { JsonDocument f; for (const char* k : {"id","name","model","state","features"}) f["data"][0][k] = true; JsonDocument d(&psA); if (!get(S + "/devices?limit=200", d, f)) { siteId = ""; return false; }
    for (JsonObject x : d["data"].as<JsonArray>()) { bool ap = false, gw = false, sw = false; for (JsonVariant ft : x["features"].as<JsonArray>()) { const char* s = ft | ""; ap |= !strcmp(s, "accessPoint"); gw |= !strcmp(s, "gateway"); sw |= !strcmp(s, "switching"); }
      String md = x["model"] | ""; md.toUpperCase(); gw |= isGwM(md); if (gw && !gwId.length()) { gwId = x["id"] | ""; R->w.gw = md; } addDev(x, md, gw ? 'g' : ap || isApM(md) ? 'a' : sw || isSwM(md) ? 's' : 'o', !strcmp(x["state"] | "", "ONLINE"), true); } }
  { JsonDocument f; for (const char* k : {"type","name","macAddress","uplinkDeviceId","connectedAt"}) f["data"][0][k] = true; f["data"][0]["access"]["type"] = true; JsonDocument d(&psA); if (!get(S + "/clients?limit=200", d, f)) return false;
    JsonDocument w; deserializeJson(w, J.whoJ); for (JsonObject p : w.as<JsonArray>()) { if (u.whoN >= 6) break; u.who[u.whoN] = p["n"] | ""; u.who[u.whoN].toUpperCase(); u.home[u.whoN++] = false; }
    static uint32_t* seen = (uint32_t*)ps_calloc(600, 4); static int seenN = 0; static bool seeded = false; int fresh = 0;
    for (JsonObject c : d["data"].as<JsonArray>()) { u.clients++; const char* ty = c["type"] | ""; bool wl = !strcmp(ty, "WIRELESS"); if (wl) u.wifi++; else if (!strcmp(ty, "WIRED")) u.wired++; else if (!strcmp(ty, "VPN") || !strcmp(ty, "TELEPORT")) u.vpn++; if (!strcmp(c["access"]["type"] | "", "GUEST")) u.guest++;
      const char* up = c["uplinkDeviceId"] | ""; String via; for (int i = 0; i < u.apN; i++) if (u.ap[i].id == up) { u.ap[i].cl++; via = u.ap[i].name; } if (!via.length()) for (int i = 0; i < u.dlN; i++) if (u.dl[i].id == up) { via = u.dl[i].n; via.toUpperCase(); }
      String nm = c["name"] | ""; int k = 0; for (JsonObject p : w.as<JsonArray>()) { if (k >= 6) break; String dv = p["d"] | ""; if (dv.length() && nm.equalsIgnoreCase(dv)) u.home[k] = true; k++; }
      if (!nm.length()) nm = c["macAddress"] | "?"; String nu = nm; nu.toUpperCase(); time_t at = isoT(c["connectedAt"] | "");
      if (at) { int i = u.recN < 5 ? u.recN : 5; while (i > 0 && u.rec[i - 1].at < at) { if (i < 5) u.rec[i] = u.rec[i - 1]; i--; } if (i < 5) { u.rec[i].n = nu; u.rec[i].via = via; u.rec[i].wifi = wl; u.rec[i].at = at; if (u.recN < 5) u.recN++; } }   // 5 ostatnio podłączonych
      uint32_t h = h32(c["macAddress"] | ""); bool known = false; for (int i = 0; seen && i < seenN; i++) if (seen[i] == h) { known = true; break; }
      if (seen && !known) { if (seenN < 600) seen[seenN++] = h; if (seeded && !fresh++) u.newName = nu; } }
    if (u.clients) seeded = true; }
  if (!gwId.length()) {   // brama nierozpoznana (nowy model albo router innej firmy): bierzemy urządzenie, które nie ma nad sobą innego – przez nie idzie cały ruch do internetu
    static String root, rootS; if (rootS != siteId || !root.length()) { root = ""; rootS = siteId; for (int pass = 0, n = 0; pass < 2 && !root.length(); pass++) for (int i = 0; i < u.dlN && n < 12 && !root.length(); i++) { UniDev& q = u.dl[i]; if (!q.on || (q.t == 'a') != (pass == 1)) continue; n++; JsonDocument f; f["id"] = true; f["uplink"] = true; JsonDocument d(&psA); if (getU(S + "/devices/" + q.id, d, f) == 200 && !(d["uplink"]["deviceId"] | "")[0]) root = q.id; } }
    gwId = root; }
  gwKeep = gwId;
  if (gwId.length()) { JsonDocument f; for (const char* k : {"uptimeSec","cpuUtilizationPct","memoryUtilizationPct"}) f[k] = true; f["uplink"]["txRateBps"] = true; f["uplink"]["rxRateBps"] = true; JsonDocument d(&psA);
    if (getU(S + "/devices/" + gwId + "/statistics/latest", d, f) == 200) { UniWan& w = R->w; w.ok = true; w.rx = (d["uplink"]["rxRateBps"] | 0.0) / 1e6f; w.tx = (d["uplink"]["txRateBps"] | 0.0) / 1e6f; w.cpu = d["cpuUtilizationPct"] | 0.0f; w.mem = d["memoryUtilizationPct"] | 0.0f; w.upt = d["uptimeSec"] | 0L; } }
  if (J.wantProt) { JsonDocument f; f[0]["name"] = true; f[0]["state"] = true; JsonDocument d(&psA); UniWan& w = R->w; w.prot = getU(base + "protect/integration/v1/cameras", d, f);
    if (w.prot == 200) for (JsonObject c : d.as<JsonArray>()) { bool on = !strcmp(c["state"] | "", "CONNECTED"); if (w.cam < 12) { w.camName[w.cam] = c["name"] | ""; w.camName[w.cam].toUpperCase(); w.camUp[w.cam] = on; } w.cam++; w.camOn += on; } }
  return true; }

// chmura bez dostępu przez łącznik: chociaż liczby z Site Managera
static bool siteManager() {
  Uni& u = R->u; JsonDocument f; f["data"][0]["hostName"] = true; for (const char* k : {"id","name","model","status","isConsole"}) f["data"][0]["devices"][0][k] = true; JsonDocument d(&psA); if (!get("https://api.ui.com/v1/devices", d, f)) return false;
  for (JsonObject h : d["data"].as<JsonArray>()) { String hn = h["hostName"] | ""; if (J.want.length() && !hn.equalsIgnoreCase(J.want)) continue;
    for (JsonObject x : h["devices"].as<JsonArray>()) { String md = x["model"] | ""; md.toUpperCase(); addDev(x, md, (x["isConsole"] | false) || isGwM(md) ? 'g' : isApM(md) ? 'a' : isSwM(md) ? 's' : 'o', !strcmp(x["status"] | "", "online"), false); } }
  JsonDocument f2; for (const char* k : {"wifiClient","wiredClient","guestClient"}) f2["data"][0]["statistics"]["counts"][k] = true; JsonDocument d2(&psA);
  if (getU("https://api.ui.com/v1/sites", d2, f2) == 200) for (JsonObject x : d2["data"].as<JsonArray>()) { JsonObject c = x["statistics"]["counts"]; u.wifi += (int)(c["wifiClient"] | 0) + (int)(c["guestClient"] | 0); u.wired += c["wiredClient"] | 0; }
  u.clients = u.wifi + u.wired; if (!u.dev) { u.err = "NO HOST"; return false; } u.err = ""; return true; }

// łącze z ostatnich 24 h: opóźnienie, straty, przerwy (co 5 min)
static void ispMetrics() {
  JsonDocument f; JsonObject m = f["data"].add<JsonObject>(); m["hostId"] = true; JsonObject p0 = m["periods"].add<JsonObject>(); p0["metricTime"] = true; JsonObject w = p0["data"]["wan"].to<JsonObject>(); for (const char* k : {"download_kbps","upload_kbps","avgLatency","maxLatency","packetLoss","downtime","uptime","ispName"}) w[k] = true;
  JsonDocument d(&psA); if (getU("https://api.ui.com/v1/isp-metrics/5m?duration=24h", d, f) != 200) return; UniIsp& s = R->i; String id = conId; id.replace("%3A", ":");
  for (JsonObject x : d["data"].as<JsonArray>()) { if (id != (const char*)(x["hostId"] | "")) continue; JsonArray P = x["periods"]; int n = P.size(), k = 0, cnt = 0, lc = 0; double sum = 0, loss = 0; if (!n) continue; time_t t1 = time(nullptr); int pi = 0; for (int i = 0; i < 96; i++) { s.lat[i] = 0; s.bad[i] = false; }
    for (JsonObject p : P) { JsonObject q = p["data"]["wan"]; { time_t pt = isoT(p["metricTime"] | ""); int z = pt ? 287 - (int)((t1 - pt) / 300) : pi * 288 / n; pi++; if (z >= 0 && z < 288) { s.dn[z] = min(65535L, (long)((q["download_kbps"] | 0L) + 10) / 20); s.up[z] = min(65535L, (long)((q["upload_kbps"] | 0L) + 10) / 20); if (s.dn[z] || s.up[z]) s.sp = true; } } int b = min(95, k++ * 96 / n), l = q["avgLatency"] | 0, dn = q["downtime"] | 0; s.lat[b] = max((int)s.lat[b], min(l, 60000)); if (l) { sum += l; cnt++; } s.maxL = max(s.maxL, (int)(q["maxLatency"] | 0)); loss += q["packetLoss"] | 0.0; lc++; if (dn > 0) { s.bad[b] = true; s.down += dn; }
      if (q["ispName"].is<const char*>()) s.name = q["ispName"].as<const char*>(); }
    s.name.toUpperCase(); s.avg = cnt ? sum / cnt : 0; s.loss = lc ? loss / lc : 0; s.last = 0; for (int i = 95; i >= 0 && !s.last; i--) s.last = s.lat[i]; s.ok = cnt > 0; R->hasIsp = s.ok; return; } }

// porty, radia, obciążenie i czas działania urządzeń (najpierw brama i switche)
static void details(const String& base) {
  String S = base + "network/integration/v1/sites/" + siteId + "/devices/"; UniMore& m = R->m; Uni& u = R->u;
  for (char want : {'g','s','a','o'}) for (int i = 0; i < u.dlN && m.n < 8; i++) { UniDev& q = u.dl[i]; if (q.t != want || !q.id.length()) continue; UniDet& d = m.d[m.n]; d.n = q.n; d.n.toUpperCase(); d.t = q.t; d.on = q.on; for (int k = 0; k < u.apN; k++) if (u.ap[k].id == q.id) d.cl = u.ap[k].cl; if (!q.on) { m.n++; continue; }
      { JsonDocument f; f["firmwareUpdatable"] = true; JsonObject p = f["interfaces"]["ports"][0].to<JsonObject>(); for (const char* k : {"idx","state","speedMbps"}) p[k] = true; p["poe"]["state"] = true; p["poe"]["enabled"] = true; JsonObject r = f["interfaces"]["radios"][0].to<JsonObject>(); for (const char* k : {"frequencyGHz","channelWidthMHz","channel"}) r[k] = true;
        JsonDocument j(&psA); if (getU(S + q.id, j, f) != 200) { m.n++; continue; } d.upd = j["firmwareUpdatable"] | false; for (JsonObject x : j["interfaces"]["ports"].as<JsonArray>()) { int k = (x["idx"] | 0) - 1; if (k < 0 || k > 51) continue; d.pn = max((int)d.pn, k + 1); d.sp[k] = x["speedMbps"] | 0; d.pf[k] = (!strcmp(x["state"] | "", "UP") ? 1 : 0) | (!strcmp(x["poe"]["state"] | "", "UP") ? 2 : 0); }
        for (JsonObject x : j["interfaces"]["radios"].as<JsonArray>()) if (d.rn < 4) { UniRad& r2 = d.r[d.rn++]; r2.f = x["frequencyGHz"] | 0.0f; r2.ch = x["channel"] | 0; r2.w = x["channelWidthMHz"] | 0; } }
      { JsonDocument f; for (const char* k : {"uptimeSec","cpuUtilizationPct","memoryUtilizationPct"}) f[k] = true; f["interfaces"]["radios"][0]["frequencyGHz"] = true; f["interfaces"]["radios"][0]["txRetriesPct"] = true; JsonDocument j(&psA);
        if (getU(S + q.id + "/statistics/latest", j, f) == 200) { d.upt = j["uptimeSec"] | 0L; if (!j["cpuUtilizationPct"].isNull()) d.cpu = lroundf(j["cpuUtilizationPct"] | 0.0f); if (!j["memoryUtilizationPct"].isNull()) d.mem = lroundf(j["memoryUtilizationPct"] | 0.0f); for (JsonObject x : j["interfaces"]["radios"].as<JsonArray>()) for (int k = 0; k < d.rn; k++) if (fabsf(d.r[k].f - (x["frequencyGHz"] | 0.0f)) < .1f && !x["txRetriesPct"].isNull()) d.r[k].rt = x["txRetriesPct"] | 0.0f; } }
      m.n++; }
  R->hasDev = m.n > 0; }
static long dayN(time_t s) { struct tm a; localtime_r(&s, &a); a.tm_hour = 12; a.tm_min = a.tm_sec = 0; return (mktime(&a) + 43200) / 86400; }
static void week() {   // łącze z 7 dni, z danych godzinowych
  JsonDocument f; JsonObject m = f["data"].add<JsonObject>(); m["hostId"] = true; JsonObject p0 = m["periods"].add<JsonObject>(); p0["metricTime"] = true; JsonObject w = p0["data"]["wan"].to<JsonObject>(); w["avgLatency"] = true; w["downtime"] = true;
  JsonDocument d(&psA); if (getU("https://api.ui.com/v1/isp-metrics/1h?duration=7d", d, f) != 200) return; UniMore& o = R->m; String id = conId; id.replace("%3A", ":"); long td = dayN(time(nullptr));
  for (JsonObject x : d["data"].as<JsonArray>()) { if (id != (const char*)(x["hostId"] | "")) continue; long sum[7] = {0}, dn[7] = {0}; int n[7] = {0}; for (JsonObject p : x["periods"].as<JsonArray>()) { int k = 6 - (td - dayN(isoT(p["metricTime"] | ""))); if (k < 0 || k > 6) continue; int l = p["data"]["wan"]["avgLatency"] | 0; if (l) { sum[k] += l; n[k]++; } dn[k] += p["data"]["wan"]["downtime"] | 0; }
    bool any = false; for (int k = 0; k < 7; k++) { o.wl[k] = n[k] ? sum[k] / n[k] : 0; o.wd[k] = (dn[k] + 59) / 60; any |= n[k] > 0; } o.wk = any; o.wDay = td; R->hasWk = any; return; } }
static void flat(JsonObject o, const String& pre, String& out) {   // „pole=wartość|…”; bez identyfikatorów i ustawień
  for (JsonPair p : o) { String k = p.key().c_str(); if (k == "id" || k == "name" || k == "mac" || k == "modelKey" || k == "guid" || k.endsWith("Id") || k.endsWith("Ids") || k.endsWith("Settings") || out.length() > 1400) continue; JsonVariant v = p.value(); if (v.is<JsonObject>()) { flat(v.as<JsonObject>(), pre + k + ".", out); continue; } if (v.is<JsonArray>()) continue;
    String t = v.isNull() ? String("") : v.as<String>(); t.replace("|", " "); t.replace("=", " "); out += pre + k + "=" + t.substring(0, 40) + "|"; } }
static void sensors(const String& base, const String& key, UniMore& m) { m.sn = 0;
  { JsonDocument f; f.set(true);   // bez filtra: panel pokazuje wszystkie pola, które podaje konsola
    JsonDocument d(&psA); m.seCode = getU(base + "protect/integration/v1/sensors", d, f, key);
    if (m.seCode == 200) for (JsonObject x : d.as<JsonArray>()) { if (m.sn >= 6) break; UniSe& s = m.se[m.sn++]; s.n = x["name"] | ""; s.n.toUpperCase(); String mt = x["mountType"] | ""; s.bat = x["batteryStatus"]["percentage"] | -1; if (!x["stats"]["temperature"]["value"].isNull()) s.t = x["stats"]["temperature"]["value"]; if (!x["stats"]["humidity"]["value"].isNull()) s.h = lroundf(x["stats"]["humidity"]["value"] | 0.0f);
      if (mt == "leak") { s.k = 'l'; s.on = !x["leakDetectedAt"].isNull(); s.at = (time_t)((x["leakDetectedAt"] | 0LL) / 1000); } else if (mt == "door" || mt == "window" || mt == "garage") { s.k = 'd'; s.on = x["isOpened"] | false; s.at = (time_t)((x["openStatusChangedAt"] | 0LL) / 1000); } else s.k = isnan(s.t) ? 'm' : 't';
      flat(x, "", s.all); s.up = !strcmp(x["state"] | "CONNECTED", "CONNECTED"); if (!x["stats"]["light"]["value"].isNull()) s.lux = lroundf(x["stats"]["light"]["value"] | 0.0f);
      JsonObject q = x["airQuality"]; String ty = x["type"] | ""; if (!q.isNull() || ty.indexOf("Air") >= 0 || (s.k == 'm' && s.n.indexOf("AIR") >= 0)) { s.k = 'a'; if (!q["aqi"]["value"].isNull()) s.aqi = q["aqi"]["value"]; if (!q["co2"]["value"].isNull()) s.co2 = lroundf(q["co2"]["value"] | 0.0f); if (!q["pm2p5"]["value"].isNull()) s.pm = q["pm2p5"]["value"]; if (!q["temperature"]["value"].isNull()) s.t = q["temperature"]["value"]; if (!q["humidity"]["value"].isNull()) s.h = lroundf(q["humidity"]["value"] | 0.0f); }   // UP-AirQuality: oficjalne API na razie nie podaje odczytów
      else if (s.k == 'm') { s.on = x["isMotionDetected"] | false; s.at = (time_t)((x["motionDetectedAt"] | 0LL) / 1000); } } } }
static void protectMore(const String& base) { UniMore& m = R->m; R->hasSe = true; sensors(base, J.key, m);
  { JsonDocument d(&psA); JsonDocument fa; fa["name"] = true; m.nvrCode = getU(base + "protect/integration/v1/nvrs", d, fa); if (m.nvrCode == 200) { m.nvr = d["name"] | ""; m.nvr.toUpperCase(); } } }
static void push(UniTraf& q, float rx, float tx) { uint32_t m = millis(); while (q.n && (q.n == 60 || m - q.at[0] > 3600000UL)) { memmove(q.rx, q.rx + 1, 59 * 4); memmove(q.tx, q.tx + 1, 59 * 4); memmove(q.at, q.at + 1, 59 * 4); q.n--; } q.rx[q.n] = rx; q.tx[q.n] = tx; q.at[q.n++] = m; }
// prędkość na żywo: gdy ekran z prędkością jest widoczny, jedno otwarte połączenie i odczyt co sekundę
UniDayT PSVAR(UniDayT, , uday); static float udS[2] = {0, 0}; static uint32_t udN = 0;
void udayAdd(float rx, float tx) { if (!ts.synced) return; uint32_t s = time(nullptr) / 300; if (s != uday.slot) { if (!uday.slot || s < uday.slot || s - uday.slot >= 288) { memset(uday.rx, 0xFF, sizeof uday.rx); memset(uday.tx, 0xFF, sizeof uday.tx); } else for (uint32_t k = uday.slot + 1; k <= s; k++) uday.rx[k % 288] = uday.tx[k % 288] = 65535; uday.slot = s; udS[0] = udS[1] = 0; udN = 0; }
  udS[0] += rx; udS[1] += tx; udN++; uday.rx[s % 288] = min(65000L, lroundf(udS[0] / udN * 50)); uday.tx[s % 288] = min(65000L, lroundf(udS[1] / udN * 50)); }
UniTraf PSVAR(UniTraf, , ulive); static volatile bool liveOn = false, liveRun = false; static volatile float lvR = 0, lvT = 0; volatile uint32_t lvN = 0, lvCh = 0; volatile uint16_t lvEv = 0; uint32_t spdAt = 0; static volatile bool lvSlow = false;   /* spdAt = kiedy ostatnio narysowano prędkość; lvEv = co ile konsola zmienia wartość (0,1 s) */ static String lvUrl, lvKey;
static void liveJob(void*) {
  { WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.setReuse(true); h.setTimeout(6000); bool tls = lvUrl.startsWith("https"); int bad = 0; JsonDocument f; f["uplink"]["txRateBps"] = true; f["uplink"]["rxRateBps"] = true;
    while (liveOn && bad < 4) { uint32_t t0 = millis(); if (tls) h.begin(sc, lvUrl); else h.begin(lvUrl); h.addHeader("X-API-KEY", lvKey); h.addHeader("Accept", "application/json"); int c = h.GET(); uint32_t gap = lvSlow ? 4000 : 1000;
      if (c == 200) { String b = h.getString(); JsonDocument d(&psA); if (!deserializeJson(d, b, DeserializationOption::Filter(f)) && !d["uplink"].isNull()) { float r = (d["uplink"]["rxRateBps"] | 0.0) / 1e6f, x = (d["uplink"]["txRateBps"] | 0.0) / 1e6f; static uint32_t chAt = 0; if (r != lvR || x != lvT) { uint32_t g = millis() - chAt; if (chAt && !lvSlow && g < 120000) lvEv = lvEv ? (lvEv * 3 + g / 100) / 4 : g / 100; chAt = millis() | 1; lvCh = lvCh + 1; } lvR = r; lvT = x; lvN = lvN + 1; bad = 0; } else bad++; } else { bad++; gap = c == 429 ? 15000 : 3000; }
      h.end(); while (liveOn && millis() - t0 < gap && !(gap == 4000 && !lvSlow)) delay(20); } h.setReuse(false); h.end(); sc.stop(); }
  liveRun = false; }
static void liveLoop(uint32_t m) {
  static uint32_t seen = 0, next = 0; uint32_t ago = spdAt ? m - spdAt : 0xFFFFFFFF;   // połączenie trzymamy minutę po zejściu z ekranu, żeby po powrocie prędkość była od razu świeża
  lvSlow = ago > 1500; liveOn = ago < 60000 && !standbyActive() && WiFi.status() == WL_CONNECTED;
  if (lvN != seen) { seen = lvN; uwan.rx = lvR; uwan.tx = lvT; udayAdd(lvR, lvT); if (ulive.n && m - ulive.at[ulive.n - 1] > 15000) ulive.n = 0; push(ulive, lvR, lvT); }
  if (!liveOn || liveRun || (next && (int32_t)(m - next) < 0) || !uni.ok || !uwan.ok || !gwKeep.length() || !siteId.length() || run) return;
  next = (m + 10000) | 1; lvKey = J.key; lvUrl = (J.cloud ? "https://api.ui.com/v1/connector/consoles/" + conId + "/proxy/" : J.url + "/proxy/") + "network/integration/v1/sites/" + siteId + "/devices/" + gwKeep + "/statistics/latest";
  liveRun = true; if (!netRun(liveJob, "unifi+", 3)) liveRun = false; }
static void job(void*) {
  Uni& u = R->u; bool ok = false;
  if (J.cloud) { if (findConsole()) ok = network("https://api.ui.com/v1/connector/consoles/" + conId + "/proxy/"); else if (u.err == "NO CONNECTOR") { ok = siteManager(); R->w.prot = -1; } if (ok && conId.length() && J.wantIsp) ispMetrics(); }
  else ok = network(J.url + "/proxy/");
  if (ok && R->w.prot != -1) { String b = J.cloud ? "https://api.ui.com/v1/connector/consoles/" + conId + "/proxy/" : J.url + "/proxy/"; if (J.wantDev) details(b); if (J.wantSe) protectMore(b); if (J.cloud && J.wantWk) week(); }
  u.ok = ok; if (ok) u.err = ""; rdy = true; run = false; }

static void mkSnap() {
  JsonDocument d; d["ok"] = uni.ok; d["err"] = uni.err; d["clients"] = uni.clients; d["wifi"] = uni.wifi; d["wired"] = uni.wired; d["dev"] = uni.dev; d["devOn"] = uni.devOn; d["cloud"] = J.cloud; if (uisp.ok) { d["isp"] = uisp.name; d["lat"] = uisp.last; d["loss"] = uisp.loss; }
  if (uni.ok) { for (int i = 0; i < uni.dlN; i++) { UniDev& q = uni.dl[i]; JsonObject o = d["list"].add<JsonObject>(); o["n"] = q.n; o["m"] = q.m; o["t"] = String(q.t); o["on"] = q.on; if (q.t == 'a') for (int k = 0; k < uni.apN; k++) if (uni.ap[k].id == q.id) o["cl"] = uni.ap[k].cl; }
    if (uwan.ok) { JsonObject w = d["wan"].to<JsonObject>(); w["rx"] = uwan.rx; w["tx"] = uwan.tx; w["cpu"] = uwan.cpu; w["mem"] = uwan.mem; w["upt"] = uwan.upt; }
    d["prot"] = uwan.prot; d["cam"] = uwan.cam; d["camOn"] = uwan.camOn; for (int i = 0; i < min(uwan.cam, 12); i++) { JsonObject o = d["cams"].add<JsonObject>(); o["n"] = uwan.camName[i]; o["on"] = uwan.camUp[i]; }
    d["seCode"] = umore.seCode; for (int i = 0; i < umore.sn; i++) { UniSe& q = umore.se[i]; JsonObject o = d["sens"].add<JsonObject>(); o["n"] = q.n; o["k"] = String(q.k); o["on"] = q.on; if (!isnan(q.t)) o["t"] = q.t; if (q.h >= 0) o["h"] = q.h; if (q.bat >= 0) o["b"] = q.bat; o["up"] = q.up; o["all"] = q.all; if (q.lux >= 0) o["lx"] = q.lux; if (q.co2 >= 0) o["co2"] = q.co2; if (q.aqi >= 0) o["aqi"] = q.aqi; if (!isnan(q.pm)) o["pm"] = q.pm; }
    for (int i = 0; i < uni.whoN; i++) { JsonObject o = d["who"].add<JsonObject>(); o["n"] = uni.who[i]; o["on"] = uni.home[i]; } }
  if (!uni.ok && uni.err == "NO HOST") d["hosts"] = hostL;
  String s; serializeJson(d, s); xSemaphoreTake(snM, portMAX_DELAY); snap = s; xSemaphoreGive(snM); }
String uniStatus() { String s; xSemaphoreTake(snM, portMAX_DELAY); s = snap; xSemaphoreGive(snM); if (s.length() < 3) s = "{\"ok\":false,\"none\":true}"; return "{\"busy\":" + String(busy ? "true" : "false") + "," + s.substring(1); }
void uniForce() { busy = true; force = true; }

static uint32_t dAt = 0, wAt = 0, sAt = 0;   // kiedy ostatnio pobrano szczegóły, 7 dni i Protect
// czujniki Protect co 15 s, gdy ich ekran jest w pętli – zdarzenie ma się pokazać od razu, a nie po minucie
static struct { String b, k; UniMore* m = nullptr; } SJ; static volatile bool sRun = false, sRdy = false;
static void seJob(void*) { sensors(SJ.b, SJ.k, *SJ.m); sRdy = true; sRun = false; }
volatile bool uniSeNow = false;   // sygnał z Alarm Managera: odczytaj czujniki od razu
static void seLoop(uint32_t m) { static uint32_t at = 0;
  if (sRdy && !sRun) { sRdy = false; if (SJ.m->seCode == 200) { for (int i = 0; i < 6; i++) umore.se[i] = SJ.m->se[i]; umore.sn = SJ.m->sn; umore.pAt = m; } delete SJ.m; SJ.m = nullptr; }
  if (sRun || SJ.m || run || !uni.ok || umore.seCode != 200 || !J.key.length() || m - at < (uniSeNow ? 1000UL : currentId == "u_sens" ? 5000UL : standbyActive() ? 120000UL : 15000UL) || WiFi.status() != WL_CONNECTED || onList().indexOf(",u_sens,") < 0) return;
  uniSeNow = false; at = m; SJ.b = J.cloud ? "https://api.ui.com/v1/connector/consoles/" + conId + "/proxy/" : J.url + "/proxy/"; SJ.k = J.key; SJ.m = new UniMore(); sRun = true; if (!netRun(seJob, "czujniki", 2)) { sRun = false; delete SJ.m; SJ.m = nullptr; } }
void uniLoop() {
  uint32_t m = millis(); static uint32_t ispAt = 0, protAt = 0;
  liveLoop(m); seLoop(m);
  if (rdy && !run) { rdy = false; bool keep = !R->u.ok && !J.chk && uni.ok && m - uni.at < 600000UL;   // jedna nieudana próba nie kasuje danych z ekranów (10 min)
    if (R->u.ok) { String nn = uni.newName, fresh = R->u.newName; uint32_t na = uni.newAt; if (!J.wantProt) { R->w.prot = uwan.prot; R->w.cam = uwan.cam; R->w.camOn = uwan.camOn; for (int i = 0; i < 12; i++) { R->w.camName[i] = uwan.camName[i]; R->w.camUp[i] = uwan.camUp[i]; } }
      uni = R->u; uni.at = m; uwan = R->w; if (R->hasIsp) uisp = R->i;
      if (J.wantDev && !R->hasDev) dAt = m - 240000UL; if (J.wantWk && !R->hasWk) wAt = m - 1500000UL;   // nieudane: ponów za minutę / 5 minut
      if (R->hasDev) { for (int i = 0; i < 8; i++) umore.d[i] = R->m.d[i]; umore.n = R->m.n; umore.at = m; } if (R->hasWk) { umore.wk = true; umore.wDay = R->m.wDay; memcpy(umore.wl, R->m.wl, sizeof umore.wl); memcpy(umore.wd, R->m.wd, sizeof umore.wd); umore.wAt = m; } if (R->hasSe) { for (int i = 0; i < 6; i++) umore.se[i] = R->m.se[i]; umore.sn = R->m.sn; umore.seCode = R->m.seCode; umore.nvr = R->m.nvr; umore.nvrCode = R->m.nvrCode; umore.pAt = m; } if (fresh.length()) { uni.newAt = m; notifyShow(T("NOWE URZĄDZENIE","NEW DEVICE"), fresh, "mon.new", "UNIFI NETWORK", false); } else { uni.newName = nn; uni.newAt = na; }
      if (uwan.ok) { push(utraf, uwan.rx, uwan.tx); udayAdd(uwan.rx, uwan.tx); } }
    else if (!keep) { uni.ok = false; uni.err = R->u.err; if (J.chk) { conId = ""; siteId = ""; } }
    delete R; R = nullptr; if (!keep) mkSnap(); if (!force) busy = false; }
  { static bool off = false; bool o = XU()["uniDis"] | false; if (o) { spdAt = 0; uniSeNow = false; if (!off || uni.ok) { uni.ok = false; uni.err = "OFF"; mkSnap(); } off = true; force = false; if (!run) busy = false; return; } if (off) { off = false; last = 0; uni.err = ""; } }   // integracja wyłączona w panelu
  if (!force && m < 20000UL) return;   // po starcie najpierw pogoda
  if (run || rdy || !ts.synced || WiFi.status() != WL_CONNECTED) { if (busy && force && WiFi.status() != WL_CONNECTED) { force = false; busy = false; } return; }
  auto need = [&](const char* l) { String on = onList(); String s = l; while (s.length()) { int p = s.indexOf(','); String k = p < 0 ? s : s.substring(0, p); s = p < 0 ? String("") : s.substring(p + 1); if (previewId == k || on.indexOf("," + k + ",") >= 0) return true; } return false; };   // szczegóły tylko dla włączonych ekranów
  bool nD = need("u_ports,u_radio,u_hw,u_hub,u_gear") && (!dAt || m - dAt > 300000UL), nW = need("u_week,u_hub") && (!wAt || m - wAt > 1800000UL), nS = need("u_sens,u_gear") && (!sAt || m - sAt > (umore.seCode == 200 ? 60000UL : 900000UL));
  bool first = (nD && !dAt) || (nW && !wAt) || (nS && !sAt); if (!force && last && m - last < (first ? 3000UL : standbyActive() ? 600000UL : onList().indexOf(",u_") >= 0 || onList().indexOf(",x_") >= 0 ? 60000UL : 300000UL)) return;
  J.cloud = !strcmp(XU()["uniMode"] | "local", "cloud"); J.key = XU()["uniKey"] | ""; J.url = XU()["uniUrl"] | ""; J.key.trim(); J.url.trim(); while (J.url.endsWith("/")) J.url.remove(J.url.length() - 1); if (J.url.length() && !J.url.startsWith("http")) J.url = "https://" + J.url;
  last = m; if (!J.key.length() || (!J.cloud && !J.url.length())) { if (force) { uni.ok = false; uni.err = "NO KEY"; mkSnap(); force = false; busy = false; } return; }
  J.site = XU()["uniSite"] | "default"; J.want = XU()["uniHost"] | ""; J.want.trim(); J.whoJ = XU()["uniWho"] | "[]"; static String was; String id = String(J.cloud) + J.url + J.key + J.site; if (id != was) { was = id; siteId = ""; conId = ""; protAt = ispAt = 0; utraf.n = 0; uisp = UniIsp(); umore = UniMore(); dAt = wAt = sAt = 0; }
  J.chk = force; force = false; J.wantProt = J.chk || uwan.prot == 200 || !protAt || m - protAt > 600000UL; if (J.wantProt) protAt = m | 1; J.wantIsp = J.chk || !ispAt || m - ispAt > 300000UL; if (J.wantIsp) ispAt = m | 1;
  if (!dAt) nD = need("u_ports,u_radio,u_hw,u_hub,u_gear"); if (!wAt) nW = need("u_week,u_hub"); if (!sAt) nS = need("u_sens,u_gear"); J.wantDev = nD; J.wantWk = nW; J.wantSe = nS || J.chk; if (nD) dAt = m | 1; if (nW) wAt = m | 1; if (nS) sAt = m | 1;
  R = new Res(); run = true; if (!netRun(job, "unifi")) { run = false; delete R; R = nullptr; if (J.chk) busy = false; }
}
