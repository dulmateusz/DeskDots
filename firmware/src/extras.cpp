// Imieniny, rowery MEVO, komunikaty ZTM Gdańsk i sprawdzanie aktualizacji z własnego manifestu
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <HTTPUpdate.h>
#include <ArduinoJson.h>
Extras ext;
static const char* DEF_UPD = "https://github.com/dulmateusz/DeskDots/releases/latest/download/deskdots.json";   // wydania z GitHuba (Actions)
static JsonDocument& XE() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
static bool onScr(const char* id) { return (onList()).indexOf(String(",") + id) >= 0; }
static void names() {
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://nameday.abalin.net/api/V2/today?country=pl&timezone=Europe%2FWarsaw"); h.setTimeout(8000);
  if (hGET(h, "Imieniny") == 200) { JsonDocument f; f["data"]["pl"] = true; JsonDocument d; if (!hJson(h, d, &f)) { ext.names = d["data"]["pl"] | ""; ext.names.toUpperCase();
      time_t s = time(nullptr); struct tm a; localtime_r(&s, &a); ext.namesDay = a.tm_yday; } } h.end(); }
static void bikes() {   // station_status.json ma ~270 KB – czytamy strumieniem i wyciągamy tylko nasze stacje
  JsonDocument t; deserializeJson(t, String(XE()["mevo"] | "[]")); ext.bikeN = 0; for (JsonObject o : t.as<JsonArray>()) { if (ext.bikeN >= 3) break; auto& b = ext.bike[ext.bikeN++]; b.id = o["id"] | ""; b.n = o["n"] | ""; b.n.toUpperCase(); b.bikes = -1; }
  if (!ext.bikeN) return; HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://gbfs.urbansharing.com/rowermevo.pl/station_status.json"); h.setTimeout(10000);
  if (hGET(h, "MEVO") != 200) { h.end(); return; } WiFiClient* st = h.getStreamPtr(); String buf; uint32_t t0 = millis(); int found = 0;
  auto num = [](const String& r, const char* k) { int p = r.indexOf(k); if (p < 0) return 0; p = r.indexOf(':', p) + 1; return (int)r.substring(p, p + 8).toInt(); };
  while ((st->connected() || st->available()) && millis() - t0 < 20000 && found < ext.bikeN) { if (!st->available()) { delay(2); continue; }
    char c = st->read(); buf += c; if (buf.length() < 1400) continue;
    for (int i = 0; i < ext.bikeN; i++) { auto& b = ext.bike[i]; if (b.bikes >= 0) continue; int p = buf.indexOf("\"station_id\": \"" + b.id + "\""); if (p < 0) p = buf.indexOf("\"station_id\":\"" + b.id + "\""); if (p < 0 || p > 700) continue;
      String r = buf.substring(p, p + 700); int e = r.indexOf("\"station_id\"", 5); if (e > 0) r = r.substring(0, e);
      b.bikes = num(r, "\"num_bikes_available\""); b.docks = num(r, "\"num_docks_available\""); int q = r.indexOf("\"ebike\""); b.ebikes = q > 0 ? num(r.substring(q), "\"count\"") : 0; found++; }
    buf = buf.substring(700); }
  h.end(); ext.bikeAt = millis(); }
static void alerts() {
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://ckan2.multimediagdansk.pl/displayMessages"); h.setTimeout(8000); if (hGET(h, "ZTM komunik.") != 200) { h.end(); return; }
  JsonDocument f; JsonObject a = f["displaysMsg"].add<JsonObject>(); a["displayName"] = true; a["messagePart1"] = true; a["messagePart2"] = true; JsonDocument d;
  if (!hJson(h, d, &f)) { ext.alertN = 0; String stop = deps.stop; stop.toUpperCase();
    for (JsonObject m : d["displaysMsg"].as<JsonArray>()) { if (ext.alertN >= 4) break; String nm = m["displayName"] | ""; nm.toUpperCase(); String msg = String((const char*)(m["messagePart1"] | "")) + " " + String((const char*)(m["messagePart2"] | "")); msg.trim(); msg.toUpperCase();
      bool dup = false; for (int i = 0; i < ext.alertN; i++) if (ext.alert[i].endsWith(msg)) dup = true; if (dup || !msg.length()) continue;
      bool mine = stop.length() && (nm.indexOf(stop.substring(0, min(8, (int)stop.length()))) >= 0); if (mine || ext.alertN < 4) ext.alert[ext.alertN++] = nm + ": " + msg; } }
  h.end(); }
