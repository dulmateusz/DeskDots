// iCal: czytamy plik .ics strumieniowo, linia po linii (Google Calendar potrafi mieć kilka MB) – zostają wydarzenia z 120 dni
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
CalEv calEv[24]; int calN = 0;
static long dnum(int y, int m, int d) { if (m <= 2) { y--; m += 12; } return 365L * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 719469; }
static long todayDn() { time_t s = time(nullptr); struct tm a; localtime_r(&s, &a); return dnum(a.tm_year + 1900, a.tm_mon + 1, a.tm_mday); }
static char kindOf(String s) { s.toUpperCase(); if (s.indexOf("URODZIN") >= 0 || s.indexOf("BIRTHDAY") >= 0 || s.startsWith("U:")) return 'b'; if (s.indexOf("ROCZNIC") >= 0 || s.indexOf("ANNIVERS") >= 0) return 'a';
  if (s.indexOf("WAKACJE") >= 0 || s.indexOf("URLOP") >= 0 || s.indexOf("WYJAZD") >= 0 || s.indexOf("TRIP") >= 0 || s.startsWith("W:")) return 't'; return 'e'; }
static void add(const String& n, long dn, char k) { long td = todayDn(); if (dn < td || dn > td + 120) return;
  for (int i = 0; i < calN; i++) if (calEv[i].dn == dn && calEv[i].o == n) return;
  int i = calN < 24 ? calN++ : 23; if (i == 23 && calN == 24 && dn >= calEv[23].dn) return; calEv[i] = {n, dn, k, n, false};
  { JsonDocument x; deserializeJson(x, cfg.extra); JsonDocument ov; deserializeJson(ov, String(x["calOv"] | "{}"));   // poprawki z panelu: nazwa, rodzaj, ukrycie
    time_t s = (time_t)dn * 86400 + 43200; struct tm a; gmtime_r(&s, &a); char b[11]; strftime(b, sizeof b, "%Y-%m-%d", &a); JsonObject o = ov[n + "|" + b];
    if (!o.isNull()) { String nn = o["n"] | ""; nn.toUpperCase(); if (nn.length()) calEv[i].n = nn; const char* kk = o["k"] | ""; if (*kk) calEv[i].k = kk[0]; calEv[i].hid = o["h"] | false; } }
  for (int j = i; j > 0 && calEv[j].dn < calEv[j - 1].dn; j--) { CalEv t = calEv[j]; calEv[j] = calEv[j - 1]; calEv[j - 1] = t; } }
static void readCal(const String& url0, const String& only) {
  String url = url0; if (url.startsWith("webcal:")) url = "https:" + url.substring(7); HTTPClient h; WiFiClientSecure sc; sc.setInsecure();
  if (url.startsWith("https")) h.begin(sc, url); else h.begin(url); h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(10000); if (hGET(h, "Kalendarz") != 200) { h.end(); return; }
  WiFiClient* st = h.getStreamPtr(); String line, sum, ds; bool inEv = false, yearly = false; uint32_t t0 = millis(); long td = todayDn(); int ty = 0; { time_t s = time(nullptr); struct tm a; localtime_r(&s, &a); ty = a.tm_year + 1900; }
  auto handle = [&](const String& l) {
    if (l.startsWith("BEGIN:VEVENT")) { inEv = true; sum = ""; ds = ""; yearly = false; return; }
    if (!inEv) return;
    if (l.startsWith("SUMMARY")) { int c = l.indexOf(':'); sum = l.substring(c + 1); sum.replace("\\,", ","); sum.replace("\;", ";"); sum.trim(); }
    else if (l.startsWith("DTSTART")) { int c = l.indexOf(':'); ds = l.substring(c + 1); }
    else if (l.startsWith("RRULE") && l.indexOf("FREQ=YEARLY") >= 0) yearly = true;
    else if (l.startsWith("END:VEVENT")) { inEv = false; if (ds.length() < 8 || !sum.length()) return; String su = sum; su.toUpperCase();
      if (only.length()) { bool hit = false; String o = only + ","; while (o.length()) { int p = o.indexOf(','); String w = o.substring(0, p); w.trim(); w.toUpperCase(); o = o.substring(p + 1); if (w.length() && su.indexOf(w) >= 0) hit = true; } if (!hit) return; }
      int y = ds.substring(0, 4).toInt(), m = ds.substring(4, 6).toInt(), d = ds.substring(6, 8).toInt(); long dn = dnum(y, m, d);
      if (yearly) { dn = dnum(ty, m, d); if (dn < td) dn = dnum(ty + 1, m, d); }
      String nm = su; if (nm.length() > 2 && nm[1] == ':') nm = nm.substring(2); nm.trim(); add(nm, dn, kindOf(su)); } };
  String prev; while ((st->connected() || st->available()) && millis() - t0 < 25000) {
    if (!st->available()) { delay(2); continue; } char c = st->read(); if (c == '\r') continue;
    if (c == '\n') { if (line.startsWith(" ") || line.startsWith("\t")) { prev += line.substring(1); } else { if (prev.length()) handle(prev); prev = line; } line = ""; continue; }
    if (line.length() < 300) line += c; }
  if (prev.length()) handle(prev); h.end(); }
void calLoop() {
  static uint32_t last = 0; static int idx = 0; static uint32_t gap = 0; uint32_t m = millis(); if (!ts.synced || WiFi.status() != WL_CONNECTED) return;
  JsonDocument x; deserializeJson(x, cfg.extra); String all = x["icals"] | ""; if (!all.length()) { calN = 0; return; }
  if (idx == 0 && last && m - last < 1800000UL) return; if (m - gap < 3000) return; gap = m;
  String L[4]; int n = 0; String s = all + "|"; while (s.length() && n < 4) { int p = s.indexOf('|'); String u = s.substring(0, p); u.trim(); s = s.substring(p + 1); if (u.length()) L[n++] = u; }
  if (idx == 0) calN = 0; if (idx < n) { readCal(L[idx], x["calOnly"] | ""); idx++; } if (idx >= n) { idx = 0; last = m; } }
