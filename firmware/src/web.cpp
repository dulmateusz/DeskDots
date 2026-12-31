// Panel zarządzania w przeglądarce + API JSON + aktualizacja OTA
#include "app.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <memory>
#include <nvs_flash.h>
void histFormat();
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Update.h>
#include "web_index.h"
#include "web_thumbs.h"
static AsyncWebServer server(80);
static bool restartAt = false; static uint32_t restartMs = 0;
static uint32_t offAt = 0;
static void restartSoon() { restartAt = true; restartMs = millis() + 1200; }
// logowanie: hasło z ustawień; po zalogowaniu ciasteczko "dd" z losowym kodem. Kod jest zapisany w pamięci, więc działa też po restarcie i aktualizacji;
// zmiana hasła albo wylogowanie unieważnia go na wszystkich urządzeniach
static String token, tokPin; static bool tokRead = false;
static void tokenSave() { Preferences p; p.begin("web", false); p.putString("t", token); p.putString("p", tokPin); p.end(); }
static void tokenCheck() { if (!tokRead) { tokRead = true; Preferences p; p.begin("web", true); token = p.getString("t", ""); tokPin = p.getString("p", ""); p.end(); } if (token.length() && tokPin != cfg.pin) { token = ""; tokPin = ""; tokenSave(); } }
static void tokenNew() { tokenCheck(); if (token.length()) return; char b[33]; for (int i = 0; i < 16; i++) sprintf(b + i * 2, "%02x", (uint8_t)esp_random()); token = b; tokPin = cfg.pin; tokenSave(); }
static String tokenCookie(bool keep) { return "dd=" + token + "; Path=/; HttpOnly; SameSite=Strict" + (keep ? "; Max-Age=31536000" : ""); }
static bool authed(AsyncWebServerRequest* r) {
  if (!cfg.pin.length() || netState == NS_AP) return true;              // bez hasła albo pierwsza konfiguracja
  tokenCheck(); if (!token.length() || !r->hasHeader("Cookie")) return false;
  return r->header("Cookie").indexOf("dd=" + token) >= 0;
}
volatile int loginBad = 0;   // błędne hasła z rzędu – powiadomienie sys.login
#define NEED_AUTH(r) if (!authed(r)) { r->send(401, "application/json", "{\"auth\":false}"); return; }

