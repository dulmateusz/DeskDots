// UniFi Network Integration API: /proxy/network/integration/v1 – urządzenia, klienci, kto jest w domu, nowe urządzenia
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
Uni uni; UniWan uwan; static String gwId;
static JsonDocument& XU() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
static bool uget(const String& path, JsonDocument& doc, JsonDocument& f) {
  String base = XU()["uniUrl"] | "", key = XU()["uniKey"] | ""; if (!base.length() || !key.length()) { uni.err = "NO KEY"; return false; }
  while (base.endsWith("/")) base.remove(base.length() - 1); if (!base.startsWith("http")) base = "https://" + base;
  HTTPClient http; WiFiClientSecure sc; sc.setInsecure(); bool https = base.startsWith("https"); String u = base + "/proxy/network/integration/v1/" + path;
  if (https) http.begin(sc, u); else http.begin(u); http.addHeader("X-API-KEY", key); http.addHeader("Accept", "application/json"); http.setTimeout(8000);
  int code = hGET(http, "UniFi"); bool ok = code == 200 && !hJson(http, doc, &f); if (!ok) uni.err = "HTTP " + String(code); http.end(); return ok;
}
// lista sprzętu do panelu: t = gw brama, sw przełącznik, ap punkt dostępowy, ot inne
struct UniD { String n, m, id; char t; bool on; }; static UniD dl[40]; static int dlN = 0; static int protCode = 0; static String isp;
static SemaphoreHandle_t snM = xSemaphoreCreateMutex(); static String snap;
static bool isGwM(const String& md) { return md.startsWith("UDM") || md.startsWith("UCG") || md.startsWith("UXG") || md.startsWith("USG") || md.startsWith("UDR") || md.startsWith("UX") || md.startsWith("EFG") || md.startsWith("DREAM") || md.startsWith("CLOUD GATEWAY"); }
static bool isSwM(const String& md) { return md.startsWith("USW") || md.startsWith("US-") || md.startsWith("US ") || md.startsWith("USP") || md.startsWith("USF") || md.startsWith("USL") || md.indexOf("SWITCH") >= 0; }
static void dlAdd(JsonObject x, const String& md, char t, bool on) { if (dlN >= 40) return; UniD& u = dl[dlN++]; u.n = x["name"] | ""; u.m = x["model"] | ""; if (!u.n.length()) u.n = md; u.id = x["id"] | ""; u.t = t; u.on = on; }
static void mkSnap() {
  JsonDocument d; d["ok"] = uni.ok; d["err"] = uni.err; d["clients"] = uni.clients; d["wifi"] = uni.wifi; d["wired"] = uni.wired; d["dev"] = uni.dev; d["devOn"] = uni.devOn; d["cloud"] = !strcmp(XU()["uniMode"] | "local", "cloud");
  if (uni.at) d["ago"] = (millis() - uni.at) / 1000; if (isp.length()) d["isp"] = isp;
  if (uni.ok) { for (int i = 0; i < dlN; i++) { JsonObject o = d["list"].add<JsonObject>(); o["n"] = dl[i].n; o["m"] = dl[i].m; o["t"] = String(dl[i].t); o["on"] = dl[i].on; if (dl[i].t == 'a') for (int k = 0; k < uni.apN; k++) if (uni.ap[k].id == dl[i].id) o["cl"] = uni.ap[k].cl; }
    if (uwan.ok) { JsonObject w = d["wan"].to<JsonObject>(); w["rx"] = uwan.rx; w["tx"] = uwan.tx; w["cpu"] = uwan.cpu; w["mem"] = uwan.mem; w["upt"] = uwan.upt; }
    d["prot"] = protCode; d["cam"] = uwan.cam; d["camOn"] = uwan.camOn; for (int i = 0; i < min(uwan.cam, 6); i++) { JsonObject o = d["cams"].add<JsonObject>(); o["n"] = uwan.camName[i]; o["on"] = uwan.camUp[i]; }
    for (int i = 0; i < uni.whoN; i++) { JsonObject o = d["who"].add<JsonObject>(); o["n"] = uni.who[i]; o["on"] = uni.home[i]; } }
  String s; serializeJson(d, s); xSemaphoreTake(snM, portMAX_DELAY); snap = s; xSemaphoreGive(snM);
}
String uniStatus() { String s; xSemaphoreTake(snM, portMAX_DELAY); s = snap; xSemaphoreGive(snM); if (s.length() < 3) s = "{\"ok\":false,\"none\":true}"; return "{\"busy\":" + String(uni.busy ? "true" : "false") + "," + s.substring(1); }
static String siteId; static uint32_t seen[160]; static int seenN = 0; static bool seeded = false;
static uint32_t h32(const char* s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
static uint32_t last = 0; static bool force = false;
void uniForce() { force = true; last = 0; siteId = ""; uni.busy = true; uni.ok = false; uni.err = ""; }
// tryb chmury: UniFi Site Manager API (api.ui.com) – ten sam klucz, bez dostępu do konsoli w sieci lokalnej
static bool cget(const char* path, JsonDocument& doc, JsonDocument& f) {
  String key = XU()["uniKey"] | ""; if (!key.length()) { uni.err = "NO KEY"; return false; }
  HTTPClient http; WiFiClientSecure sc; sc.setInsecure(); http.begin(sc, String("https://api.ui.com") + path); http.addHeader("X-API-KEY", key); http.addHeader("Accept", "application/json"); http.setTimeout(10000);
  int code = hGET(http, "UniFi"); bool ok = code == 200 && !hJson(http, doc, &f); if (!ok) uni.err = "HTTP " + String(code); http.end(); return ok;
}
static void uniCloud() {
  String want = XU()["uniHost"] | ""; want.trim(); uint32_t m = millis();
  { JsonDocument f; JsonObject h = f["data"].add<JsonObject>(); h["hostName"] = true; JsonObject dv = h["devices"].add<JsonObject>(); for (const char* k : {"id","name","model","status","isConsole"}) dv[k] = true; JsonDocument d;
    if (!cget("/v1/devices", d, f)) { uni.ok = false; return; }
    protCode = 0; uwan.ok = false; uwan.cam = uwan.camOn = 0; uni.dev = uni.devOn = uni.apN = 0;
    for (JsonObject h2 : d["data"].as<JsonArray>()) { String hn = h2["hostName"] | ""; if (want.length() && !hn.equalsIgnoreCase(want)) continue;
      for (JsonObject x : h2["devices"].as<JsonArray>()) { uni.dev++; bool o = !strcmp(x["status"] | "", "online"); if (o) uni.devOn++; String md = x["model"] | ""; md.toUpperCase();
        if ((x["isConsole"] | false) && !uwan.gw.length()) uwan.gw = md;
        bool ap = md.startsWith("U6") || md.startsWith("U7") || md.startsWith("UAP") || md.startsWith("UAL") || md.startsWith("E7") || md.startsWith("UWB") || md.indexOf("AP") >= 0;
        dlAdd(x, md, (x["isConsole"] | false) || isGwM(md) ? 'g' : ap ? 'a' : isSwM(md) ? 's' : 'o', o);
        if (ap && uni.apN < 6) { UniAp& p = uni.ap[uni.apN++]; p.name = x["name"] | ""; p.name.toUpperCase(); p.model = md; p.id = x["id"] | ""; p.on = o; p.cl = 0; } } } }
  { JsonDocument f; JsonObject a = f["data"].add<JsonObject>(); a["meta"]["desc"] = true; a["meta"]["name"] = true; a["hostId"] = true; JsonObject c = a["statistics"]["counts"].to<JsonObject>(); c["wifiClient"] = true; c["wiredClient"] = true; c["guestClient"] = true;
    a["statistics"]["percentages"]["wanUptime"] = true; a["statistics"]["ispInfo"]["name"] = true; JsonDocument d;
    if (cget("/v1/sites", d, f)) { uni.wifi = uni.wired = 0; isp = ""; for (JsonObject x : d["data"].as<JsonArray>()) { if (!isp.length()) isp = x["statistics"]["ispInfo"]["name"] | ""; JsonObject c2 = x["statistics"]["counts"]; uni.wifi += (int)(c2["wifiClient"] | 0) + (int)(c2["guestClient"] | 0); uni.wired += c2["wiredClient"] | 0; }
      uni.clients = uni.wifi + uni.wired; } }
  if (want.length() && !uni.dev) { uni.ok = false; uni.err = "NO HOST"; return; }
  uni.whoN = 0; uni.ok = true; uni.err = ""; uni.at = m;
}
static void uniRun();
void uniLoop() { bool w = uni.busy, was = uni.ok; uint32_t l0 = last; uniRun(); if (last != l0) { mkSnap(); if (!uni.ok && was && !w && millis() - uni.at < 600000UL) uni.ok = true; }   // jedna nieudana próba nie kasuje danych z ekranów (10 min)
  if (w && !force) uni.busy = false; }   // busy = trwa sprawdzanie z panelu
static void uniRun() {
  uint32_t m = millis(); if (!ts.synced || WiFi.status() != WL_CONNECTED || (last && m - last < 60000UL)) return; bool conf = (XU()["uniKey"] | "")[0] && ((XU()["uniUrl"] | "")[0] || !strcmp(XU()["uniMode"] | "local", "cloud"));
  if (!force && !conf) return; last = m; bool chk = force; force = false; dlN = 0;
  if (!strcmp(XU()["uniMode"] | "local", "cloud")) { uniCloud(); return; }
  if (!siteId.length()) { JsonDocument f; JsonObject a = f["data"].add<JsonObject>(); a["id"] = true; a["internalReference"] = true; a["name"] = true; JsonDocument d; if (!uget("sites", d, f)) { uni.ok = false; return; }
    String want = XU()["uniSite"] | "default"; for (JsonObject s : d["data"].as<JsonArray>()) if (!siteId.length() || want == (const char*)(s["internalReference"] | "") || want == (const char*)(s["name"] | "")) siteId = s["id"] | ""; if (!siteId.length()) { uni.err = "NO SITE"; return; } }
  { JsonDocument f; JsonObject a = f["data"].add<JsonObject>(); for (const char* k : {"id","name","model","state","features"}) a[k] = true; JsonDocument d;
    if (!uget("sites/" + siteId + "/devices?limit=200", d, f)) { uni.ok = false; siteId = ""; return; }
    uni.dev = uni.devOn = uni.apN = 0; for (JsonObject x : d["data"].as<JsonArray>()) { uni.dev++; bool o = !strcmp(x["state"] | "", "ONLINE"); if (o) uni.devOn++;
      bool ap = false, gw = false, sw = false; for (JsonVariant ft : x["features"].as<JsonArray>()) { if (!strcmp(ft | "", "accessPoint")) ap = true; if (!strcmp(ft | "", "switching")) sw = true; if (!strcmp(ft | "", "gateway")) gw = true; }
      { String md = x["model"] | ""; md.toUpperCase(); gw = gw || isGwM(md); if (gw) { gwId = x["id"] | ""; uwan.gw = md; } dlAdd(x, md, gw ? 'g' : ap ? 'a' : sw || isSwM(md) ? 's' : 'o', o); }
      if (ap && uni.apN < 6) { UniAp& p = uni.ap[uni.apN++]; p.name = x["name"] | ""; p.name.toUpperCase(); p.model = x["model"] | ""; p.id = x["id"] | ""; p.on = o; p.cl = 0; } } }
  { JsonDocument f; JsonObject a = f["data"].add<JsonObject>(); for (const char* k : {"type","name","macAddress","uplinkDeviceId"}) a[k] = true; JsonDocument d;
    if (!uget("sites/" + siteId + "/clients?limit=200", d, f)) { uni.ok = false; return; }
    JsonDocument w; deserializeJson(w, String(XU()["uniWho"] | "[]")); uni.whoN = 0; for (JsonObject p : w.as<JsonArray>()) { if (uni.whoN >= 6) break; uni.who[uni.whoN] = p["n"] | ""; uni.who[uni.whoN].toUpperCase(); uni.home[uni.whoN++] = false; }
    uni.clients = uni.wifi = uni.wired = 0; int fresh = 0;
    for (JsonObject c : d["data"].as<JsonArray>()) { uni.clients++; const char* ty = c["type"] | ""; if (!strcmp(ty, "WIRELESS")) uni.wifi++; else if (!strcmp(ty, "WIRED")) uni.wired++;
      const char* up = c["uplinkDeviceId"] | ""; for (int i = 0; i < uni.apN; i++) if (uni.ap[i].id == up) uni.ap[i].cl++;
      String nm = c["name"] | ""; int k = 0; for (JsonObject p : w.as<JsonArray>()) { if (k >= 6) break; String dv = p["d"] | ""; if (dv.length() && nm.equalsIgnoreCase(dv)) uni.home[k] = true; k++; }
      uint32_t h = h32(c["macAddress"] | ""); bool known = false; for (int i = 0; i < seenN; i++) if (seen[i] == h) { known = true; break; }
      if (!known) { if (seenN < 160) seen[seenN++] = h; if (seeded && !fresh++) { uni.newName = nm.length() ? nm : String((const char*)(c["macAddress"] | "?")); uni.newName.toUpperCase(); uni.newAt = m;
          notifyShow(T("NOWE URZĄDZENIE","NEW DEVICE"), uni.newName, "net.dev", "UNIFI NETWORK", false); } } }
    seeded = true; }
  if (gwId.length()) { JsonDocument f; f["uptimeSec"] = true; f["cpuUtilizationPct"] = true; f["memoryUtilizationPct"] = true; f["uplink"]["txRateBps"] = true; f["uplink"]["rxRateBps"] = true; JsonDocument d;
    if (uget("sites/" + siteId + "/devices/" + gwId + "/statistics/latest", d, f)) { uwan.ok = true; uwan.rx = (d["uplink"]["rxRateBps"] | 0.0) / 1e6f; uwan.tx = (d["uplink"]["txRateBps"] | 0.0) / 1e6f;
      uwan.cpu = d["cpuUtilizationPct"] | 0.0f; uwan.mem = d["memoryUtilizationPct"] | 0.0f; uwan.upt = d["uptimeSec"] | 0L; } }
  static uint32_t protAt = 0; if (chk || protCode == 200 || !protAt || m - protAt > 600000UL) { protAt = m;   // UniFi Protect – ten sam klucz API
    String base = XU()["uniUrl"] | ""; while (base.endsWith("/")) base.remove(base.length() - 1); if (!base.startsWith("http")) base = "https://" + base;
    HTTPClient http; WiFiClientSecure sc; sc.setInsecure(); if (base.startsWith("https")) http.begin(sc, base + "/proxy/protect/integration/v1/cameras"); else http.begin(base + "/proxy/protect/integration/v1/cameras");
    http.addHeader("X-API-KEY", XU()["uniKey"] | ""); http.setTimeout(8000);
    protCode = hGET(http, "UniFi"); if (protCode == 200) { JsonDocument f; JsonObject a = f.add<JsonObject>(); a["name"] = true; a["state"] = true; JsonDocument d;
      if (!hJson(http, d, &f)) { uwan.cam = uwan.camOn = 0; for (JsonObject c : d.as<JsonArray>()) { bool up = !strcmp(c["state"] | "", "CONNECTED");
          if (uwan.cam < 6) { uwan.camName[uwan.cam] = c["name"] | ""; uwan.camName[uwan.cam].toUpperCase(); uwan.camUp[uwan.cam] = up; } uwan.cam++; uwan.camOn += up; } } } http.end(); }
  uni.ok = true; uni.err = ""; uni.at = m;
}
