// Ślad przed zawieszeniem: co działało, gdy zadziałał watchdog albo program się wysypał. Pamięć RTC przetrwa restart (nie przetrwa wyłączenia prądu).
#include "app.h"
#include <esp_task_wdt.h>
struct Crumb { uint32_t magic, up; char job[4][10]; char scr[14]; char t0[16], t1[16]; };
RTC_NOINIT_ATTR static Crumb cr; static const uint32_t CMAGIC = 0x43524d42;
void crumbJob(int q, const char* n) { if (q >= 0 && q < 4) strlcpy(cr.job[q], n ? n : "", sizeof cr.job[0]); }
void crumbFrame() { cr.magic = CMAGIC; cr.up = millis(); strlcpy(cr.scr, currentId.c_str(), sizeof cr.scr); }
extern "C" void esp_task_wdt_isr_user_handler(void) { for (int c = 0; c < 2; c++) { TaskHandle_t h = xTaskGetCurrentTaskHandleForCore(c); strlcpy(c ? cr.t1 : cr.t0, h ? pcTaskGetName(h) : "?", sizeof cr.t0); } }
String crumbText() {   // przy starcie, zanim ślad zostanie nadpisany
  String s; if (cr.magic == CMAGIC) { for (auto& j : cr.job) j[9] = 0; cr.scr[13] = cr.t0[15] = cr.t1[15] = 0; String j; for (auto& q : cr.job) if (q[0]) j += String(j.length() ? "+" : "") + q;
    s = "po " + String(cr.up / 1000) + " s pracy, ekran " + (cr.scr[0] ? cr.scr : "?") + ", pobierało: " + (j.length() ? j : String("nic")); if (cr.t0[0] || cr.t1[0]) s += String(", zadania ") + cr.t0 + "/" + cr.t1; }
  memset(&cr, 0, sizeof cr); return s; }
// Fabrycznie 5 s: kilka szyfrowanych połączeń naraz potrafi zająć rdzeń na dłużej, choć nic się nie zawiesiło.
void wdtRelax() { esp_task_wdt_config_t c = {}; c.timeout_ms = 30000; c.idle_core_mask = 1; c.trigger_panic = true; esp_task_wdt_reconfigure(&c); }
