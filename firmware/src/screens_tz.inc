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
// przesunięcie strefy w sekundach dla chwili t, z reguły POSIX. Bez setenv/tzset: w tej bibliotece każda zmiana TZ gubi pamięć (ok. 1,7 KB na sekundę wyświetlania stref)
static const char* tzName_(const char* p) { if (*p == '<') { while (*p && *p != '>') p++; return *p ? p + 1 : p; } while ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) p++; return p; }
static const char* tzHms(const char* p, long& s) { int sg = 1; if (*p == '-' || *p == '+') { if (*p == '-') sg = -1; p++; } long v[3] = {0, 0, 0}; for (int i = 0; i < 3; i++) { while (*p >= '0' && *p <= '9') v[i] = v[i] * 10 + (*p++ - '0'); if (*p != ':') break; p++; } s = sg * (v[0] * 3600 + v[1] * 60 + v[2]); return p; }
static long tzDn(int y, int m, int d) { y -= m <= 2; long era = y / 400; unsigned yo = y - era * 400, dy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return era * 146097L + (long)(yo * 365 + yo / 4 - yo / 100 + dy) - 719468L; }
static const char* tzRuleAt(const char* p, int y, long& s) {   // „,Mm.w.d/czas” → sekundy lokalne od 1970
  long v[3] = {0, 0, 0}, tm_ = 7200; if (*p == ',') p++; if (*p == 'M') p++; for (int i = 0; i < 3; i++) { while (*p >= '0' && *p <= '9') v[i] = v[i] * 10 + (*p++ - '0'); if (*p == '.') p++; } if (*p == '/') p = tzHms(p + 1, tm_);
  static const uint8_t ML[] = {31,28,31,30,31,30,31,31,30,31,30,31}; int m = v[0] < 1 ? 1 : v[0] > 12 ? 12 : v[0], n = ML[m - 1] + (m == 2 && (y % 4 == 0 && (y % 100 || y % 400 == 0))); long d1 = tzDn(y, m, 1); int w1 = (int)((d1 + 4) % 7), d = 1 + ((int)v[2] - w1 + 7) % 7 + ((int)v[1] - 1) * 7; while (d > n) d -= 7; s = (d1 + d - 1) * 86400L + tm_; return p; }
static long tzOff(const char* r, long long t) { long so, dof; const char* p = tzHms(tzName_(r), so); so = -so; if (!*p) return so; p = tzName_(p); if (*p && *p != ',') { p = tzHms(p, dof); dof = -dof; } else dof = so + 3600; if (*p != ',') return so;
  long dd = (long)((t + so) / 86400) + 719468L; long era = dd / 146097; unsigned de = dd - era * 146097, ye = (de - de / 1460 + de / 36524 - de / 146096) / 365, dy = de - (365 * ye + ye / 4 - ye / 100), mp = (5 * dy + 2) / 153; int y = (int)(ye + era * 400) + (mp >= 10 ? 1 : 0);
  long a, b; p = tzRuleAt(p, y, a); tzRuleAt(p, y, b); long long ua = (long long)a - so, ub = (long long)b - dof; bool dst = ua < ub ? t >= ua && t < ub : t >= ua || t < ub; return dst ? dof : so; }
#ifdef HOST
time_t utcNow();
#define UTCNOW utcNow()
#else
#define UTCNOW time(nullptr)
#endif
struct Zt { String lab; int h, m; bool ok; int dd = 0; };   // dd: 0 dziś, 1 jutro, -1 wczoraj
static Zt zoneNow(const String& e0, struct tm* full = nullptr) { Zt z{"", 0, 0, false}; String iana = e0, nam, rule; int b1 = e0.indexOf('|'); if (b1 > 0) { iana = e0.substring(0, b1); int b2 = e0.indexOf('|', b1 + 1); if (b2 > 0) { nam = e0.substring(b1 + 1, b2); rule = e0.substring(b2 + 1); rule.replace(";", ","); } } int sl = iana.lastIndexOf('/'); z.lab = iana.substring(sl + 1); z.lab.replace("_", " "); if (nam.length()) z.lab = nam; z.lab.toUpperCase();
  const char* px_ = nullptr; for (auto& e : TZMAP) if (iana == e[0]) px_ = e[1]; if (rule.length()) px_ = rule.c_str(); if (!px_) return z;
  time_t s = UTCNOW; s += tzOff(px_, s); struct tm a; gmtime_r(&s, &a); if (full) *full = a; z.h = a.tm_hour; z.m = a.tm_min; z.ok = true; z.dd = a.tm_wday == now.tm_wday ? 0 : a.tm_wday == (now.tm_wday + 1) % 7 ? 1 : -1; return z; }