static time_t hookAt = 0; static String hookKey, hookKind, hookRaw; static const char* hookWhy = "";   // ostatni sygnał z Alarm Managera (do sprawdzenia w panelu)
static String statusJson() {
  JsonDocument d; d["name"] = FW_NAME; d["ver"] = FW_VERSION; d["mode"] = netState == NS_AP ? "ap" : netState == NS_OK ? "sta" : "connecting";
  d["ssid"] = WiFi.SSID(); d["ip"] = WiFi.localIP().toString(); d["ap"] = apSsid; d["rssi"] = WiFi.RSSI(); d["host"] = cfg.host;
  d["uptime"] = millis() / 1000; d["heap"] = ESP.getFreeHeap(); d["heapMin"] = ESP.getMinFreeHeap(); d["heapInt"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL); d["heapBlk"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL); d["psram"] = ESP.getFreePsram(); d["psTot"] = ESP.getPsramSize(); { static float tc = 0; static uint32_t tAt = 0; if (!tAt || millis() - tAt > 2000) { tAt = millis() | 1; tc = temperatureRead(); } d["chip"] = lroundf(tc); } d["fps"] = fpsNow;
#ifdef DEV_MODE
  { extern String pfText; d["pf"] = pfText; }
#endif
  d["lag"] = lagMax; d["screen"] = currentId; if (currentId == "n_alert") { extern String ntName(); d["nt"] = ntName(); } { extern String scrKey(); d["key"] = scrKey(); } d["panels"] = cfg.panels; d["w"] = W; d["h"] = H;
  struct tm t; if (ts.synced && nowTm(&t)) { char b[20]; strftime(b, 20, "%Y-%m-%d %H:%M:%S", &t); d["time"] = b; }
  d["sync"] = ts.synced; d["syncAgo"] = ts.synced ? (long)(time(nullptr) - ts.last) : -1; d["ntp"] = cfg.ntp; d["tzName"] = cfg.tzName;
  d["locs"] = locN; JsonArray lw = d["wxl"].to<JsonArray>(); for (int i = 0; i < locN; i++) { JsonObject o = lw.add<JsonObject>(); o["n"] = LOCS[i].name; o["ok"] = WX[i].ok; if (WX[i].ok) o["t"] = WX[i].t; if (AIR[i].ok) o["aq"] = AIR[i].aqi; }
  d["wx"] = WX[0].ok; d["temp"] = WX[0].t; d["air"] = AIR[0].ok; d["fx"] = fx.ok;
  { JsonObject c = d["calS"].to<JsonObject>(); int n = 0, ok = 0; for (int i = 0; i < calSrcN; i++) if (calSrc[i].err != "off") { n++; ok += calSrc[i].ok; } c["n"] = n; c["ok"] = ok; c["ev"] = calItN; c["busy"] = (bool)calBusy; c["ago"] = calAt ? (long)(time(nullptr) - calAt) : -1; }
  { JsonObject g = d["integ"].to<JsonObject>(); for (const char* k : {"UniFi","Spotify","Dojazd","YouTube","Twitch","Steam"}) g[k] = devState(k); g["spotL"] = spotLinked(); }
  if (fx.ok && fx.n) { d["fx1"] = fx.code[0]; d["fx1v"] = fx.val[0]; } if (AIR[0].ok) d["aqi"] = AIR[0].aqi;
  if (lvN) { JsonObject l = d["lv"].to<JsonObject>(); l["n"] = lvN; l["ch"] = lvCh; l["ev"] = lvEv / 10.0f; }
  if (newsN) { JsonArray a = d["rss"].to<JsonArray>(); for (int i = 0; i < newsN; i++) { JsonObject o = a.add<JsonObject>(); o["u"] = news[i].url; o["s"] = news[i].show; o["n"] = news[i].n; if (news[i].err.length()) o["e"] = news[i].err; o["ago"] = news[i].at ? (int)((millis() - news[i].at) / 1000) : -1; } }
  if (planes.ok) { JsonObject p = d["pl"].to<JsonObject>(); p["n"] = planes.n; p["src"] = planes.src; if (apt) { p["ap"] = apt->c; p["an"] = planes.an; } p["ago"] = (millis() - planes.at) / 1000; JsonArray l = p["l"].to<JsonArray>(); for (int i = 0; i < min(planes.n, 5); i++) { JsonObject o = l.add<JsonObject>(); o["c"] = planes.p[i].cs; o["d"] = lroundf(planes.p[i].dist); o["a"] = planes.p[i].alt; } }
  if (hookAt) { JsonObject h = d["hook"].to<JsonObject>(); h["ago"] = (long)(time(nullptr) - hookAt); h["k"] = hookKey; h["w"] = hookWhy; h["e"] = hookKind; }
  dataAges(d); d["trashAgo"] = trashAgo(); d["trashN"] = trN;
  { JsonObject u = d["upd"].to<JsonObject>(); u["ver"] = ext.updVer; u["new"] = ext.updNew; u["err"] = ext.updErr; u["busy"] = (bool)updBusy; u["pct"] = (int)otaPct; u["ago"] = ext.updAt ? (long)((millis() - ext.updAt) / 1000) : -1; }
  d["hid"] = serialized(hiddenJson()); d["sleeping"] = standbyActive(); d["paused"] = rotPaused(); { extern int rotLive; extern int rotPos; extern uint32_t rotSec; if (rotLive) { d["rot"] = rotLive; d["rotS"] = rotSec; d["rotI"] = rotPos; } }
  d["needLogin"] = cfg.pin.length() > 0 && netState != NS_AP;
  String s; serializeJson(d, s); return s;
}
static String statusFor(AsyncWebServerRequest* r) { String s = statusJson(); s.remove(s.length() - 1); return s + ",\"authed\":" + (authed(r) ? "true" : "false") + "}"; }
static String screensJson() {
  JsonDocument d; JsonArray g = d["groups"].to<JsonArray>();
  for (int i = 0; i < GROUP_COUNT; i++) { JsonObject o = g.add<JsonObject>(); o["id"] = GROUPS[i].id; o["pl"] = GROUPS[i].pl; o["en"] = GROUPS[i].en; }
  JsonArray s = d["screens"].to<JsonArray>();
  for (int i = 0; i < SCREEN_COUNT; i++) { JsonObject o = s.add<JsonObject>(); o["id"] = SCREENS[i].id; o["g"] = SCREENS[i].grp; o["pl"] = SCREENS[i].pl; o["en"] = SCREENS[i].en; }
  String out; serializeJson(d, out); return out;
}
static void onBody(AsyncWebServerRequest* r, uint8_t* data, size_t len, size_t idx, size_t total) {
  if (!idx) r->_tempObject = new String(); String* b = (String*)r->_tempObject; b->concat((const char*)data, len);
}
static String body(AsyncWebServerRequest* r) { String o; if (r->_tempObject) { String* b = (String*)r->_tempObject; o = std::move(*b); delete b; r->_tempObject = nullptr; } return o; }

