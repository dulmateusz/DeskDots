// Social: Twitch Helix (client credentials), Steam Web API (GetPlayerSummaries), podcast z RSS – co 5 min (podcast co 30 min)
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
Social soc;
static JsonDocument& XS() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
static String up(String s) { s.toUpperCase(); return s; }
static String twTok; static uint32_t twTokAt = 0;
static bool twGet(const String& path, JsonDocument& d, JsonDocument& f) { String id = XS()["twId"] | ""; HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); h.begin(sc, "https://api.twitch.tv/helix/" + path);
  h.addHeader("Client-Id", id); h.addHeader("Authorization", "Bearer " + twTok); h.setTimeout(8000); int c = hGET(h, "Twitch"); bool ok = c == 200 && !deserializeJson(d, h.getStream(), DeserializationOption::Filter(f)); if (c == 401) twTok = ""; if (!ok) soc.twErr = "HTTP " + String(c); h.end(); return ok; }
static void twitch() {
  String id = XS()["twId"] | "", sec = XS()["twSec"] | "", login = XS()["twUser"] | ""; login.toLowerCase(); if (!id.length() || !sec.length() || !login.length()) return;
  if (!twTok.length() || millis() - twTokAt > 40UL * 86400000UL) { HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); h.begin(sc, "https://id.twitch.tv/oauth2/token"); h.addHeader("Content-Type", "application/x-www-form-urlencoded");
    h.useHTTP10(true); int c = h.POST("client_id=" + id + "&client_secret=" + sec + "&grant_type=client_credentials"); if (c == 200) { JsonDocument d; if (!deserializeJson(d, h.getStream())) { twTok = d["access_token"] | ""; twTokAt = millis(); } } else soc.twErr = "TOKEN " + String(c); h.end(); if (!twTok.length()) return; }
  static String uid, uidFor; if (uidFor != login) { JsonDocument f; f["data"][0]["id"] = true; JsonDocument d; if (!twGet("users?login=" + login, d, f)) return; uid = d["data"][0]["id"] | ""; uidFor = login; if (!uid.length()) { soc.twErr = "NO USER"; return; } }
  { JsonDocument f; JsonObject a = f["data"].add<JsonObject>(); a["game_name"] = true; a["title"] = true; a["viewer_count"] = true; JsonDocument d; if (!twGet("streams?user_id=" + uid, d, f)) return;
    JsonObject s = d["data"][0]; soc.twLive = !s.isNull(); soc.twView = s["viewer_count"] | 0; soc.twGame = up(s["game_name"] | ""); soc.twTitle = up(s["title"] | ""); }
  { JsonDocument f; f["total"] = true; JsonDocument d; if (twGet("channels/followers?broadcaster_id=" + uid, d, f)) soc.twFol = d["total"] | -1L; }
  soc.twOk = true; soc.twErr = ""; }
static void steam() {
  String key = XS()["steamKey"] | "", sid = XS()["steamId"] | ""; if (!key.length() || !sid.length()) return;
  HTTPClient h; h.begin("http://api.steampowered.com/ISteamUser/GetPlayerSummaries/v0002/?key=" + key + "&steamids=" + sid); h.setTimeout(8000); int c = hGET(h, "Steam");
  if (c == 200) { JsonDocument f; JsonObject a = f["response"]["players"].add<JsonObject>(); a["personaname"] = true; a["gameextrainfo"] = true; a["personastate"] = true; JsonDocument d;
    if (!deserializeJson(d, h.getStream(), DeserializationOption::Filter(f))) { JsonObject p = d["response"]["players"][0]; String g = up(p["gameextrainfo"] | "");
      if (g.length() && g != soc.stGame) soc.stSince = millis(); if (!g.length()) soc.stSince = 0; soc.stGame = g; soc.stName = up(p["personaname"] | ""); soc.stState = p["personastate"] | 0; soc.stOk = true; soc.stErr = ""; } }
  else soc.stErr = "HTTP " + String(c); h.end(); }
static String tag(const String& x, const char* t, int from = 0) { String o = String("<") + t, c = String("</") + t + ">"; int a = x.indexOf(o, from); if (a < 0) return ""; a = x.indexOf('>', a) + 1; int b = x.indexOf(c, a); if (b < 0) return "";
  String v = x.substring(a, b); if (v.startsWith("<![CDATA[")) v = v.substring(9, v.length() - 3); v.trim(); return v; }
static void podcast() {   // czytamy tylko początek kanału (do pierwszego </item>), żeby nie trzymać całego RSS w pamięci
  String url = XS()["podRss"] | ""; if (!url.length()) return; HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); if (url.startsWith("https")) h.begin(sc, url); else h.begin(url);
  h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(9000); if (hGET(h, "Podcast") != 200) { h.end(); return; }
  WiFiClient* st = h.getStreamPtr(); String x; uint32_t t0 = millis(); while (x.length() < 24000 && millis() - t0 < 8000 && (st->connected() || st->available())) { while (st->available()) { x += (char)st->read(); }
    if (x.indexOf("</item>") > 0) break; delay(5); } h.end();
  int it = x.indexOf("<item"); if (it < 0) return; soc.podShow = up(tag(x.substring(0, it), "title")); String item = x.substring(it); soc.podTitle = up(tag(item, "title"));
  String pd = tag(item, "pubDate"); soc.podDate = pd.length() > 16 ? pd.substring(5, 16) : pd; String du = tag(item, "itunes:duration"); int c1 = du.indexOf(':'), c2 = du.lastIndexOf(':');
  soc.podMin = c1 < 0 ? du.toInt() / 60 : c1 == c2 ? du.toInt() : du.toInt() * 60 + du.substring(c1 + 1).toInt(); soc.podOk = soc.podTitle.length() > 0; }
void socialLoop() {
  static uint32_t a = 0, b = 0, c = 0; uint32_t m = millis(); if (!ts.synced || WiFi.status() != WL_CONNECTED) return; String on = "," + cfg.on;
  if (on.indexOf(",m_tw") >= 0 && (!a || m - a > 300000UL)) { a = m; twitch(); return; }
  if (on.indexOf(",m_game") >= 0 && (!b || m - b > 120000UL)) { b = m; steam(); return; }
  if (on.indexOf(",m_pod") >= 0 && (!c || m - c > 1800000UL)) { c = m; podcast(); return; }
}
