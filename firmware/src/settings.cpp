#include "app.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
Settings cfg;
static Preferences pr;

uint32_t cfgRev = 1;
String ntCfgStr = "{}";   // harmonogram powiadomień z panelu (osobno w NVS „ntc”, nie mieści się w extra)
// ekrany usunięte w wydaniu 26.002912: zamiana na następców (działa też dla starej kopii ustawień)
static void migOn(String& on) { static const char* M[][2] = {{"x_sky","x_wx"},{"x_family","x_main"},{"x_unifi","x_net"},{"f_rates","f_eco"},{"f_infl","f_eco"},{"f_port","f_world"},{"c_ring","c_fill"},{"o_xmas","o_fest"},{"o_easter","o_fest"},{"o_ny","o_fest"},{"s_sig","s_rssi"},{"s_chip","s_heap"},{"s_ver","s_updchk"},{"s_dns","s_net"},{"s_qr","s_ip"},{"sp_eq","sp_wave"},{"c_seg","c_big"},{"c_flip","c_big"},{"c_bin","c_rule"},{"c_dots","c_grid"},{"k_board","k_aga"},{"d_hol","o_fest"},{"d_quote","d_word"},{"u_net","u_src"},{"u_aps","u_src"},{"u_apb","u_src"},{"u_devs","u_hw"},{"u_caml","u_hub"},{"u_cams","u_hub"},{"u_nvr","u_hub"},{"u_who","u_src"},{"u_new","u_rec"},{"u_apb","u_aps"},{"u_devs","u_gear"},{"u_caml","u_nvr"},{"u_cams","u_nvr"}};
  on = "," + on + ","; for (auto& m : M) { String a = String(",") + m[0] + ","; if (on.indexOf(a) >= 0) on.replace(a, on.indexOf(String(",") + m[1] + ",") >= 0 ? String(",") : String(",") + m[1] + ","); } on = on.substring(1, max(1, (int)on.length() - 1)); }
void loadSettings() {
  { Preferences p2; p2.begin("ntc", true); ntCfgStr = p2.getString("c", "{}"); p2.end(); }
  cfgRev++;
  pr.begin("deskdots", true);
  cfg.lang = pr.getString("lang", cfg.lang); cfg.panels = pr.getUChar("panels", cfg.panels);
  cfg.bri = pr.getUChar("bri", cfg.bri); cfg.dur = pr.getUChar("dur", cfg.dur); cfg.xmas = pr.getBool("xmas", cfg.xmas);
  cfg.on = pr.getString("on", cfg.on); migOn(cfg.on); cfg.goff = pr.getString("goff", cfg.goff);
  cfg.city = pr.getString("city", cfg.city); cfg.lat = pr.getFloat("lat", cfg.lat); cfg.lon = pr.getFloat("lon", cfg.lon);
  cfg.reverse = pr.getBool("rev", cfg.reverse); cfg.rot180 = pr.getBool("rot", cfg.rot180); cfg.fm6126 = pr.getBool("fm", cfg.fm6126);
  cfg.night = pr.getBool("night", cfg.night); cfg.nightBri = pr.getUChar("nbri", cfg.nightBri);
  cfg.nightFrom = pr.getUChar("nfrom", cfg.nightFrom); cfg.nightTo = pr.getUChar("nto", cfg.nightTo);
  cfg.gar = pr.getBool("gar", cfg.gar); cfg.garStop = pr.getUChar("gstop", cfg.garStop);
  cfg.ssid = pr.getString("ssid", ""); cfg.pass = pr.getString("pass", ""); cfg.host = pr.getString("host", cfg.host);

  cfg.tz = pr.getString("tz", cfg.tz);
  cfg.tzName = pr.getString("tzn", cfg.tzName);
  cfg.ntp = pr.getString("ntp", cfg.ntp);
  cfg.ntp2 = pr.getString("ntp2", cfg.ntp2);
  cfg.pin = pr.getString("pin", cfg.pin);
  cfg.motion = pr.getString("mot", cfg.motion);
  cfg.fxList = pr.getString("fx", cfg.fxList);
  cfg.stk = pr.getString("stk", cfg.stk);
  cfg.zones = pr.getString("zones", cfg.zones);
  cfg.boot = pr.getString("boot", cfg.boot);
  cfg.events = pr.getString("ev", cfg.events);
  cfg.locs = pr.getString("locs", cfg.locs);
  cfg.motionPin = pr.getUChar("mpin", cfg.motionPin);
  cfg.offAfter = pr.getUChar("off", cfg.offAfter);
  cfg.workS = pr.getUChar("ws", cfg.workS);
  cfg.workE = pr.getUChar("we", cfg.workE);
  cfg.h12 = pr.getBool("h12", cfg.h12);
  cfg.i2cOn = pr.getBool("i2c", cfg.i2cOn);
  cfg.autoBri = pr.getBool("abri", cfg.autoBri);
  cfg.wxCycle = pr.getBool("wxc", cfg.wxCycle);
  cfg.autoLoc = pr.getBool("aloc", cfg.autoLoc);
  cfg.extra = pr.getString("x", cfg.extra); { String e; if (LittleFS.begin(true)) { File q = LittleFS.open("/x.json", "r"); if (q) { e = q.readString(); q.close(); } } JsonDocument t; if (e.length() > 2 && !deserializeJson(t, e) && t.is<JsonObject>()) cfg.extra = e; }   // pełne ustawienia dodatkowe są w pliku
  cfg.ntpEvery = pr.getUShort("ntpe", cfg.ntpEvery); cfg.tOff = pr.getFloat("toff", cfg.tOff);
  pr.end();
  cfg.panels = constrain(cfg.panels, 1, 3);
}