// wersja rr.00ddmm.ggmm.nnn → liczba do porównania (rok, miesiąc, dzień, godzina, minuta, numer)
static uint64_t verKey(const String& v) { if (v.length() < 18) return 0; int rr = v.substring(0, 2).toInt(), dd = v.substring(5, 7).toInt(), mm = v.substring(7, 9).toInt(), hh = v.substring(10, 12).toInt(), mi = v.substring(12, 14).toInt(), n = v.substring(15).toInt();
  return ((((((uint64_t)rr * 100 + mm) * 100 + dd) * 100 + hh) * 100 + mi) * 1000) + n; }
void updCheckNow(bool install) {
  String url = XE()["updUrl"] | ""; if (!url.length()) url = DEF_UPD; if (url == "off") { ext.updErr = "OFF"; return; } if (!url.length()) { ext.updErr = "NO URL"; return; } HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); sc.setHandshakeTimeout(12); if (url.startsWith("https")) h.begin(sc, url); else h.begin(url);
  h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(8000); int c = hGET(h, "Aktualizacje"); if (c != 200) { ext.updErr = "HTTP " + String(c); h.end(); return; }
  JsonDocument d; if (hJson(h, d)) { ext.updErr = "JSON"; h.end(); return; } h.end();
  ext.updVer = d["version"] | ""; ext.updUrl = d["url"] | ""; ext.updNew = verKey(ext.updVer) > verKey(FW_VERSION) && ext.updUrl.length(); ext.updErr = ""; ext.updAt = millis();
  if (!install || !ext.updNew) return;
  httpUpdate.onProgress([](int cur, int tot) { otaPct = tot ? cur * 100 / tot : 0; static uint32_t f = 0; if (millis() - f > 60) { f = millis(); screensLoop(); displayFlush(); } });   // ekran aktualizacji też w trakcie httpUpdate.rebootOnUpdate(true);
  WiFiClientSecure s2; s2.setInsecure(); s2.setHandshakeTimeout(12); static WiFiClient plain; httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  histSave();
  t_httpUpdate_return r = ext.updUrl.startsWith("https") ? httpUpdate.update(s2, ext.updUrl) : httpUpdate.update(plain, ext.updUrl);
  otaPct = -1; if (r == HTTP_UPDATE_FAILED) ext.updErr = httpUpdate.getLastErrorString(); }
volatile bool updBusy = false; volatile int updReq = 0;   // 1 = sprawdź, 2 = sprawdź i zainstaluj (z panelu)
void extrasLoop() {
  if (updReq && WiFi.status() == WL_CONNECTED) { int r = updReq; updReq = 0; updCheckNow(r == 2); updBusy = false; return; }
  static uint32_t tN = 0, tB = 0, tA = 0, tU = 0; uint32_t m = millis(); if (!ts.synced || WiFi.status() != WL_CONNECTED) return;
  time_t s = time(nullptr); struct tm a; localtime_r(&s, &a);
  if ((onScr("d_names") || onScr("x_main") || onScr("x_family")) && ext.namesDay != a.tm_yday && (!tN || m - tN > 600000UL)) { tN = m; names(); return; }
  if (onScr("t_bike") && (!tB || m - tB > 120000UL)) { tB = m; bikes(); return; }
  if (onScr("t_alert") && (!tA || m - tA > 600000UL)) { tA = m; alerts(); return; }
  if (String(XE()["updUrl"] | "") != "off" && ((!tU && m > 60000UL) || (tU && m - tU > 86400000UL))) { tU = m; updCheckNow(XE()["updAuto"] | false); return; }
}
