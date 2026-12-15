// WiFi: łączenie z zapisaną siecią, a bez niej tryb konfiguracji (punkt dostępu + portal)
#include "app.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <time.h>
NetState netState = NS_BOOT; String apSsid; uint32_t netSince = 0;
static DNSServer dns; static uint32_t tStart = 0;

static void startAP() {
  uint8_t mac[6]; WiFi.macAddress(mac); char b[24]; snprintf(b, sizeof b, "DESKDOTS-%02X%02X", mac[4], mac[5]); apSsid = b;
  WiFi.mode(cfg.ssid.length() ? WIFI_AP_STA : WIFI_AP); WiFi.softAP(apSsid.c_str()); dns.start(53, "*", WiFi.softAPIP());
  netState = NS_AP; netSince = millis();
}
void netBegin() {
  WiFi.persistent(false); WiFi.setHostname(cfg.host.c_str()); tStart = millis();
  if (!cfg.ssid.length()) { startAP(); return; }
  WiFi.mode(WIFI_STA); WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str()); netState = NS_BOOT;
}
void netLoop() {
  uint32_t m = millis();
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
  if (netState == NS_AP) { static bool apL = false; if (!apL) { apL = true; devLog(1, "WiFi", "Nie udało się połączyć – tryb konfiguracji (DeskDots-Setup)"); } }
  if (netState == NS_OK && WiFi.status() != WL_CONNECTED && m - lastTry > 15000) { lastTry = m; WiFi.reconnect(); }
}
