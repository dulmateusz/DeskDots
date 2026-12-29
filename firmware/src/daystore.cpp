// Liczniki bieżącego dnia (/day.bin): samoloty, energia z miernika prądu, YouTube od rana. Przetrwają restart i aktualizację.
// Zapis co 10 min, tylko gdy coś się zmieniło, oraz przed każdym zaplanowanym restartem. Plik ma 0,2–8 KB, więc flash wystarczy na dziesiątki lat.
#include "app.h"
#include <LittleFS.h>
#include <rom/crc.h>
uint32_t* plSeen = nullptr;   // skróty znaków lotów policzonych dziś – żeby po restarcie nie liczyć tych samych drugi raz
struct DayFile { uint32_t magic, len; int32_t day; int32_t today; uint16_t hr[24]; float rv[3]; char rc[3][12]; double wh; int32_t ytOk, subs0, views0; };
static const uint32_t DMAGIC = 0x44444431; static bool restored = false; static uint32_t lastCrc = 0, savedAt = 0;
// historia lotów po dniach (/loty.bin): ostatnie 90 dni, 140 B na dzień; dzisiejszy wpis odświeża się razem z licznikami
PDay* plD = nullptr; int plDN = 0; static uint32_t plCrc = 0;
static int32_t dnOf(const struct tm& t) { int y = t.tm_year + 1900 - 1; return (y - 1969) * 365 + y / 4 - 492 - y / 100 + 19 + y / 400 - 4 + t.tm_yday; }   // dzień od 1.01.1970
static PDay* plToday(bool add) { struct tm t; if (!plD || !nowTm(&t)) return nullptr; int32_t d = dnOf(t); if (plDN && plD[plDN - 1].dn == d) return &plD[plDN - 1]; if (!add) return nullptr; if (plDN >= PL_DAYS) { memmove(plD, plD + 1, sizeof(PDay) * (PL_DAYS - 1)); plDN = PL_DAYS - 1; } plD[plDN] = PDay(); plD[plDN].dn = d; return &plD[plDN++]; }
static void plLoad() { plD = psArr<PDay>(PL_DAYS); File f = LittleFS.open("/loty.bin", "r"); if (!f) return; uint32_t h[2] = {0, 0}, c = 0; if (f.read((uint8_t*)h, 8) == 8 && h[0] == 0x504C4401 && h[1] <= PL_DAYS && f.read((uint8_t*)plD, h[1] * sizeof(PDay)) == h[1] * sizeof(PDay) && f.read((uint8_t*)&c, 4) == 4 && c == crc32_le(0, (uint8_t*)plD, h[1] * sizeof(PDay))) { plDN = h[1]; plCrc = c; } f.close(); }
void plAirline(const char* cs) { if (strlen(cs) < 4 || !isalpha(cs[0]) || !isalpha(cs[1]) || !isalpha(cs[2]) || !isdigit(cs[3])) return; PDay* d = plToday(true); if (!d) return; if (!strncmp(cs, "WMT", 3) || !strncmp(cs, "WUK", 3)) cs = "WZZ1";   // Wizz Air ma kilka kodów
  int e = -1; for (int i = 0; i < 8; i++) { if (!strncmp(d->al[i], cs, 3)) { d->ac[i]++; return; } if (e < 0 && !d->al[i][0]) e = i; } if (e < 0) { e = 0; for (int i = 1; i < 8; i++) if (d->ac[i] < d->ac[e]) e = i; if (d->ac[e] > 1) return; d->ac[e] = 0; } memcpy(d->al[e], cs, 3); d->al[e][3] = 0; d->ac[e]++; }
