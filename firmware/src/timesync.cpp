// Czas i data z serwera NTP przez WiFi (strefa czasowa i serwery z ustawień)
#include "app.h"
#include <esp_sntp.h>
TimeState ts;
static void onSync(struct timeval*) { if (!ts.synced) devLog(0, "Czas", "Zsynchronizowano z " + cfg.ntp); ts.synced = true; ts.last = time(nullptr); ts.count++; }
void timeBegin() {
  sntp_set_time_sync_notification_cb(onSync);
  sntp_set_sync_interval((uint32_t)max<uint16_t>(cfg.ntpEvery, 15) * 60000UL);
  if (esp_sntp_enabled()) esp_sntp_stop();
  configTzTime(cfg.tz.c_str(), cfg.ntp.c_str(), cfg.ntp2.length() ? cfg.ntp2.c_str() : "pool.ntp.org", "time.google.com");
}
void timeSyncNow() { timeBegin(); }