static String zoneFind(const char* iana) { String l = cfg.zones + ","; size_t k = strlen(iana); while (l.length()) { int p = l.indexOf(','); String z = l.substring(0, p); z.trim(); l = l.substring(p + 1); if (k && z.startsWith(iana) && (z.length() == k || z[k] == '|')) return z; } return String(""); }   // wpis strefy z ustawień po nazwie IANA
static int zoneList(Zt* out, int mx, bool withLocal) { int n = 0; if (withLocal) { String c = X()["tzCity"] | ""; c.toUpperCase(); if (!c.length()) c = cityU(); out[n++] = {c.substring(0, 10), now.tm_hour, now.tm_min, true}; }
  String l = cfg.zones + ","; while (l.length() && n < mx) { int p = l.indexOf(','); String z = l.substring(0, p); z.trim(); l = l.substring(p + 1); if (z.length()) { JsonVariantConst own = X()["scrP"][curKey]["z"]; if (own.is<JsonArrayConst>() && own.size()) { bool hit = false; for (JsonVariantConst o : own.as<JsonArrayConst>()) { const char* k = o | ""; size_t kl = strlen(k); if (kl && z.startsWith(k) && (z.length() == kl || z[kl] == '|')) hit = true; } if (!hit) continue; } Zt q = zoneNow(z); if (q.ok) out[n++] = q; } } return n; }   // własny wybór miast dla ekranu
static void dayNight(int cx, int cy, bool day) { if (day) sunI(cx, cy, 3); else { disc(cx, cy, 4, RGB{220,220,200}); disc(cx + 2, cy - 1, 3, BLK); } }
static void zoneScreen(bool first) { Zt Z[6]; int n = zoneList(Z, 6, first); if (!n) { eF = true; textC(T("DODAJ STREFY","ADD TIME ZONES"), W / 2, 22, 1, GRY); text3C(T("USTAWIENIA EKRANÓW → CZAS","SCREEN SETTINGS → TIME"), W / 2, 38, SOFT); return; }
  if (!one() && n > 1) {   // wiersze na całą szerokość: miasto i różnica czasu po lewej, godzina po prawej
    int per = min(n, 3), pages = (n + per - 1) / per, pg = pages > 1 ? (t / 3000) % pages : 0, i0 = min(pg * per, n - per), rh = 64 / per;
    for (int j = 0; j < per; j++) { int i = i0 + j; Zt& z = Z[i]; bool day = z.h >= 6 && z.h < 20, home = !i && first; int y0 = j * rh + (per == 3 && j ? 1 : 0), k = per == 2 && W > 128 ? 3 : 2, ym = y0 + rh / 2; RGB g = day ? RGB{58,44,8} : RGB{14,20,58};
      for (int x = 0; x < W / 2; x++) rect(x, y0, 1, rh, mixc(g, BLK, (float)x / (W / 2))); dayNight(10, ym, day);
      String hm = pad2(z.h) + ":" + pad2(z.m); int tx = W - 5 - tw(hm, k); text(hm, tx, ym - (7 * k) / 2, k, WHT);
      int df = z.h * 60 + z.m + z.dd * 1440 - now.tm_hour * 60 - now.tm_min, ad = abs(df); String s = !df ? String(T("TEN SAM CZAS","SAME TIME")) : String(df > 0 ? "+" : "-") + (ad / 60) + (ad % 60 ? ":" + pad2(ad % 60) : String("")) + " H"; if (z.dd) s += z.dd > 0 ? T(" · JUTRO"," · TOMORROW") : T(" · WCZORAJ"," · YESTERDAY"); if (home) s = T("TUTAJ","HERE");
      int w = tx - 27; textL(z.lab, w, 22, ym - 8, home ? AMB : WHT); text3L(s, w, 22, ym + 3, day ? RGB{214,170,60} : RGB{130,150,220}); if (j) for (int x = 0; x < W; x += 3) px(x, y0, DIM); }
    if (pages > 1) for (int i = 0; i < pages; i++) px(W - 2, 29 + i * 3, i == pg ? WHT : DIM); return; }
  int per = one() ? 2 : min(n, cfg.panels == 2 ? 2 : 3), pages = (n + per - 1) / per, pg = pages > 1 ? (t / 3000) % pages : 0, cnt = min(per, n - pg * per);
  for (int j = 0; j < cnt; j++) { int i = pg * per + j; Zt& z = Z[i]; bool day = z.h >= 6 && z.h < 20; RGB col = i == 0 && first ? clkCol() : AMB; String hm = pad2(z.h) + ":" + pad2(z.m);
    if (one()) { int y = j * 32; text3L(z.lab, 44, 3, y + 3, i == 0 && first ? WHT : GRY); dayNight(56, y + 5, day); textC(hm, 32, y + 12, 2, col); if (j) for (int x = 4; x < 60; x += 3) px(x, 31, DIM); continue; }
    int cw = W / cnt, cx = cw * j + cw / 2; if (tw(z.lab, 1) <= cw - 4) textC(z.lab, cx, 5, 1, i == 0 && first ? WHT : GRY); else text3CW(z.lab, cw - 4, cx, 6, i == 0 && first ? WHT : GRY); textC(hm, cx, 22, cw >= 90 ? 3 : 2, col); dayNight(cx, 52, day);
    if (j) for (int y = 4; y < 60; y += 3) px(cw * j, y, DIM); }
  if (pages > 1) for (int i = 0; i < pages; i++) px(W - 3 - i * 3, 62, i == pg ? WHT : DIM); }
static void cWorld() { zoneScreen(true); }
static void cZones() { zoneScreen(false); }
