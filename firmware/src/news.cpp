// Wiadomości z kanałów RSS i Atom: do 6 źródeł, z każdego 5 najnowszych nagłówków. Pobieranie w zadaniu w tle, wynik przejmuje pętla główna.
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
NewsSrc* news = nullptr; int newsN = 0;
String rssTag(const String& x, const char* t, int from) { String o = String("<") + t, c = String("</") + t + ">"; int a = x.indexOf(o, from); if (a < 0) return ""; a = x.indexOf('>', a) + 1; int b = x.indexOf(c, a); if (b < 0) return "";
  String v = x.substring(a, b); if (v.startsWith("<![CDATA[")) v = v.substring(9, v.length() - 3); v.trim(); return v; }
static String unXml(String v) { static const char* E[][2] = {{"&quot;","\""},{"&apos;","'"},{"&#39;","'"},{"&#039;","'"},{"&lt;","<"},{"&gt;",">"},{"&nbsp;"," "},{"&#8211;","-"},{"&#8222;","\""},{"&#8221;","\""},{"&amp;","&"}}; for (auto& e : E) v.replace(e[0], e[1]); return v; }
String rssText(const String& x, const char* t) { String v = unXml(rssTag(x, t)); for (const char* q : {"\"", "„", "”", "“", "«", "»"}) v.replace(q, ""); v.toUpperCase(); return v; }

static NewsSrc* R = nullptr; static volatile bool run = false, rdy = false;
bool rssRead(const String& url, const char* lab, int want, String& x, bool& pod, String& err) {   // tylko początek kanału, żeby nie trzymać całego w pamięci
  WiFiClientSecure sc; WiFiClient pl; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); if (url.startsWith("https")) h.begin(sc, url); else h.begin(pl, url);
  h.setUserAgent("Mozilla/5.0 (compatible; DeskDots RSS)"); h.addHeader("Accept", "application/rss+xml, application/atom+xml, application/xml, text/xml, */*"); h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(9000);
  int code = hGET(h, lab); if (code != 200) { h.end(); err = code > 0 ? "HTTP " + String(code) : String("BRAK POŁĄCZENIA"); return false; }
  WiFiClient* st = h.getStreamPtr(); x = ""; x.reserve(8192); uint32_t t0 = millis(); int items = 0, from = 0; pod = false; uint8_t* buf = (uint8_t*)malloc(1024); if (!buf) { h.end(); return false; }
  while (x.length() < 60000 && millis() - t0 < 8000 && (st->connected() || st->available())) { int n = min(1024, st->available()); if (n <= 0) { delay(5); continue; } n = st->read(buf, n); if (n > 0) x.concat((const char*)buf, n);
    for (;;) { int a = x.indexOf("</item>", from), b = x.indexOf("</entry>", from); int k = a < 0 ? b : b < 0 ? a : min(a, b); if (k < 0) break; items++; from = k + 7; } pod = x.indexOf("itunes:") > 0 || x.indexOf("\"audio/") > 0; if (items >= (pod ? 1 : want)) break; }
  free(buf); h.end(); if (x.indexOf("<item") < 0 && x.indexOf("<entry") < 0) { err = "TO NIE JEST KANAŁ RSS"; return false; } err = ""; return true; }
int rssItems(const String& x, String* t, String* hm, int mx) { bool at = x.indexOf("<item") < 0; const char *o = at ? "<entry" : "<item", *c = at ? "</entry>" : "</item>"; int n = 0; for (int p = x.indexOf(o); p >= 0 && n < mx;) { int e = x.indexOf(c, p); if (e < 0) break; String q = x.substring(p, e), z = rssTag(q, at ? "updated" : "pubDate"), tt = rssText(q, "title"); int k = z.indexOf(':'); if (tt.length()) { t[n] = tt; hm[n++] = k > 1 ? z.substring(k - 2, k + 3) : String(""); } p = x.indexOf(o, e); } return n; }
static void job(void*) { String x; bool pod; R->ok = rssRead(R->url, "Wiadomości RSS", 5, x, pod, R->err); if (R->ok) { int a = x.indexOf("<item"); if (a < 0) a = x.indexOf("<entry"); R->show = rssText(x.substring(0, a), "title"); R->n = rssItems(x, R->t, R->h, 5); if (!R->n) { R->ok = false; R->err = "BRAK NAGŁÓWKÓW"; } } rdy = true; run = false; }
static void parse() {   // lista z ustawień; dane źródeł, które zostały, nie znikają
  JsonDocument x; deserializeJson(x, cfg.extra); static NewsSrc* B = psArr<NewsSrc>(NEWS_MAX); int n = 0; for (JsonObject o : x["rss"].as<JsonArray>()) { String u = o["u"] | "", nm = o["n"] | ""; u.trim(); nm.trim(); nm.toUpperCase(); if (!u.startsWith("http") || n >= NEWS_MAX) continue; NewsSrc s; for (int i = 0; i < newsN; i++) if (news[i].url == u) s = news[i]; s.url = u; s.name = nm; B[n++] = s; } for (int i = 0; i < n; i++) news[i] = B[i]; newsN = n; }
void newsAdopt(const String& url) {   // kanał z wiadomościami wpisany dawniej w polu podcastu: przenieś do wiadomości i zamień ekran
  JsonDocument x; deserializeJson(x, cfg.extra); if (!x.is<JsonObject>()) x.to<JsonObject>(); bool has = false; for (JsonObject o : x["rss"].as<JsonArray>()) has |= url == (o["u"] | ""); if (!has) { JsonObject o = x["rss"].add<JsonObject>(); o["n"] = ""; o["u"] = url; } x.remove("podRss"); cfg.extra = ""; serializeJson(x, cfg.extra); cfg.on.replace("m_pod", "m_news"); saveSettings(); devLog(0, "Wiadomości RSS", "Kanał z wiadomościami przeniesiony z podcastu"); }
void newsLoop() {
  if (!news) { news = psArr<NewsSrc>(NEWS_MAX); R = psArr<NewsSrc>(1); } uint32_t m = millis();
  if (rdy) { rdy = false; for (int i = 0; i < newsN; i++) if (news[i].url == R->url) { NewsSrc& s = news[i]; if (R->ok) { s.show = R->show; s.n = R->n; for (int k = 0; k < 5; k++) { s.t[k] = R->t[k]; s.h[k] = R->h[k]; } s.ok = true; s.err = ""; } else s.err = R->err; s.at = m | 1; s.gap = R->ok ? 600000UL : 120000UL; } }
  static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { rev = cfgRev; parse(); }
  if (run || !newsN || !ts.synced || WiFi.status() != WL_CONNECTED || onList().indexOf(",m_news") < 0) return;
  for (int i = 0; i < newsN; i++) if (!news[i].at || m - news[i].at > news[i].gap) { R->url = news[i].url; R->n = 0; run = true; if (!netRun(job, "rss")) { run = false; news[i].at = m | 1; news[i].gap = 15000; } return; } }