void saveSettings() {
  pr.begin("deskdots", false);
  pr.putString("lang", cfg.lang); pr.putUChar("panels", cfg.panels); pr.putUChar("bri", cfg.bri); pr.putUChar("dur", cfg.dur);
  pr.putBool("xmas", cfg.xmas); pr.putString("on", cfg.on); pr.putString("goff", cfg.goff);
  pr.putString("city", cfg.city); pr.putFloat("lat", cfg.lat); pr.putFloat("lon", cfg.lon);
  pr.putBool("rev", cfg.reverse); pr.putBool("rot", cfg.rot180); pr.putBool("fm", cfg.fm6126);
  pr.putBool("night", cfg.night); pr.putUChar("nbri", cfg.nightBri); pr.putUChar("nfrom", cfg.nightFrom); pr.putUChar("nto", cfg.nightTo);
  pr.putBool("gar", cfg.gar); pr.putUChar("gstop", cfg.garStop);
  pr.putString("ssid", cfg.ssid); pr.putString("pass", cfg.pass); pr.putString("host", cfg.host);
  pr.putString("tz", cfg.tz);
  pr.putString("tzn", cfg.tzName);
  pr.putString("ntp", cfg.ntp);
  pr.putString("ntp2", cfg.ntp2);
  pr.putString("pin", cfg.pin);
  pr.putString("mot", cfg.motion);
  for (const char* k : {"haurl","hatok","haent"}) if (pr.isKey(k)) pr.remove(k);   // stare dane Home Assistant
  pr.putString("fx", cfg.fxList);
  pr.putString("stk", cfg.stk);
  pr.putString("zones", cfg.zones);
  pr.putString("boot", cfg.boot);
  pr.putString("ev", cfg.events);
  pr.putString("locs", cfg.locs);
  pr.putUChar("mpin", cfg.motionPin);
  pr.putUChar("off", cfg.offAfter);
  pr.putUChar("ws", cfg.workS);
  pr.putUChar("we", cfg.workE);
  pr.putBool("h12", cfg.h12);
  pr.putBool("i2c", cfg.i2cOn);
  pr.putBool("abri", cfg.autoBri);
  pr.putBool("wxc", cfg.wxCycle);
  pr.putBool("aloc", cfg.autoLoc);
  if (cfg.extra.length() < 3500) pr.putString("x", cfg.extra);
  { static String was; if (was != cfg.extra && LittleFS.begin(true)) { File q = LittleFS.open("/x.tmp", "w"); if (q) { size_t n = q.print(cfg.extra); q.close(); if (n == cfg.extra.length()) { LittleFS.remove("/x.json"); if (LittleFS.rename("/x.tmp", "/x.json")) was = cfg.extra; } } } }
  pr.putUShort("ntpe", cfg.ntpEvery); pr.putFloat("toff", cfg.tOff);
  pr.end(); cfgRev++;   // po zapisie: części programu, które zapamiętały ustawienia, czytają je jeszcze raz
}

