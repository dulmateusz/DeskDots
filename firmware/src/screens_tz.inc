// ======================= Strefy czasowe (cfg.zones – nazwy IANA → reguły POSIX dla ESP32) =======================
static const char* TZMAP[][2] = {
  {"America/Los_Angeles","PST8PDT,M3.2.0,M11.1.0"},{"America/Vancouver","PST8PDT,M3.2.0,M11.1.0"},{"America/Denver","MST7MDT,M3.2.0,M11.1.0"},{"America/Phoenix","MST7"},
  {"America/Chicago","CST6CDT,M3.2.0,M11.1.0"},{"America/Mexico_City","CST6"},{"America/New_York","EST5EDT,M3.2.0,M11.1.0"},{"America/Toronto","EST5EDT,M3.2.0,M11.1.0"},
  {"America/Anchorage","AKST9AKDT,M3.2.0,M11.1.0"},{"Pacific/Honolulu","HST10"},{"America/Sao_Paulo","<-03>3"},{"America/Buenos_Aires","<-03>3"},
  {"Europe/London","GMT0BST,M3.5.0/1,M10.5.0"},{"Europe/Dublin","GMT0IST,M3.5.0/1,M10.5.0"},{"Europe/Lisbon","WET0WEST,M3.5.0/1,M10.5.0"},
  {"Europe/Warsaw","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Berlin","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Paris","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Madrid","CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europe/Rome","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Amsterdam","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Zurich","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Vienna","CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europe/Prague","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Stockholm","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Oslo","CET-1CEST,M3.5.0,M10.5.0/3"},{"Europe/Copenhagen","CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europe/Helsinki","EET-2EEST,M3.5.0/3,M10.5.0/4"},{"Europe/Kyiv","EET-2EEST,M3.5.0/3,M10.5.0/4"},{"Europe/Kiev","EET-2EEST,M3.5.0/3,M10.5.0/4"},{"Europe/Athens","EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"Europe/Vilnius","EET-2EEST,M3.5.0/3,M10.5.0/4"},{"Europe/Istanbul","<+03>-3"},{"Europe/Moscow","MSK-3"},{"Asia/Dubai","<+04>-4"},{"Asia/Kolkata","IST-5:30"},
  {"Asia/Bangkok","<+07>-7"},{"Asia/Singapore","<+08>-8"},{"Asia/Shanghai","CST-8"},{"Asia/Hong_Kong","HKT-8"},{"Asia/Tokyo","JST-9"},{"Asia/Seoul","KST-9"},
  {"Australia/Sydney","AEST-10AEDT,M10.1.0,M4.1.0/3"},{"Australia/Perth","AWST-8"},{"Pacific/Auckland","NZST-12NZDT,M9.5.0,M4.1.0/3"},{"UTC","UTC0"}};
struct Zt { String lab; int h, m; bool ok; };
static Zt zoneNow(const String& iana) { Zt z{"", 0, 0, false}; int sl = iana.lastIndexOf('/'); z.lab = iana.substring(sl + 1); z.lab.replace("_", " "); z.lab.toUpperCase();
  const char* px_ = nullptr; for (auto& e : TZMAP) if (iana == e[0]) px_ = e[1]; if (!px_) return z;
  time_t s = time(nullptr); setenv("TZ", px_, 1); tzset(); struct tm a; localtime_r(&s, &a); setenv("TZ", cfg.tz.c_str(), 1); tzset(); z.h = a.tm_hour; z.m = a.tm_min; z.ok = true; return z; }
static int zoneList(Zt* out, int mx, bool withLocal) { int n = 0; if (withLocal) { out[n++] = {cityU().substring(0, 10), now.tm_hour, now.tm_min, true}; }
  String l = cfg.zones + ","; while (l.length() && n < mx) { int p = l.indexOf(','); String z = l.substring(0, p); z.trim(); l = l.substring(p + 1); if (z.length()) { Zt q = zoneNow(z); if (q.ok) out[n++] = q; } } return n; }
static void dayNight(int cx, int cy, bool day) { if (day) sunI(cx, cy, 3); else { disc(cx, cy, 4, RGB{220,220,200}); disc(cx + 2, cy - 1, 3, BLK); } }
static void zoneScreen(bool first) { Zt Z[6]; int n = zoneList(Z, 6, first); if (!n) { eF = true; textC(T("DODAJ STREFY","ADD TIME ZONES"), W / 2, 22, 1, GRY); text3C(T("USTAWIENIA EKRANÓW → CZAS","SCREEN SETTINGS → TIME"), W / 2, 38, SOFT); return; }
  int per = one() ? 2 : min(n, cfg.panels == 2 ? 2 : 3), pages = (n + per - 1) / per, pg = pages > 1 ? (t / 3000) % pages : 0, cnt = min(per, n - pg * per);
  for (int j = 0; j < cnt; j++) { int i = pg * per + j; Zt& z = Z[i]; bool day = z.h >= 6 && z.h < 20; RGB col = i == 0 && first ? clkCol() : AMB; String hm = pad2(z.h) + ":" + pad2(z.m);
    if (one()) { int y = j * 32; text3(fit3(z.lab, 44), 3, y + 3, i == 0 && first ? WHT : GRY); dayNight(56, y + 5, day); textC(hm, 32, y + 12, 2, col); if (j) for (int x = 4; x < 60; x += 3) px(x, 31, DIM); continue; }
    int cw = W / cnt, cx = cw * j + cw / 2; if (tw(z.lab, 1) <= cw - 4) textC(z.lab, cx, 5, 1, i == 0 && first ? WHT : GRY); else text3C(fit3(z.lab, cw - 4), cx, 6, i == 0 && first ? WHT : GRY); textC(hm, cx, 22, cw >= 90 ? 3 : 2, col); dayNight(cx, 52, day);
    if (j) for (int y = 4; y < 60; y += 3) px(cw * j, y, DIM); }
  if (pages > 1) for (int i = 0; i < pages; i++) px(W - 3 - i * 3, 62, i == pg ? WHT : DIM); }
static void cWorld() { zoneScreen(true); }
static void cZones() { zoneScreen(false); }
static void worldW(int x, int y) {   // kafelek dashboardu 64×32: dwie pierwsze strefy
  Zt Z[2]; int n = zoneList(Z, 2, false); if (!n) { text3C(T("STREFY –","ZONES –"), x + 32, y + 13, GRY); return; }
  for (int i = 0; i < n; i++) { int yy = y + 2 + i * 15; text3(fit3(Z[i].lab, 30), x + 2, yy + 1, GRY); String hm = pad2(Z[i].h) + ":" + pad2(Z[i].m); text(hm, x + 62 - tw(hm, 1), yy, 1, AMB); } }
