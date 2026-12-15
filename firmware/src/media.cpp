// Media: statystyki kanału YouTube (YouTube Data API v3, klucz w NVS – nie wraca do przeglądarki)
#include "app.h"
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
YtStats yt;
static String ytKey() { Preferences p; p.begin("yt", true); String k = p.getString("k", ""); p.end(); return k; }
bool ytHasKey() { return ytKey().length() > 0; }
void mediaLoop() {
  static uint32_t last = 0; if (WiFi.status() != WL_CONNECTED) return;
  String on = "," + cfg.on + ","; if (on.indexOf(",m_yt") < 0 && on.indexOf(",m_goal,") < 0) return;
  if (last && millis() - last < 900000UL) return; last = millis();
  JsonDocument x; deserializeJson(x, cfg.extra); String ch = x["ytChan"] | ""; String key = ytKey(); if (!ch.length() || !key.length()) return;
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); h.begin(sc, "https://www.googleapis.com/youtube/v3/channels?part=statistics,snippet&id=" + ch + "&key=" + key); h.setTimeout(10000);
  if (hGET(h, "YouTube") == 200) { JsonDocument f; f["items"][0]["statistics"] = true; f["items"][0]["snippet"]["title"] = true; JsonDocument d;
    if (!deserializeJson(d, h.getStream(), DeserializationOption::Filter(f))) { JsonObject st = d["items"][0]["statistics"];
      long subs = atol(st["subscriberCount"] | "0"); long views = atol(st["viewCount"] | "0"); struct tm lt; getLocalTime(&lt, 0);
      if (yt.day != lt.tm_yday) { yt.day = lt.tm_yday; yt.subs0 = subs; yt.views0 = views; }   // początek dnia – do „+X dziś”
      yt.subs = subs; yt.views = views; yt.videos = atol(st["videoCount"] | "0"); yt.title = d["items"][0]["snippet"]["title"] | ""; yt.ok = true; yt.err = ""; } }
  else yt.err = "YOUTUBE: BŁĄD";
  h.end(); }