String settingsJson(bool withSecrets) {
  JsonDocument d; deserializeJson(d, cfg.extra); if (!d.is<JsonObject>()) d.to<JsonObject>();
  d["trashDates"] = trashJson(); d["ntCfg"] = serialized(ntCfgStr); { Preferences p2; p2.begin("tt", true); d["hasTt"] = p2.getString("k", "").length() > 0; p2.end(); p2.begin("pl", true); d["hasFi"] = p2.getString("k", "").length() > 0; p2.end(); p2.begin("yt", true); d["hasYt"] = p2.getString("k", "").length() > 0; p2.end(); }
  d["lang"] = cfg.lang; d["panels"] = cfg.panels; d["bri"] = cfg.bri; d["dur"] = cfg.dur; d["xmas"] = cfg.xmas;
  d["on"] = cfg.on; d["goff"] = cfg.goff; d["city"] = cfg.city; d["lat"] = cfg.lat; d["lon"] = cfg.lon;
  d["reverse"] = cfg.reverse; d["rot180"] = cfg.rot180; d["fm6126"] = cfg.fm6126;
  d["night"] = cfg.night; d["nightBri"] = cfg.nightBri; d["nightFrom"] = cfg.nightFrom; d["nightTo"] = cfg.nightTo;
  d["gar"] = cfg.gar; d["garStop"] = cfg.garStop; d["ssid"] = cfg.ssid; d["host"] = cfg.host;
  d["tz"] = cfg.tz;
  d["tzName"] = cfg.tzName;
  d["ntp"] = cfg.ntp;
  d["ntp2"] = cfg.ntp2;
  d["motion"] = cfg.motion;
  d["fxList"] = cfg.fxList;
  d["stk"] = cfg.stk;
  d["zones"] = cfg.zones;
  d["boot"] = cfg.boot;
  d["events"] = cfg.events;
  d["locs"] = cfg.locs;
  d["motionPin"] = cfg.motionPin;
  d["offAfter"] = cfg.offAfter;
  d["workS"] = cfg.workS;
  d["workE"] = cfg.workE;
  d["h12"] = cfg.h12;
  d["i2cOn"] = cfg.i2cOn;
  d["autoBri"] = cfg.autoBri;
  d["wxCycle"] = cfg.wxCycle;
  d["autoLoc"] = cfg.autoLoc;
  d["ntpEvery"] = cfg.ntpEvery; d["tOff"] = cfg.tOff; d["hasPin"] = cfg.pin.length() > 0;
  d["hasUniKey"] = d["uniKey"].is<const char*>() && String((const char*)d["uniKey"]).length() > 0; d.remove("uniKey");   // klucz UniFi nie wraca do przeglądarki
  for (const char* k : {"steamKey","twSec"}) { String h = String("has") + k; d[h] = d[k].is<const char*>() && strlen(d[k] | "") > 0; d.remove(k); }   // klucze Steam i Twitch też nie
  { extern String hookTok(); d["uniTok"] = hookTok(); }
  { extern int bkKeys(); d["bkKeys"] = bkKeys(); }   // ile kluczy ma kopia (bez samych kluczy)
  if (withSecrets) d["pass"] = cfg.pass;
  String s; serializeJson(d, s); return s;
}

