// Liczniki bieżącego dnia (/day.bin): samoloty, energia z INA260, YouTube od rana. Przetrwają restart i aktualizację.
// Zapis co 10 min, tylko gdy coś się zmieniło, oraz przed każdym zaplanowanym restartem. Plik ma 0,2–8 KB, więc flash wystarczy na dziesiątki lat.
#include "app.h"
#include <LittleFS.h>
#include <rom/crc.h>
uint32_t* plSeen = nullptr;   // skróty znaków lotów policzonych dziś – żeby po restarcie nie liczyć tych samych drugi raz
struct DayFile { uint32_t magic, len; int32_t day; int32_t today; uint16_t hr[24]; float rv[3]; char rc[3][12]; double wh; int32_t ytOk, subs0, views0; };
static const uint32_t DMAGIC = 0x44444431; static bool restored = false; static uint32_t lastCrc = 0, savedAt = 0;
static int32_t dayKey(const struct tm& t) { return (t.tm_year + 1900) * 1000 + t.tm_yday; }
void daySave() {
  struct tm t; if (!restored || !nowTm(&t)) return; DayFile d; memset(&d, 0, sizeof d); d.magic = DMAGIC; d.day = dayKey(t); int n = 0;
  if (planes.day == t.tm_yday) { d.today = planes.today; d.ytOk = min(planes.mvA, 2047) << 8 | min(planes.mvD, 2047) << 19;   /* ruch na lotnisku w wolnych bitach – stary plik dalej się czyta */ n = min(planes.today, (int)PL_SEEN); memcpy(d.hr, planes.hr, sizeof d.hr); for (int i = 0; i < 3; i++) { d.rv[i] = planes.rv[i]; strlcpy(d.rc[i], planes.rc[i].c_str(), 12); } }
  if (sens.whYday == t.tm_yday) d.wh = sens.whDay; if (yt.day == t.tm_yday) { d.ytOk |= 1; d.subs0 = yt.subs0; d.views0 = yt.views0; }
  d.len = sizeof d + n * 4; savedAt = millis(); if (!d.today && d.wh == 0 && !d.ytOk) return;
  uint32_t c = crc32_le(0, (uint8_t*)&d, sizeof d); if (n) c = crc32_le(c, (uint8_t*)plSeen, n * 4); if (c == lastCrc) return;
  File f = LittleFS.open("/day.tmp", "w"); if (!f) return; size_t w = f.write((uint8_t*)&d, sizeof d); if (n) w += f.write((uint8_t*)plSeen, n * 4); w += f.write((uint8_t*)&c, 4); f.close();
  if (w == d.len + 4) { LittleFS.rename("/day.tmp", "/day.bin"); lastCrc = c; } else LittleFS.remove("/day.tmp"); }
static void restore(const struct tm& t) {
  File f = LittleFS.open("/day.bin", "r"); if (!f) return; DayFile d; uint32_t c = 0; bool ok = f.read((uint8_t*)&d, sizeof d) == sizeof d && d.magic == DMAGIC && d.day == dayKey(t) && d.len >= sizeof d && d.len <= sizeof d + PL_SEEN * 4; int n = ok ? (d.len - sizeof d) / 4 : 0;
  if (ok && n) ok = f.read((uint8_t*)plSeen, n * 4) == (size_t)n * 4; if (ok) ok = f.read((uint8_t*)&c, 4) == 4; f.close(); if (!ok) return;
  uint32_t k = crc32_le(0, (uint8_t*)&d, sizeof d); if (n) k = crc32_le(k, (uint8_t*)plSeen, n * 4); if (k != c || d.today < n) return; lastCrc = c;
  if (d.today) { planes.day = t.tm_yday; planes.today = d.today; planes.mvA = d.ytOk >> 8 & 2047; planes.mvD = d.ytOk >> 19 & 2047; memcpy(planes.hr, d.hr, sizeof d.hr); for (int i = 0; i < 3; i++) { d.rc[i][11] = 0; planes.rv[i] = d.rv[i]; planes.rc[i] = d.rc[i]; } }
  if (d.wh > 0) { sens.whDay = d.wh + (sens.whYday == t.tm_yday ? sens.whDay : 0); sens.whYday = t.tm_yday; } if (d.ytOk & 1) { yt.day = t.tm_yday; yt.subs0 = d.subs0; yt.views0 = d.views0; }
  Serial.printf("[dzien] odczytano: samoloty %d\n", (int)d.today); }
void dayLoop() {   // przed pobieraniem danych: najpierw odczyt, potem liczenie
  struct tm t; if (!restored) { if (!plSeen) plSeen = psArr<uint32_t>(PL_SEEN); if (!nowTm(&t)) return; restore(t); restored = true; savedAt = millis(); return; }
  if (millis() - savedAt > 600000UL) daySave(); }