extern SemaphoreHandle_t bigLock;
void webBegin() {
  bigLock = xSemaphoreCreateRecursiveMutex();
  server.addMiddleware([](AsyncWebServerRequest* r, ArMiddlewareNext next) { const String& u = r->url(); bool lk = u.startsWith("/api/") && !u.startsWith("/api/frame") && bigLock && xSemaphoreTakeRecursive(bigLock, pdMS_TO_TICKS(600)); next(); if (lk) xSemaphoreGiveRecursive(bigLock); });
  auto index = [](AsyncWebServerRequest* r) { AsyncWebServerResponse* res = r->beginResponse(200, "text/html", WEB_INDEX_GZ, WEB_INDEX_GZ_LEN);
    res->addHeader("Content-Encoding", "gzip"); res->addHeader("Cache-Control", "no-cache"); r->send(res); };
  server.on("/", HTTP_GET, index);
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest* r) { r->send(200, "application/json", statusFor(r)); });
  server.on("/api/login", HTTP_POST, [](AsyncWebServerRequest* r) {
    JsonDocument d; deserializeJson(d, body(r)); String p = d["pin"] | "";
    if (cfg.pin.length() && p != cfg.pin) { loginBad = loginBad + 1; delay(800); r->send(403, "application/json", "{\"ok\":false}"); return; }
    tokenNew(); loginBad = 0;
    AsyncWebServerResponse* res = r->beginResponse(200, "application/json", "{\"ok\":true}");
    res->addHeader("Set-Cookie", tokenCookie(d["keep"] | true)); r->send(res); }, nullptr, onBody);
  // zapomniane hasło: kod widać tylko na wyświetlaczu; bez c = pokaż kod, z c = sprawdź i wyłącz hasło
  server.on("/api/pinreset", HTTP_POST, [](AsyncWebServerRequest* r) { static uint8_t tries = 0; bool act = pinCode[0] && (int32_t)(pinUntil - millis()) > 0;
    if (!r->hasParam("c")) { if (cfg.pin.length()) { if (!act) { snprintf(pinCode, sizeof pinCode, "%06u", (unsigned)(esp_random() % 1000000)); tries = 0; pinUntil = millis() + 120000UL; } } r->send(200, "application/json", "{\"ok\":true}"); return; }
    if (!act || ++tries > 5 || r->getParam("c")->value() != pinCode) { if (tries > 5) pinCode[0] = 0; r->send(403, "application/json", "{\"ok\":false}"); return; }
    pinCode[0] = 0; cfg.pin = ""; saveSettings(); devLog(1, "System", "Hasło do panelu wyłączone kodem z ekranu"); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/logout", HTTP_POST, [](AsyncWebServerRequest* r) { token = ""; tokPin = ""; tokenSave(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/log", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", devLogJson()); });
  server.on("/api/log/clear", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); devLogClear(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/sensors", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", sensorsJson()); });
  server.on("/api/pres", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", presJson(r->hasParam("h") ? r->getParam("h")->value().toInt() : 24)); });
  server.on("/api/ld/live", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", ldLive()); });
  server.on("/api/act", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); bool ok = r->hasParam("k") && inputTest(r->getParam("k")->value()); r->send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}"); });
  server.on("/api/ld/light", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", ldLightJson()); });
  server.on("/api/press", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern String pressJson(); r->send(200, "application/json", pressJson()); });
  server.on("/api/ld/calibrate", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); if (cfg.motion != "ld2410u") { r->send(400, "application/json", "{\"ok\":false}"); return; } ldCalibrate(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/spotify/start", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); JsonDocument d; deserializeJson(d, body(r)); String c = d["cid"] | "";
    if (c.length() < 16) { r->send(400, "application/json", "{\"ok\":false}"); return; } JsonDocument o; o["url"] = spotStart(c); String s; serializeJson(o, s); r->send(200, "application/json", s); }, nullptr, onBody);
  server.on("/api/spotify/code", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); JsonDocument d; deserializeJson(d, body(r)); bool ok = spotCode(d["url"] | ""); r->send(ok ? 200 : 400, "application/json", spotStatusJson()); }, nullptr, onBody);
  server.on("/api/spotify/unlink", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); spotUnlink(); r->send(200, "application/json", spotStatusJson()); });
  server.on("/api/spotify/status", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", spotStatusJson()); });
  server.on("/api/trash/fetch", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); JsonDocument d; deserializeJson(d, body(r));
    bool ok = trashFetchStart(d["loc"].isNull() ? -1 : (int)(d["loc"] | -1)); r->send(ok ? 200 : 409, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}"); }, nullptr, onBody);
  server.on("/api/update/check", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); updBusy = true; ext.updErr = ""; updReq = r->hasParam("install") ? 2 : 1;
    r->send(200, "application/json", String("{\"cur\":\"") + FW_VERSION + "\",\"ver\":\"" + ext.updVer + "\",\"new\":" + (ext.updNew ? "true" : "false") + ",\"err\":\"" + ext.updErr + "\"}"); });
  server.on("/api/cal/days", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", calJson()); });
  server.on("/api/cal/refresh", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); calForce(); r->send(200, "application/json", "{\"busy\":true}"); });
  server.on("/api/cal/list", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); String o = "[";
    for (int i = 0; i < calN; i++) { time_t s = (time_t)calEv[i].dn * 86400 + 43200; struct tm a; gmtime_r(&s, &a); char b[11]; strftime(b, sizeof b, "%Y-%m-%d", &a); String n = calEv[i].o; n.replace("\"", "'");
      o += String(i ? "," : "") + "{\"n\":\"" + n + "\",\"d\":\"" + b + "\",\"k\":\"" + calEv[i].k + "\"}"; } r->send(200, "application/json", o + "]"); });
  server.on("/api/commute/test", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); commuteForce(); r->send(200, "application/json", "{\"busy\":true}"); });
  server.on("/api/commute/status", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", commuteStatus()); });
  server.on("/api/unifi/test", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); uniForce(); r->send(200, "application/json", "{\"busy\":true}"); });
  server.on("/api/unifi/status", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", uniStatus()); });
  server.on("/api/trash/status", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", trashStatusJson()); });
  server.on("/api/sensors/rescan", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); sensorsBegin(); r->send(200, "application/json", sensorsJson()); });
  // powiadomienie z zewnątrz (UniFi Alarm Manager, skrypt): POST /api/notify?k=TOKEN  {"title":"…","text":"…"}
  // pokaż przykładowe powiadomienie z panelu (przycisk „Pokaż”); musi być przed /api/notify, bo tamten łapie też podścieżki
  server.on("/api/notify/show", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); JsonDocument d; deserializeJson(d, body(r));
    String k = d["kind"] | "uni.other"; ntForce = true; notifyShow(d["title"] | "TEST", d["text"] | "", k, d["src"] | "", d["important"] | false); r->send(200, "application/json", "{\"ok\":true}"); }, nullptr, onBody);
  server.on("/api/notify/raw", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "text/plain; charset=utf-8", hookRaw); });   // treść ostatniego sygnału
  server.on("/api/notify", HTTP_GET | HTTP_POST, [](AsyncWebServerRequest* r) {
    extern String hookTok(); const String tk = hookTok(); hookAt = time(nullptr);
    if (!r->hasParam("k") || r->getParam("k")->value() != tk) { hookWhy = "key"; hookKey = ""; r->send(403, "application/json", "{\"ok\":false}"); return; }
    JsonDocument d; String b = body(r); deserializeJson(d, b); uniSeNow = true; hookRaw = b.substring(0, 1800);
    String ti = d["title"] | "", tx2 = d["text"] | "", src = d["src"] | "", kind = r->hasParam("e") ? r->getParam("e")->value() : String(d["kind"] | "");   // „&e=mon.new” w adresie = to konkretne powiadomienie
    String ev = uniSignal(d, kind, ti, tx2, src); hookKey = ev.substring(0, 60); hookKind = kind; { extern String ntDev; ntDev = d["alarm"]["triggers"][0]["device"] | ""; if (!ntDev.length()) { JsonObject p = d["parameters"]; for (const char* q : {"UNIFIclientMac","UNIFIdeviceMac","UNIFIdeviceName"}) if (!ntDev.length()) ntDev = p[q] | ""; } } notifyShow(ti, tx2, kind, src, d["important"] | false); hookWhy = ntWhy;
    r->send(200, "application/json", "{\"ok\":true}"); }, nullptr, onBody);
  server.on("/api/next", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); int d = r->hasParam("dir") ? r->getParam("dir")->value().toInt() : 1; screenAction(d < 0 ? "prev" : d ? "next" : "first"); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/pause", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); bool on = !r->hasParam("on") || r->getParam("on")->value() != "0"; if (on != rotPaused()) screenAction("pause"); r->send(200, "application/json", String("{\"paused\":") + (rotPaused() ? "true" : "false") + "}"); });
  server.on("/api/sleep", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); sleepNow = !r->hasParam("on") || r->getParam("on")->value() != "0"; if (!sleepNow) forceDim = 0; r->send(200, "application/json", String("{\"sleeping\":") + (standbyActive() ? "true" : "false") + "}"); });
  server.on("/api/planes/days", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", plDaysJson()); });
  server.on("/api/history", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); if (r->hasParam("m") && r->getParam("m")->value() == "clean") { extern String cleanJson(); r->send(200, "application/json", cleanJson()); return; } String m = r->hasParam("m") ? r->getParam("m")->value() : "co2"; int h = r->hasParam("h") ? r->getParam("h")->value().toInt() : 24; r->send(200, "application/json", histJson(m, h)); });
  server.on("/api/history/clear", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); histClear(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/history.csv", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); int h = r->hasParam("h") ? r->getParam("h")->value().toInt() : 24; char* buf = nullptr; size_t len = histCsv(h, &buf);
    if (!buf) { r->send(500, "text/plain", "no memory"); return; }
    AsyncWebServerResponse* res = r->beginResponse("text/csv; charset=utf-8", len, [buf, len](uint8_t* out, size_t maxLen, size_t index) -> size_t { if (index >= len) return 0; size_t n = min(maxLen, len - index); memcpy(out, buf + index, n); return n; });
    res->addHeader("Content-Disposition", String("attachment; filename=\"deskdots-historia-") + (h <= 24 ? "dzien" : h <= 168 ? "tydzien" : h <= 744 ? "miesiac" : h <= 8760 ? "rok" : "5-lat") + ".csv\""); r->onDisconnect([buf]() { free(buf); }); r->send(res); });
  server.on("/api/refresh", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); dataRefreshNow(); uniForce(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/time/sync", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); timeSyncNow(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/screens", HTTP_GET, [](AsyncWebServerRequest* r) { r->send(200, "application/json", screensJson()); });
  server.on("/api/settings", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern volatile bool updSeen; updSeen = true; r->send(200, "application/json", settingsJson()); });
  server.on("/api/settings", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r);
    bool rs = false; String b = body(r), pin0 = cfg.pin; bool ok = applySettingsJson(b, rs); if (ok) ledEvent(LED_SAVE); briLive = -1; if (b.length() > 80) dataRefreshNow();   // pojedynczy przełącznik nie pobiera wszystkiego od nowa
   
    AsyncWebServerResponse* res = r->beginResponse(ok ? 200 : 400, "application/json", String("{\"ok\":") + (ok ? "true" : "false") + ",\"restart\":" + (rs ? "true" : "false") + "}");
    if (cfg.pin.length() && cfg.pin != pin0) { tokenNew(); res->addHeader("Set-Cookie", tokenCookie(true)); }   // kto zmienił hasło, zostaje zalogowany; inne urządzenia logują się od nowa
    r->send(res); if (rs) restartSoon(); }, nullptr, onBody);
  // kopia urządzenia: klucze (zaszyfrowane), pliki historii, wczytanie wszystkiego naraz
  server.on("/api/backup/keys", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern String bkSeal(const String&); JsonDocument d; deserializeJson(d, body(r)); String pw = d["pw"] | ""; if (pw.length() < 8) { r->send(400, "application/json", "{\"ok\":false}"); return; } String b = bkSeal(pw); r->send(b.length() ? 200 : 500, "text/plain", b); }, nullptr, onBody);
  server.on("/api/backup/save", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); histSave(); extern const char* const BK_FILES[]; extern const int BK_N; String o = "["; for (int i = 0; i < BK_N; i++) if (LittleFS.exists(String("/") + BK_FILES[i])) o += String(o.length() > 1 ? "," : "") + "\"" + BK_FILES[i] + "\""; r->send(200, "application/json", o + "]"); });
  server.on("/api/backup/file", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern const char* bkPath(const String&); const char* p = bkPath(r->hasParam("n") ? r->getParam("n")->value() : String("")); if (!p || !LittleFS.exists(String("/") + p)) { r->send(404); return; } r->send(LittleFS, String("/") + p, "application/octet-stream"); });
  server.on("/api/backup/file", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(r->_tempObject ? 200 : 400, "application/json", r->_tempObject ? "{\"ok\":true}" : "{\"ok\":false}"); free(r->_tempObject); r->_tempObject = nullptr; }, nullptr,
    [](AsyncWebServerRequest* r, uint8_t* b, size_t len, size_t at, size_t total) { extern bool bkWrite(const String&, const uint8_t*, size_t, size_t, size_t); if (!authed(r)) return; static uint8_t good; if (!at) good = 1; if (good && !bkWrite(r->hasParam("n") ? r->getParam("n")->value() : String(""), b, len, at, total)) good = 0; if (at + len >= total) r->_tempObject = good ? strdup("1") : nullptr; });
  server.on("/api/backup/restore", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern int bkRestore(JsonDocument&, bool); JsonDocument d; String b = body(r); if (deserializeJson(d, b)) { r->send(400, "application/json", "{\"ok\":false,\"err\":\"file\"}"); return; } b = "";
    bool chk = r->hasParam("check"); int e = bkRestore(d, chk); r->send(e ? 400 : 200, "application/json", e == 1 ? "{\"ok\":false,\"err\":\"pw\"}" : e ? "{\"ok\":false,\"err\":\"file\"}" : "{\"ok\":true}"); if (!e && !chk) { devLog(0, "Ustawienia", "Wczytano kopię ustawień"); restartSoon(); } }, nullptr, onBody);
  server.on("/api/preview", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r);
    previewSet(r->hasParam("id") ? r->getParam("id")->value().c_str() : "", r->hasParam("boot") ? r->getParam("boot")->value().c_str() : "", r->hasParam("theme") ? r->getParam("theme")->value().c_str() : "", r->hasParam("s") ? constrain((int)r->getParam("s")->value().toInt(), 5, 1800) : 30); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/frame", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r);
    if (r->hasParam("z")) {                                                                // skompresowany; bez zmian od „s” = 204
      uint32_t sq = frameSeq; if (strtoul(r->getParam("z")->value().c_str(), nullptr, 10) == sq) { r->send(204); return; }
      const size_t cap = 192 * 64 * 4; uint8_t* b = (uint8_t*)ps_malloc(cap); size_t n = b ? frameRle(b, cap) : 0; if (!n) { free(b); r->send(503); return; }
      std::shared_ptr<uint8_t> sp(b, free); AsyncWebServerResponse* res = r->beginResponse("application/octet-stream", n, [sp, n](uint8_t* out, size_t mx, size_t ix) -> size_t { size_t k = ix >= n ? 0 : min(mx, n - ix); memcpy(out, sp.get() + ix, k); return k; });
      res->addHeader("X-Width", String(W)); res->addHeader("X-Seq", String(sq)); res->addHeader("Cache-Control", "no-store"); r->send(res); return; }
        // podgląd na żywo: surowe RGB, W*64*3 bajtów
    AsyncWebServerResponse* res = r->beginResponse(200, "application/octet-stream", fb, W * H * 3); res->addHeader("X-Width", String(W)); r->send(res); });
  server.on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r);
    static bool run = false;                                                       // ?fresh=1 – nowe szukanie, inaczej gotowa lista
    if (r->hasParam("fresh") && !run) { WiFi.scanDelete(); if (WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING) { run = true; r->send(202, "application/json", wifiList); return; } }
    if (run) { int n = WiFi.scanComplete(); if (n == WIFI_SCAN_RUNNING) { r->send(202, "application/json", wifiList); return; } run = false; if (n > 0) wifiList = wifiCollect(n); }
    r->send(200, "application/json", wifiList); });
  server.on("/api/wifi", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r);
    JsonDocument d; if (deserializeJson(d, body(r))) { r->send(400); return; }
    cfg.ssid = d["ssid"] | ""; cfg.pass = d["pass"] | ""; saveSettings(); r->send(200, "application/json", "{\"ok\":true,\"restart\":true}"); restartSoon(); }, nullptr, onBody);
  auto thumb = [](const char* u, const uint8_t* d, size_t n) { server.on(u, HTTP_GET, [d, n](AsyncWebServerRequest* r) { AsyncWebServerResponse* res = r->beginResponse(200, "image/webp", d, n); res->addHeader("Cache-Control", "max-age=31536000"); r->send(res); }); };
  for (const char* u : {"/th1.webp", "/th2.webp", "/nt1.webp", "/nt2.webp", "/th1e.webp", "/th2e.webp", "/th3e.webp", "/nt1e.webp", "/nt2e.webp", "/nt3e.webp", "/dte.webp"}) server.on(u, HTTP_GET, [u](AsyncWebServerRequest* r) { r->redirect(String("https://raw.githubusercontent.com/dulmateusz/DeskDots/v") + FW_VERSION + "/firmware/web" + u); });   // miniatury dla 1 i 2 paneli oraz angielskie leżą na GitHubie – oszczędza 200 KB pamięci programu
  server.on("/ikona.png", HTTP_GET, [](AsyncWebServerRequest* r) { r->send(r->beginResponse(200, "image/png", IKONA, IKONA_LEN)); });   // ikona na ekranie początkowym telefonu
  server.on("/app.webmanifest", HTTP_GET, [](AsyncWebServerRequest* r) { r->send(200, "application/manifest+json", "{\"name\":\"DeskDots\",\"short_name\":\"DeskDots\",\"start_url\":\"/\",\"scope\":\"/\",\"display\":\"standalone\",\"background_color\":\"#f3f2ee\",\"theme_color\":\"#f3f2ee\",\"icons\":[{\"src\":\"/ikona.png\",\"sizes\":\"180x180\",\"type\":\"image/png\"}]}"); });
  thumb("/th3.webp", TH3, TH3_LEN); thumb("/nt3.webp", NT3, NT3_LEN); thumb("/dt.webp", DTW, DT_LEN);
  server.on("/api/spotify/art", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); uint8_t* b = spot.art && spot.artOk ? (uint8_t*)ps_malloc(12288) : nullptr; if (!b) { r->send(404); return; } memcpy(b, spot.art, 12288); std::shared_ptr<uint8_t> sp(b, free);
    r->send(r->beginResponse("application/octet-stream", 12288, [sp](uint8_t* o, size_t mx, size_t ix) -> size_t { size_t k = ix >= 12288 ? 0 : min(mx, (size_t)12288 - ix); memcpy(o, sp.get() + ix, k); return k; })); });
  server.on("/api/ping", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", pingJson()); });
  server.on("/api/led", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); ledTest(r->hasParam("s") ? (int)r->getParam("s")->value().toInt() : -1); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/test", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); testBri = constrain(r->hasParam("b") ? (int)r->getParam("b")->value().toInt() : 40, 5, 100); strlcpy(testPat, r->hasParam("p") ? r->getParam("p")->value().c_str() : "", 10); testUntil = millis() + 300000UL; r->send(204); });
  server.on("/api/lux", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern volatile float luxSim; extern volatile uint32_t luxSimAt; extern volatile int briOut; if (r->hasParam("v")) { float v = r->getParam("v")->value().toFloat(); luxSimAt = millis(); luxSim = v < 0 ? -1 : min(v, 100000.0f); } r->send(200, "application/json", String("{\"bri\":") + (int)briOut + "}"); });
  server.on("/api/bri", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); int v = r->hasParam("v") ? r->getParam("v")->value().toInt() : -1; briLiveAt = millis(); briLive = v < 0 ? -1 : constrain(v, 0, 100); r->send(204); });
  server.on("/api/garage/sim", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); garSimStart(); r->send(200, "application/json", "{\"ok\":true}"); });
  server.on("/api/factory", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); JsonDocument d; deserializeJson(d, body(r)); if (String(d["confirm"] | "") != "RESET") { r->send(400); return; } r->send(200, "application/json", "{\"ok\":true}"); factoryReset(); }, nullptr, onBody);