bool applySettingsJson(const String& body, bool& needRestart) {
  const String oldSens = cfg.motion + "/" + String(cfg.motionPin) + "/" + String(cfg.i2cOn);
  JsonDocument d;
  if (deserializeJson(d, body)) return false;
  needRestart = false; cfgRev++;
  if (d["lang"].is<const char*>()) cfg.lang = d["lang"].as<String>() == "en" ? "en" : "pl";
  if (d["panels"].is<int>()) { uint8_t p = constrain((int)d["panels"], 1, 3); if (p != cfg.panels) needRestart = true; cfg.panels = p; }
  if (d["bri"].is<int>()) cfg.bri = constrain((int)d["bri"], 0, 100);
  if (d["dur"].is<int>()) cfg.dur = constrain((int)d["dur"], 2, 60);
  if (d["xmas"].is<bool>()) cfg.xmas = d["xmas"];
  if (d["on"].is<const char*>()) { cfg.on = d["on"].as<String>(); migOn(cfg.on); }
  if (d["goff"].is<const char*>()) cfg.goff = d["goff"].as<String>();
  if (d["city"].is<const char*>()) cfg.city = d["city"].as<String>();
  if (d["lat"].is<float>()) cfg.lat = d["lat"]; if (d["lon"].is<float>()) cfg.lon = d["lon"];
  if (d["reverse"].is<bool>()) { if (cfg.reverse != (bool)d["reverse"]) needRestart = true; cfg.reverse = d["reverse"]; }
  if (d["rot180"].is<bool>()) cfg.rot180 = d["rot180"];
  if (d["fm6126"].is<bool>()) { if (cfg.fm6126 != (bool)d["fm6126"]) needRestart = true; cfg.fm6126 = d["fm6126"]; }
  if (d["night"].is<bool>()) cfg.night = d["night"];
  if (d["nightBri"].is<int>()) cfg.nightBri = constrain((int)d["nightBri"], 1, 100);
  if (d["nightFrom"].is<int>()) cfg.nightFrom = constrain((int)d["nightFrom"], 0, 23);
  if (d["nightTo"].is<int>()) cfg.nightTo = constrain((int)d["nightTo"], 0, 23);
  if (d["gar"].is<bool>()) cfg.gar = d["gar"];
  if (d["garStop"].is<int>()) cfg.garStop = constrain((int)d["garStop"], 10, 150);
  if (d["host"].is<const char*>()) cfg.host = d["host"].as<String>();
  if (d["tz"].is<const char*>()) cfg.tz = d["tz"].as<String>();
  if (d["tzName"].is<const char*>()) cfg.tzName = d["tzName"].as<String>();
  if (d["ntp"].is<const char*>()) cfg.ntp = d["ntp"].as<String>();
  if (d["ntp2"].is<const char*>()) cfg.ntp2 = d["ntp2"].as<String>();
  if (d["motion"].is<const char*>()) cfg.motion = d["motion"].as<String>();
  if (d["fxList"].is<const char*>()) cfg.fxList = d["fxList"].as<String>();
  if (d["stk"].is<const char*>()) cfg.stk = d["stk"].as<String>();
  if (d["zones"].is<const char*>()) cfg.zones = d["zones"].as<String>();
  if (d["boot"].is<const char*>()) cfg.boot = d["boot"].as<String>();
  if (d["events"].is<const char*>()) cfg.events = d["events"].as<String>();
  if (d["locs"].is<const char*>()) cfg.locs = d["locs"].as<String>();
  if (d["motionPin"].is<int>()) cfg.motionPin = (int)d["motionPin"];
  if (d["offAfter"].is<int>()) cfg.offAfter = (int)d["offAfter"];
  if (d["workS"].is<int>()) cfg.workS = (int)d["workS"];
  if (d["workE"].is<int>()) cfg.workE = (int)d["workE"];
  if (d["h12"].is<bool>()) cfg.h12 = d["h12"];
  if (d["i2cOn"].is<bool>()) cfg.i2cOn = d["i2cOn"];
  if (d["autoBri"].is<bool>()) cfg.autoBri = d["autoBri"];
  if (d["wxCycle"].is<bool>()) cfg.wxCycle = d["wxCycle"];
  if (d["autoLoc"].is<bool>()) cfg.autoLoc = d["autoLoc"];
  if (d["ntpEvery"].is<int>()) cfg.ntpEvery = constrain((int)d["ntpEvery"], 15, 1440);
  if (d["tOff"].is<float>()) cfg.tOff = d["tOff"];
  if (d["newPin"].is<const char*>()) cfg.pin = d["newPin"].as<String>();   // zmiana hasła do panelu ("" = wyłącz logowanie)
  if (cfg.motion + "/" + String(cfg.motionPin) + "/" + String(cfg.i2cOn) != oldSens) sensorsBegin();   // tylko gdy zmieniło się podłączenie
  if (d["tz"].is<const char*>() || d["ntp"].is<const char*>() || d["ntp2"].is<const char*>() || d["ntpEvery"].is<int>()) { if (WiFi.status() == WL_CONNECTED) timeBegin(); }
  if (cfg.events.length() > 3800) cfg.events = "[]";
  if (!d["trashDates"].isNull()) trashSetJson(d["trashDates"]);
  if (d["ntCfg"].is<JsonObject>()) { String o; serializeJson(d["ntCfg"], o); if (o.length() < 6000) { ntCfgStr = o; Preferences p2; p2.begin("ntc", false); p2.putString("c", o); p2.end(); } }
  if (d["ytKey"].is<const char*>() && strlen(d["ytKey"] | "")) { Preferences p2; p2.begin("yt", false); p2.putString("k", d["ytKey"].as<const char*>()); p2.end(); }
  if (d["ttKey"].is<const char*>() && strlen(d["ttKey"] | "")) { Preferences p2; p2.begin("tt", false); p2.putString("k", d["ttKey"].as<const char*>()); p2.end(); }   // klucz TomTom – nigdy nie wraca do przeglądarki   // terminy osobno – nie mieszczą się w extra
  if (d["fiKey"].is<const char*>() && strlen(d["fiKey"] | "")) { Preferences p2; p2.begin("pl", false); p2.putString("k", d["fiKey"].as<const char*>()); p2.end(); }   // klucz FlyItalyADSB – nigdy nie wraca do przeglądarki
  // klucze, których firmware jeszcze nie obsługuje osobno, zapisujemy w "extra", żeby panel je zachował
  { JsonDocument known; deserializeJson(known, settingsJson(false)); JsonDocument x; deserializeJson(x, cfg.extra); if (!x.is<JsonObject>()) x.to<JsonObject>();
    static const char* skip[] = {"bkKeys","uniTok","hasPin","hasTt","hasYt","hasFi","hasUniKey","hassteamKey","hastwSec","pass","newPin","ssid","pin","extra","trashDates","ttKey","ytKey","fiKey","ntCfg"}; for (const char* k : {"haToken","haUrl","haEnt","haHeat","haLights","haDoors","haAlarm","haVac","haPv","haPow","haTt","haIg","haX","haLi"}) x.remove(k);   // pozostałości po Home Assistant
    x.remove("ntCfg"); x.remove("trashDates"); x.remove("ttKey"); x.remove("ytKey"); x.remove("fiKey");
    for (JsonPair kv : d.as<JsonObject>()) { const char* k = kv.key().c_str(); bool sk = false; for (auto s2 : skip) if (!strcmp(k, s2)) sk = true;
      if (!sk && (known[k].isNull() || x[k].is<JsonVariant>() && !x[k].isNull())) x[k] = kv.value(); }
    String o; serializeJson(x, o); if (o.length() < 16000) cfg.extra = o; else devLog(2, "Ustawienia", "Za dużo danych – nie zapisano"); }
  ldPend = true;   // radar dostaje nowe wartości w pętli głównej, już po zapisaniu
  saveSettings();
  return true;
}
