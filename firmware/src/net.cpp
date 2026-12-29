// WiFi: łączenie z zapisaną siecią, a bez niej tryb konfiguracji (punkt dostępu + portal)
#include "app.h"
#include <freertos/idf_additions.h>
#include <esp_heap_caps.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include <esp_mac.h>
NetState netState = NS_BOOT; String apSsid; uint32_t netSince = 0;
static void apName() { uint8_t mac[6] = {0}; esp_read_mac(mac, ESP_MAC_WIFI_STA); char b[24]; snprintf(b, sizeof b, "DESKDOTS-%02X%02X", mac[4], mac[5]); apSsid = b; }   // nazwa sieci konfiguracyjnej – znana od startu, żeby podgląd ekranu „Konfiguracja WiFi” był pełny
static DNSServer dns; static uint32_t tStart = 0;

static bool apOk = false;
String wifiList = "[]";   // ostatnia lista sieci (JSON) – gotowa, zanim ktoś otworzy kreator
String wifiCollect(int n) {   // bez powtórzeń (kilka punktów tej samej sieci), od najsilniejszej
  JsonDocument d; JsonArray a = d.to<JsonArray>();
  for (int i = 0; i < n; i++) { String s = WiFi.SSID(i); if (!s.length()) continue; bool dup = false; for (JsonObject o : a) if (o["ssid"].as<String>() == s) { dup = true; break; } if (dup) continue;
    JsonObject o = a.add<JsonObject>(); o["ssid"] = s; o["rssi"] = WiFi.RSSI(i); o["lock"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN; }
  WiFi.scanDelete(); String out; serializeJson(d, out); return out;
}
static void startAP() {
  apName();
  { WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); int n = WiFi.scanNetworks(); if (n > 0) wifiList = wifiCollect(n); Serial.printf("[WiFi] znalezione sieci: %d\n", n); }   // przed startem sieci DESKDOTS – telefon się nie rozłącza
  WiFi.mode(WIFI_AP_STA); if (cfg.ssid.length()) WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str()); apOk = WiFi.softAP(apSsid.c_str()); dns.start(53, "*", WiFi.softAPIP());
  netState = NS_AP; netSince = millis();
  Serial.printf("[WiFi] siec konfiguracyjna %s: %s, http://192.168.4.1\n", apSsid.c_str(), apOk ? "dziala" : "BLAD");
}
static void netLed() {   // stan na diodzie płytki – widać go także bez paneli
  if (netState == NS_AP) { if (apOk) statusLed(0, 0, 40); else statusLed(40, 0, 0); }
  else if (netState == NS_OK) { if (WiFi.status() != WL_CONNECTED) statusLed(30, 15, 0); else if (millis() - netSince < 15000) statusLed(0, 30, 0); else statusLed(0, 0, 0); }
  else statusLed(30, 15, 0);
}
void netBegin() { apName();
  WiFi.persistent(false); WiFi.setHostname(cfg.host.c_str()); tStart = millis();
  if (!cfg.ssid.length()) { startAP(); return; }
  WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.enableIPv6(true);   // bez adresu IPv6 komputery Apple czekają 5–10 s przy każdym szukaniu deskdots.local
  WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str()); netState = NS_BOOT;
}
void netLoop() {
  uint32_t m = millis(); netLed();
  { static uint32_t apTry = 0; if (netState == NS_AP && !apOk && m - apTry > 10000) { apTry = m; memLog("ponawiam siec konfiguracyjna"); WiFi.mode(WIFI_OFF); delay(100); startAP(); } }
  if (netState == NS_BOOT && m - tStart > 2500) netState = NS_CONNECTING;
  if ((netState == NS_BOOT || netState == NS_CONNECTING) && WiFi.status() == WL_CONNECTED) {
    netState = NS_OK; netSince = m; timeBegin();
    MDNS.begin(cfg.host.c_str()); MDNS.addService("http", "tcp", 80); dataRefreshNow();
  }
  if (netState == NS_CONNECTING && m - tStart > 25000) startAP();           // nie udało się – tryb konfiguracji
  if (netState == NS_AP) { dns.processNextRequest();
    if (cfg.ssid.length() && WiFi.status() == WL_CONNECTED) { dns.stop(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); netState = NS_OK; netSince = m;
      timeBegin(); MDNS.begin(cfg.host.c_str()); dataRefreshNow(); } }
  static uint32_t lastTry = 0;                                                 // utrata WiFi – ponawiaj w tle
  static bool wOk = false; static uint32_t lostT = 0; bool wNow = WiFi.status() == WL_CONNECTED;
  if (netState == NS_OK && wNow != wOk) { if (wNow) devLog(0, "WiFi", lostT ? "Połączono ponownie po " + String((m - lostT) / 1000) + " s" : "Połączono z " + cfg.ssid + " (" + String(WiFi.RSSI()) + " dBm)"); else { lostT = m; devLog(2, "WiFi", "Utracono połączenie z " + cfg.ssid); } wOk = wNow; }
  { static bool tL = false; if (netState == NS_OK && wNow && !ts.synced && m - netSince > 60000 && !tL) { tL = true; devLog(2, "Czas", "Brak odpowiedzi serwera czasu " + cfg.ntp); } if (ts.synced) tL = false; }
  if (netState == NS_AP) { static bool apL = false; if (!apL) { apL = true; devLog(1, "WiFi", String(cfg.ssid.length() ? "Nie udało się połączyć" : "Brak zapisanej sieci") + " – tryb konfiguracji (" + apSsid + ")"); } }
  if (netState == NS_OK && WiFi.status() != WL_CONNECTED && m - lastTry > 15000) { lastTry = m; WiFi.reconnect(); }
}

