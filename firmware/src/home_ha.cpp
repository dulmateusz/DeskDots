// Home Assistant REST: /api/states/<encja> – po jednej encji co 1,5 s, pełny obieg co 60 s
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
Home home;
static JsonDocument& XH() { static JsonDocument d; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { d.clear(); deserializeJson(d, cfg.extra); rev = cfgRev; } return d; }
static int parse(const char* key, HaE* out, int mx) {   // "climate.salon=SALON, light.kuchnia"
  String s = XH()[key] | ""; s += ","; int n = 0;
  while (s.length() && n < mx) { int p = s.indexOf(','); String e = s.substring(0, p); s = s.substring(p + 1); e.trim(); if (!e.length()) continue; int q = e.indexOf('=');
    String id = q > 0 ? e.substring(0, q) : e, nm = q > 0 ? e.substring(q + 1) : ""; id.trim(); nm.trim(); nm.toUpperCase();
    if (out[n].id != id) { out[n] = HaE(); out[n].id = id; } if (nm.length()) out[n].name = nm; n++; }
  for (int i = n; i < mx; i++) out[i] = HaE(); return n; }
static bool fetch(HaE& e) {
  if (!e.id.length()) return false; String base = cfg.haUrl; while (base.endsWith("/")) base.remove(base.length() - 1);
  HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); if (base.startsWith("https")) h.begin(sc, base + "/api/states/" + e.id); else h.begin(base + "/api/states/" + e.id);
  h.addHeader("Authorization", "Bearer " + cfg.haToken); h.setTimeout(4000); bool ok = false;
  if (hGET(h, "Home Assist.") == 200) { JsonDocument f; f["state"] = true; JsonObject a = f["attributes"].to<JsonObject>(); for (const char* k : {"friendly_name","current_temperature","temperature","battery_level","hvac_action"}) a[k] = true;
    JsonDocument d; if (!deserializeJson(d, h.getStream(), DeserializationOption::Filter(f))) { ok = true; e.st = d["state"] | "?";
      String fn = d["attributes"]["friendly_name"] | e.id.c_str(); fn.toUpperCase();
      if (!e.name.length() || e.name == e.st) e.name = fn;
      JsonObject at = d["attributes"]; e.a = at["current_temperature"].isNull() ? (at["battery_level"].isNull() ? e.st.toFloat() : at["battery_level"].as<float>()) : at["current_temperature"].as<float>();
      e.b = at["temperature"].isNull() ? NAN : at["temperature"].as<float>(); if (!strcmp(at["hvac_action"] | "", "heating")) e.b = fabsf(e.b) + 1000; } }   // +1000 = grzeje teraz
  h.end(); return ok; }
void homeLoop() {
  static uint32_t cycle = 0, gap = 0; static int step = -1; uint32_t m = millis();
  if (!cfg.haUrl.length() || !cfg.haToken.length() || WiFi.status() != WL_CONNECTED) return; String on = "," + cfg.on;
  if (on.indexOf(",h_heat") < 0 && on.indexOf(",h_lights") < 0 && on.indexOf(",h_doors") < 0 && on.indexOf(",h_alarm") < 0 && on.indexOf(",h_vac") < 0 && on.indexOf(",h_solar") < 0 && on.indexOf(",h_power") < 0 && on.indexOf(",x_home") < 0 && on.indexOf(",m_tt") < 0 && on.indexOf(",m_ig") < 0 && on.indexOf(",m_x") < 0 && on.indexOf(",m_li") < 0) return;
  if (step < 0) { if (cycle && m - cycle < 60000UL) return; cycle = m; step = 0;
    home.heatN = parse("haHeat", home.heat, 6); home.lightN = parse("haLights", home.light, 8); home.doorN = parse("haDoors", home.door, 8);
    parse("haAlarm", &home.alarm, 1); parse("haVac", &home.vac, 1); parse("haPv", home.pv, 2); parse("haPow", home.pow, 2); parse("haTt", &home.soc[0], 1); parse("haIg", &home.soc[1], 1); parse("haX", &home.soc[2], 1); parse("haLi", &home.soc[3], 1); }
  if (m - gap < 1500) return; gap = m;
  HaE* L[40]; int n = 0; for (int i = 0; i < home.heatN; i++) L[n++] = &home.heat[i]; for (int i = 0; i < home.lightN; i++) L[n++] = &home.light[i]; for (int i = 0; i < home.doorN; i++) L[n++] = &home.door[i];
  L[n++] = &home.alarm; L[n++] = &home.vac; L[n++] = &home.pv[0]; L[n++] = &home.pv[1]; L[n++] = &home.pow[0]; L[n++] = &home.pow[1]; for (int i = 0; i < 4; i++) L[n++] = &home.soc[i];
  while (step < n && !L[step]->id.length()) step++; if (step >= n) { step = -1; home.at = m; return; }
  if (fetch(*L[step])) home.any = true; step++;
}
