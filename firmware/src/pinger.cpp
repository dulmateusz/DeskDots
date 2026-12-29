// Ekran „Internet (ping)”: do 8 adresów, po jednym naraz, w tle (ICMP), tylko gdy ekran jest potrzebny
#include "app.h"
#include <ping/ping_sock.h>
#include <lwip/netdb.h>
PingH PSVAR(PingH, [8], PNG); int pngN = 0; static volatile bool busy = false; static volatile int cur = 0; static uint32_t busyAt = 0; static esp_ping_handle_t hd = nullptr;
static void done(int ms) { if (cur < 8) { PNG[cur].ms = ms; PNG[cur].at = millis(); } busy = false; }
static void okCb(esp_ping_handle_t h, void*) { uint32_t e = 0; esp_ping_get_profile(h, ESP_PING_PROF_TIMEGAP, &e, sizeof e); done(max(1, (int)e)); }
static void toCb(esp_ping_handle_t, void*) { done(-1); }
static volatile uint32_t asked = 0;   // panel otwarty na ustawieniach pingu
String pingJson() { asked = millis(); JsonDocument d; JsonArray a = d.to<JsonArray>(); for (int i = 0; i < pngN; i++) { JsonObject o = a.add<JsonObject>(); o["h"] = PNG[i].host; if (PNG[i].at) o["ms"] = PNG[i].ms; } String s; serializeJson(d, s); return s; }
void pingLoop() {
  static String was; static uint32_t last = 0; if (WiFi.status() != WL_CONNECTED) return;
  if (!(onList().indexOf(",s_ping,") >= 0 || ("," + cfg.on).indexOf(",u_now") >= 0 || ("," + cfg.on).indexOf(",u_hub") >= 0 || currentId == "s_ping" || currentId == "u_now" || currentId == "u_hub" || (asked && millis() - asked < 8000))) return;
  JsonDocument x; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { rev = cfgRev; deserializeJson(x, cfg.extra); String s = x["pingL"] | ""; bool lst = s.length() > 2; if (!lst) s = x["pingHost"] | "1.1.1.1"; if (s != was) { was = s; pngN = 0;
      if (lst) { JsonDocument l; deserializeJson(l, s); for (JsonObject o : l.as<JsonArray>()) { String h = o["h"] | ""; h.trim(); if (h.length() && (o["on"] | 1) && pngN < 8) { PNG[pngN] = PingH{h, 0, 0}; PNG[pngN++].name = o["n"] | ""; } } s = ""; } else s += ",";
      while (s.length() && pngN < 8) { int p = s.indexOf(','); String h = s.substring(0, p); h.trim(); s = s.substring(p + 1); if (h.length()) PNG[pngN++] = PingH{h, 0, 0}; } cur = 0; last = 0; } }
  if (busy) { if (millis() - busyAt > 4000) done(-1); return; }
  if (!pngN || (last && millis() - last < 1500)) return; last = millis(); if (hd) { esp_ping_stop(hd); esp_ping_delete_session(hd); hd = nullptr; }
  cur = (cur + 1) % pngN; IPAddress ip; if (!ip.fromString(PNG[cur].host) && !WiFi.hostByName(PNG[cur].host.c_str(), ip)) { done(-1); return; }
  esp_ping_config_t c = ESP_PING_DEFAULT_CONFIG(); c.count = 1; c.timeout_ms = 1500; c.task_stack_size = 3072; ip_addr_t a; ipaddr_aton(ip.toString().c_str(), &a); c.target_addr = a;
  esp_ping_callbacks_t cb = {}; cb.on_ping_success = okCb; cb.on_ping_timeout = toCb; if (esp_ping_new_session(&c, &cb, &hd) != ESP_OK) { hd = nullptr; return; } busy = true; busyAt = millis(); esp_ping_start(hd);
}