// ---------- pamięć ----------
PsReg* PsReg::head = nullptr;
// Szybkiej pamięci wewnętrznej jest mało (obraz paneli, WiFi, TLS); duże dane i stosy zadań pobierających są w PSRAM.
void trashMem(); void logMem();
void memBegin() { heap_caps_malloc_extmem_enable(16);   // także krótkie teksty (kalendarz, odjazdy, nazwy) idą do PSRAM
  for (PsReg* p = PsReg::head; p; p = p->nx) p->f();
  logMem(); WX = psArr<Weather>(MAX_LOC); planes.p = psArr<Plane>(PL_MAX); planes.ap = psArr<Plane>(PL_MAX); mktP = psArr<Mkt>(1); uniP = psArr<Uni>(1); umoreP = psArr<UniMore>(1); trashMem(); }

// ---------- pobieranie w tle ----------
// Uwaga: stos w PSRAM, więc w tych zadaniach nie wolno zapisywać ani czytać pamięci flash (Preferences, LittleFS).
// Wcześniej każde źródło tworzyło własne zadanie (12–16 KB ciągłej pamięci wewnętrznej); gdy jej brakowało, pobranie po cichu nie ruszało.
// Teraz jest jedno stałe zadanie z kolejką (pobrania idą po kolei) i drugie dla Spotify, które musi odświeżać się co kilka sekund.
struct NetJob { void (*f)(void*); const char* n; };
static QueueHandle_t njQ[4] = {nullptr, nullptr, nullptr, nullptr}; static TaskHandle_t njT[4] = {nullptr, nullptr, nullptr, nullptr};   // 0 wspólna, 1 Spotify, 2 kalendarz (duże pliki czytają się długo), 3 prędkość łącza na żywo
static volatile bool njB = false; bool netBusy() { return njB; }
// przed każdym pobraniem krótka przerwa, a gdy pamięci jest mało – czekanie do 10 s, aż inne źródło ją zwolni
static void njTask(void* a) { QueueHandle_t q = njQ[(intptr_t)a]; NetJob j; for (;;) if (xQueueReceive(q, &j, portMAX_DELAY) == pdTRUE) { if (!a) { njB = false; delay(1000); for (int k = 0; k < 40 && heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) < 12000; k++) delay(250); njB = true; } uint32_t t0 = millis(); crumbJob((intptr_t)a, j.n); j.f(nullptr); crumbJob((intptr_t)a, nullptr); if (!a) njB = uxQueueMessagesWaiting(q) > 0; uint32_t d = millis() - t0; if (d > 30000) Serial.printf("[siec] %s: %u ms\n", j.n, (unsigned)d); } }
static bool njStart(int i) { if (njT[i]) return true; if (!njQ[i]) njQ[i] = xQueueCreate(12, sizeof(NetJob)); if (!njQ[i]) return false;
  if (xTaskCreatePinnedToCoreWithCaps(njTask, i == 3 ? "live" : i == 2 ? "kal" : i ? "siec2" : "siec", i == 1 ? 14336 : 20480, (void*)(intptr_t)i, 1, &njT[i], 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS) { njT[i] = nullptr; return false; } return true; }
void netWorker() { njStart(0); }   // na samym początku, póki pamięć jest wolna
bool netRun(void (*f)(void*), const char* name, uint8_t q) { NetJob j{f, name}; int i = q < 4 && njStart(q) ? q : 0; if (njStart(i) && xQueueSend(njQ[i], &j, 0) == pdTRUE) return true;
  static uint32_t at = 0; if (!at || millis() - at > 600000UL) { at = millis() | 1; devLog(2, "Pamięć", "Za mało pamięci na pobieranie danych w tle (najw. blok " + String((unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + " KB)"); } return false; }