void plDaySync(bool save) {   // dzisiejsze liczniki → wpis dnia; przy zmianie doby licznik dotyczy jeszcze wczoraj, więc trafia do ostatniego wpisu
  struct tm t; if (!plD || !nowTm(&t) || planes.day < 0) return; PDay* d = planes.day == t.tm_yday ? plToday(planes.today > 0) : plDN ? &plD[plDN - 1] : nullptr; if (d && planes.today >= d->n) { d->n = planes.today; d->arr = planes.mvA; d->dep = planes.mvD; memcpy(d->hr, planes.hr, sizeof d->hr); for (int i = 0; i < 3; i++) { d->rv[i] = planes.rv[i]; strlcpy(d->rc[i], planes.rc[i].c_str(), 12); } }
  if (!save || !plDN || noSave) return; uint32_t h[2] = {0x504C4401, (uint32_t)plDN}, c = crc32_le(0, (uint8_t*)plD, plDN * sizeof(PDay)); if (c == plCrc) return; File f = LittleFS.open("/loty.tmp", "w"); if (!f) return; size_t w = f.write((uint8_t*)h, 8) + f.write((uint8_t*)plD, plDN * sizeof(PDay)) + f.write((uint8_t*)&c, 4); f.close(); if (w == 12 + plDN * sizeof(PDay)) { LittleFS.rename("/loty.tmp", "/loty.bin"); plCrc = c; } else LittleFS.remove("/loty.tmp"); }
String plDaysJson() { plDaySync(false); String o; o.reserve(64 + plDN * 260); o = "{\"days\":["; for (int i = plDN - 1; i >= 0; i--) { PDay& d = plD[i]; if (o.length() > 12) o += ','; o += "{\"d\":" + String(d.dn) + ",\"n\":" + d.n + ",\"a\":" + d.arr + ",\"o\":" + d.dep + ",\"h\":["; for (int k = 0; k < 24; k++) { if (k) o += ','; o += String(d.hr[k]); } o += "],\"al\":["; bool f = true; for (int k = 0; k < 8; k++) if (d.al[k][0]) { if (!f) o += ','; f = false; o += "[\"" + String(d.al[k]) + "\"," + d.ac[k] + "]"; } o += "],\"r\":["; for (int k = 0; k < 3; k++) { if (k) o += ','; o += "[\"" + String(d.rc[k]) + "\"," + String(d.rv[k], k ? 0 : 1) + "]"; } o += "]}"; } return o + "]}"; }
// ruch w internecie z ostatniej doby (/ruch.bin, 1,2 KB)
void udayLoad() { File f = LittleFS.open("/ruch.bin", "r"); if (!f) return; UniDayT* d = psArr<UniDayT>(1); if (d && f.read((uint8_t*)d, sizeof *d) == sizeof *d && !uday.slot) uday = *d; f.close(); free(d); }
void udaySave() { static uint32_t last = 0; if (noSave) return; if (!uday.slot || uday.slot == last) return; File f = LittleFS.open("/ruch.tmp", "w"); if (!f) return; size_t w = f.write((uint8_t*)&uday, sizeof uday); f.close(); if (w == sizeof uday) { LittleFS.rename("/ruch.tmp", "/ruch.bin"); last = uday.slot; } else LittleFS.remove("/ruch.tmp"); }
static int32_t dayKey(const struct tm& t) { return (t.tm_year + 1900) * 1000 + t.tm_yday; }
void daySave() {
  struct tm t; if (noSave || !restored || !nowTm(&t)) return; udaySave(); DayFile d; memset(&d, 0, sizeof d); d.magic = DMAGIC; d.day = dayKey(t); int n = 0;
  if (planes.day == t.tm_yday) { d.today = planes.today; d.ytOk = min(planes.mvA, 2047) << 8 | min(planes.mvD, 2047) << 19;   /* ruch na lotnisku w wolnych bitach – stary plik dalej się czyta */ n = min(planes.today, (int)PL_SEEN); memcpy(d.hr, planes.hr, sizeof d.hr); for (int i = 0; i < 3; i++) { d.rv[i] = planes.rv[i]; strlcpy(d.rc[i], planes.rc[i].c_str(), 12); } }
  plDaySync(true); if (sens.whYday == t.tm_yday) d.wh = sens.whDay; if (yt.day == t.tm_yday) { d.ytOk |= 1; d.subs0 = yt.subs0; d.views0 = yt.views0; }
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
  struct tm t; if (!restored) { if (!plSeen) plSeen = psArr<uint32_t>(PL_SEEN); if (!plD) { plLoad(); udayLoad(); } if (!nowTm(&t)) return; restore(t); restored = true; savedAt = millis(); return; }
  if (millis() - savedAt > 600000UL) daySave(); }