#ifdef DEV_MODE
  // „/api/dev” obsługuje też wszystko pod nim, więc dłuższy adres musi być pierwszy
  server.on("/api/dev/frame", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); bool ok = r->_tempObject; free(r->_tempObject); r->_tempObject = nullptr; r->send(ok ? 200 : 507, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}"); }, nullptr,
    [](AsyncWebServerRequest* r, uint8_t* b, size_t len, size_t at, size_t total) { extern bool devPut(int, const uint8_t*, size_t, size_t, size_t); if (!authed(r)) return; bool ok = (!at || r->_tempObject) && devPut(r->hasParam("i") ? r->getParam("i")->value().toInt() : -1, b, len, at, total); if (ok && !r->_tempObject) r->_tempObject = strdup("1"); else if (!ok) { free(r->_tempObject); r->_tempObject = nullptr; } });
  server.on("/api/dev", HTTP_GET, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern int devRoom(), devCount(); r->send(200, "application/json", "{\"room\":" + String(devRoom()) + ",\"n\":" + String(devCount()) + "}"); });
  server.on("/api/dev", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); extern void devOff(), devOn(int, int); extern int devCount(); int n = r->hasParam("n") ? r->getParam("n")->value().toInt() : 0, d = r->hasParam("dur") ? r->getParam("dur")->value().toInt() : 5; if (n > 0) devOn(n, d); else devOff(); r->send(200, "application/json", "{\"n\":" + String(devCount()) + "}"); });
