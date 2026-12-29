#pragma once
#include <Arduino.h>
enum { WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
struct HWiFi { int status() { return WL_CONNECTED; } int RSSI() { return -58; } String SSID() { return "DOM_5G"; } int channel() { return 36; } IPAddress dnsIP() { return IPAddress(1, 1, 1, 1); } IPAddress gatewayIP() { return IPAddress(192, 168, 1, 1); } IPAddress localIP() { return IPAddress(192, 168, 1, 47); } String macAddress() { return "34:85:18:3F:2A:7C"; } }; extern HWiFi WiFi;
struct WiFiClient { bool connect(IPAddress, int, int = 0) { return true; } void stop() {} };
