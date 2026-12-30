// Dojazd do pracy: TomTom Search (adres → współrzędne, zapamiętane) + TomTom Routing z korkami.
// Pyta co 5 min, tylko gdy ekran dojazdu jest w rotacji i tylko w godzinach ustawionych dla danej osoby.
#include "app.h"
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

Commute PSVAR(Commute, [4], COM); int comN = 0;
// godziny osoby: kilka przedziałów „06:00-09:00+15:00-17:00”, puste = cała doba
bool comActive(const Commute& m) { struct tm q; if (!nowTm(&q)) return false; int in = m.hr.length() ? hrIn(m.hr.c_str(), q.tm_hour * 60 + q.tm_min) : 1; if (!in) return false;
  return !m.wd || !dayOff(time(nullptr) - (in == 2 ? 86400 : 0)); }   // tylko dni robocze: po północy liczy się dzień, w którym okno się zaczęło
bool comAny() { for (int i = 0; i < comN; i++) if (COM[i].n.length() && comActive(COM[i])) return true; return false; }

static String ttKey() { if (cfg.extra.indexOf("\"ttDis\":true") >= 0) return ""; Preferences p; p.begin("tt", true); String k = p.getString("k", ""); p.end(); return k; }
static String urlE(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (size_t i = 0; i < s.length(); i++) { uint8_t c = s[i];
  if (isalnum(c) || c == '-' || c == '.' || c == '_') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }
static int lastCode = 0; static volatile bool cForce = false, cBusy = false; static String cSnap; static SemaphoreHandle_t cM = xSemaphoreCreateMutex();
void commuteForce() { cBusy = true; cForce = true; }
String commuteStatus() { String s; xSemaphoreTake(cM, portMAX_DELAY); s = cSnap; xSemaphoreGive(cM); return String("{\"busy\":") + (cBusy ? "true" : "false") + ",\"key\":" + (commuteHasKey() ? "true" : "false") + (s.length() ? ",\"r\":" + s : String("")) + "}"; }
static bool getJ(const String& url, JsonDocument& d, JsonDocument* f = nullptr) {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, url); h.setTimeout(10000); bool ok = false;
  lastCode = hGET(h, "Dojazd"); if (lastCode == 200) ok = !(f ? hJson(h, d, f) : hJson(h, d)); h.end(); return ok; }
// adres → "lat,lon" (pamięć podręczna w NVS, klucz = skrót adresu)
static String geo(const String& addr, const String& key) {
  if (!addr.length()) return ""; uint32_t hsh = 5381; for (size_t i = 0; i < addr.length(); i++) hsh = hsh * 33 + (uint8_t)addr[i];
  char k[12]; snprintf(k, sizeof k, "g%08x", (unsigned)hsh); Preferences p; p.begin("geo", false); String v = p.getString(k, "");
  if (!v.length()) { JsonDocument f; f["results"][0]["position"] = true; JsonDocument d;
    if (getJ("https://api.tomtom.com/search/2/geocode/" + urlE(addr) + ".json?limit=1&countrySet=PL&language=pl-PL&key=" + key, d, &f)) {
      JsonObject pos = d["results"][0]["position"]; if (!pos.isNull()) { v = String((float)pos["lat"], 5) + "," + String((float)pos["lon"], 5); p.putString(k, v); } } }
  p.end(); return v; }

static void fetchCommute(bool all) {   // all = sprawdzenie z panelu albo podgląd: także poza godzinami
  JsonDocument rs; JsonArray ra = rs.to<JsonArray>();
  JsonDocument x; deserializeJson(x, cfg.extra); JsonDocument c; deserializeJson(c, x["commute"] | "[]");
  String home = x["comHome"] | ""; if (!home.length()) home = String((const char*)(x["trashStreet"] | "")) + " " + String((const char*)(x["trashNo"] | "")) + ", " + (String((const char*)(x["trashCity"] | "gdansk")) == "gdynia" ? "Gdynia" : "Gdańsk");
  String key = ttKey(); struct tm lt; nowTm(&lt); comN = 0;
  for (JsonObject p : c.as<JsonArray>()) { if (comN >= 4) break; Commute& m = COM[comN]; String nm = p["n"] | ""; if (!nm.length()) continue;
    String oldN = m.n; m.n = nm; m.ic = p["ic"] | "office"; m.mode = p["mode"] | "car"; if (p["ad"] | false) m.hr = ""; else if (p["hr"].is<const char*>()) m.hr = p["hr"].as<const char*>(); else { char b[14]; snprintf(b, sizeof b, "%02d:00-%02d:00", (int)(p["from"] | 6) % 24, (int)(p["till"] | 9) % 24); m.hr = b; } m.wd = p["wd"] | false; comN++;
    bool inWin = comActive(m);
    if (oldN != nm) m.ok = false; m.active = inWin;
    if (!key.length() || (!inWin && !all)) continue; String to = p["to"] | ""; JsonObject o = ra.add<JsonObject>(); o["n"] = nm; lastCode = 0;
    String a = geo(home, key), b; if (a.length()) b = geo(to, key);
    if (!a.length() || !b.length()) { bool srv = lastCode != 0 && lastCode != 200; o["e"] = srv ? "http" : !a.length() ? "home" : "to"; o["c"] = lastCode; m.err = srv ? (lastCode == 403 || lastCode == 401 ? T("KLUCZ?","KEY?") : T("BRAK DANYCH","NO DATA")) : T("ADRES?","ADDRESS?"); m.ok = false; continue; }
    String mode = m.mode == "bike" ? "bicycle" : "car";
    JsonDocument f; f["routes"][0]["summary"]["travelTimeInSeconds"] = true; f["routes"][0]["summary"]["noTrafficTravelTimeInSeconds"] = true; f["routes"][0]["summary"]["trafficDelayInSeconds"] = true; JsonDocument d;
    if (!getJ("https://api.tomtom.com/routing/1/calculateRoute/" + a + ":" + b + "/json?traffic=true&travelMode=" + mode + "&key=" + key, d, &f)) { m.err = T("BRAK DANYCH","NO DATA"); o["e"] = "http"; o["c"] = lastCode; continue; }
    JsonObject s = d["routes"][0]["summary"]; int tt = s["travelTimeInSeconds"] | 0, nt = s["noTrafficTravelTimeInSeconds"] | tt;
    if (m.mode == "bus") { tt = tt * 16 / 10 + 300; nt = nt * 16 / 10 + 300; }     // komunikacja – szacunek (dojście + przesiadka), bez rozkładu
    m.m = (tt + 30) / 60; m.norm = max(1, (nt + 30) / 60); m.ok = tt > 0; m.err = ""; m.at = millis(); o["m"] = m.m; o["norm"] = m.norm; }
  String s; serializeJson(rs, s); xSemaphoreTake(cM, portMAX_DELAY); cSnap = s; xSemaphoreGive(cM);
}
void commuteLoop() {
  static uint32_t last = 0; if (!ts.synced || WiFi.status() != WL_CONNECTED) return;
  if (cForce) { cForce = false; fetchCommute(true); cBusy = false; return; }
  static uint32_t pvAt = 0; if (previewId.startsWith("h_commute") && (!pvAt || millis() - pvAt > 60000UL)) { pvAt = millis(); fetchCommute(true); return; }
  String on = onList(); if (on.indexOf(",h_commute") < 0) return;
  if (last && millis() - last < 300000UL && cfgRev == 0) return; static uint32_t rev = 0; if (last && millis() - last < 300000UL && rev == cfgRev) return;
  last = millis(); rev = cfgRev; fetchCommute(false); }
bool commuteHasKey() { return ttKey().length() > 0; }
