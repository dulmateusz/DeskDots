// Dojazd do pracy: TomTom Search (adres → współrzędne, zapamiętane) + TomTom Routing z korkami.
// Pyta co 5 min, tylko gdy ekran dojazdu jest w rotacji i tylko w godzinach ustawionych dla danej osoby.
#include "app.h"
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

Commute COM[4]; int comN = 0;

static String ttKey() { Preferences p; p.begin("tt", true); String k = p.getString("k", ""); p.end(); return k; }
static String urlE(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (size_t i = 0; i < s.length(); i++) { uint8_t c = s[i];
  if (isalnum(c) || c == '-' || c == '.' || c == '_') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }
static bool getJ(const String& url, JsonDocument& d, JsonDocument* f = nullptr) {
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); h.begin(sc, url); h.setTimeout(10000); bool ok = false;
  if (hGET(h, "Dojazd") == 200) ok = !(f ? deserializeJson(d, h.getStream(), DeserializationOption::Filter(*f)) : deserializeJson(d, h.getStream())); h.end(); return ok; }
// adres → "lat,lon" (pamięć podręczna w NVS, klucz = skrót adresu)
static String geo(const String& addr, const String& key) {
  if (!addr.length()) return ""; uint32_t hsh = 5381; for (size_t i = 0; i < addr.length(); i++) hsh = hsh * 33 + (uint8_t)addr[i];
  char k[12]; snprintf(k, sizeof k, "g%08x", (unsigned)hsh); Preferences p; p.begin("geo", false); String v = p.getString(k, "");
  if (!v.length()) { JsonDocument f; f["results"][0]["position"] = true; JsonDocument d;
    if (getJ("https://api.tomtom.com/search/2/geocode/" + urlE(addr) + ".json?limit=1&countrySet=PL&language=pl-PL&key=" + key, d, &f)) {
      JsonObject pos = d["results"][0]["position"]; if (!pos.isNull()) { v = String((float)pos["lat"], 5) + "," + String((float)pos["lon"], 5); p.putString(k, v); } } }
  p.end(); return v; }

static void fetchCommute() {
  JsonDocument x; deserializeJson(x, cfg.extra); JsonDocument c; deserializeJson(c, x["commute"] | "[]");
  String home = x["comHome"] | ""; if (!home.length()) home = String((const char*)(x["trashStreet"] | "")) + " " + String((const char*)(x["trashNo"] | "")) + ", " + (String((const char*)(x["trashCity"] | "gdansk")) == "gdynia" ? "Gdynia" : "Gdańsk");
  String key = ttKey(); struct tm lt; getLocalTime(&lt, 0); comN = 0;
  for (JsonObject p : c.as<JsonArray>()) { if (comN >= 4) break; Commute& m = COM[comN]; String nm = p["n"] | ""; if (!nm.length()) continue;
    String oldN = m.n; m.n = nm; m.ic = p["ic"] | "office"; m.mode = p["mode"] | "car"; m.from = p["from"] | 6; m.till = p["till"] | 9; comN++;
    bool inWin = m.from <= m.till ? (lt.tm_hour >= m.from && lt.tm_hour <= m.till) : (lt.tm_hour >= m.from || lt.tm_hour <= m.till);
    if (oldN != nm) m.ok = false; m.active = inWin;
    if (!key.length() || !inWin) continue; String to = p["to"] | ""; String a = geo(home, key), b = geo(to, key); if (!a.length() || !b.length()) { m.err = "ADRES?"; continue; }
    String mode = m.mode == "bike" ? "bicycle" : "car";
    JsonDocument f; f["routes"][0]["summary"]["travelTimeInSeconds"] = true; f["routes"][0]["summary"]["noTrafficTravelTimeInSeconds"] = true; f["routes"][0]["summary"]["trafficDelayInSeconds"] = true; JsonDocument d;
    if (!getJ("https://api.tomtom.com/routing/1/calculateRoute/" + a + ":" + b + "/json?traffic=true&travelMode=" + mode + "&key=" + key, d, &f)) { m.err = "BRAK DANYCH"; continue; }
    JsonObject s = d["routes"][0]["summary"]; int tt = s["travelTimeInSeconds"] | 0, nt = s["noTrafficTravelTimeInSeconds"] | tt;
    if (m.mode == "bus") { tt = tt * 16 / 10 + 300; nt = nt * 16 / 10 + 300; }     // komunikacja – szacunek (dojście + przesiadka), bez rozkładu
    m.m = (tt + 30) / 60; m.norm = max(1, (nt + 30) / 60); m.ok = tt > 0; m.err = ""; m.at = millis(); }
}
void commuteLoop() {
  static uint32_t last = 0; if (!ts.synced || WiFi.status() != WL_CONNECTED) return;
  String on = "," + cfg.on + ","; if (on.indexOf(",h_commute,") < 0 && on.indexOf(",x_commute,") < 0 && on.indexOf(",x_custom,") < 0) return;
  if (last && millis() - last < 300000UL && cfgRev == 0) return; static uint32_t rev = 0; if (last && millis() - last < 300000UL && rev == cfgRev) return;
  last = millis(); rev = cfgRev; fetchCommute(); }
bool commuteHasKey() { return ttKey().length() > 0; }