#endif
  server.on("/api/off", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", "{\"ok\":true}"); offAt = millis() + 1200; });
  server.on("/api/restart", HTTP_POST, [](AsyncWebServerRequest* r) { NEED_AUTH(r); r->send(200, "application/json", "{\"ok\":true}"); restartSoon(); });
  server.on("/api/update", HTTP_POST, [](AsyncWebServerRequest* r) {
      if (!authed(r)) { r->send(401); return; } bool ok = !Update.hasError(); r->send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}"); if (ok) restartSoon(); },
    [](AsyncWebServerRequest* r, String fn, size_t idx, uint8_t* data, size_t len, bool final) {
      if (!authed(r)) return; if (!idx) { Update.begin(UPDATE_SIZE_UNKNOWN); otaPct = 0; } if (len) Update.write(data, len);
      size_t tot = r->contentLength(); if (tot) otaPct = min(99, (int)((idx + len) * 100 / tot)); if (final) { if (Update.end(true)) otaPct = 100; else { otaPct = -1; ledEvent(LED_FAIL); } } });   // nieudane wgranie: wróć do zwykłych ekranów
  server.onNotFound([](AsyncWebServerRequest* r) {                    // portal konfiguracji: każda strona prowadzi do panelu
    if (netState == NS_AP) r->redirect("http://192.168.4.1/"); else r->send(404, "text/plain", "404"); });
  server.begin();
}
static uint32_t facAt = 0; bool resetting() { return facAt; }
void factoryReset() { previewId = "s_reset"; previewUntil = millis() + 20000; facAt = millis() + 3500; }   // najpierw ekran i odpowiedź do panelu
static void memWatch() { static uint32_t at = 0, said = 0; uint32_t m = millis(); if (m - at < 5000) return; at = m; size_t f = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  static uint8_t rep = 0; if (rep < 2 && m > (rep ? 3600000UL : 300000UL)) { rep++; TaskHandle_t h = xTaskGetHandle("async_tcp");   // raport 5 min i godzinę po starcie: ile zostaje naprawdę
    devLog(0, "Pamięć", "Wolne " + String((unsigned)f / 1024) + " KB, najmniej " + String((unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024) + " KB, najw. blok " + String((unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + " KB; zapas stosu: WWW " + String(h ? (unsigned)uxTaskGetStackHighWaterMark(h) : 0) + " B, program " + String((unsigned)uxTaskGetStackHighWaterMark(nullptr)) + " B"); }
  if (f < 30000 && (!said || m - said > 600000UL)) { said = m | 1; devLog(2, "Pamięć", "Zostało " + String((unsigned)f / 1024) + " KB szybkiej pamięci, ekran " + currentId + ", działa " + String(m / 60000) + " min"); } }
// Bezpieczne wyłączenie: zapis danych i restart prosto do trybu „wyłączone”, w którym nie rusza WiFi ani żadne pobieranie.
// Wyłączanie WiFi w trakcie trwających połączeń potrafiło wysypać program i uruchomić urządzenie od nowa. Napis przez 20 s, potem ciemny ekran. UP albo DOWN uruchamia ponownie.
RTC_NOINIT_ATTR static uint32_t offFlag; static const uint32_t OFF_MAGIC = 0x4F464621;
static void powerDown() { histSave(); offFlag = OFF_MAGIC; delay(100); ESP.restart(); }
void offMode() { bool on = offFlag == OFF_MAGIC && esp_reset_reason() == ESP_RST_SW; offFlag = 0; if (!on) return; ledBoot(false); extern void offScreen(); pinMode(PIN_BUTTON_UP, INPUT_PULLUP); pinMode(PIN_BUTTON_DOWN, INPUT_PULLUP); WiFi.mode(WIFI_OFF); offScreen(); displayFlush(); displaySetBrightness(25); statusLed(0, 0, 0); uint32_t t0 = millis(); bool dark = false;
  for (;;) { delay(30); if (millis() - t0 > 1500 && (!digitalRead(PIN_BUTTON_UP) || !digitalRead(PIN_BUTTON_DOWN))) { delay(300); ESP.restart(); } if (!dark && millis() - t0 > 20000) { dark = true; memset(fb, 0, W * H * 3); displayFlush(); displaySetBrightness(0); } } }
void webLoop() { memWatch(); if (facAt && millis() > facAt) { WiFi.disconnect(true); delay(100); histFormat(); nvs_flash_deinit(); nvs_flash_erase(); ESP.restart(); }
  if (offAt && millis() > offAt) powerDown();
  if (noSave) { static uint32_t t0 = 0; if (!t0) t0 = millis(); if (millis() - t0 > 600000UL) ESP.restart(); }   // przerwane wczytywanie kopii: nie zostawiaj urządzenia bez zapisu
  if (restartAt && millis() > restartMs) { histSave(); ESP.restart(); } }
