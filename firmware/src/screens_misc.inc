// ======================= port z symulatora 26.001512: odliczanie (wydarzenia), data, sieć =======================
struct Ev { String n; char k; long dn; int days, age; };   // k: b = urodziny, a = rocznica, t = wyjazd, e = wydarzenie
static int evAll(Ev* out, int mx) {
  JsonDocument d; deserializeJson(d, cfg.events); long td = today(); int n = 0;
  for (JsonObject e : d.as<JsonArray>()) { const char* ds = e["d"] | ""; if (strlen(ds) < 10) continue; int y = atoi(ds), m = atoi(ds + 5), dd = atoi(ds + 8); long dn; int age = 0;
    if (e["y"] | false) { int yy = now.tm_year + 1900; dn = dayNum(yy, m, dd); if (dn < td) { yy++; dn = dayNum(yy, m, dd); } age = y > 1900 ? yy - y : 0; } else dn = dayNum(y, m, dd);
    if (dn < td) continue; const char* k = e["k"] | "event"; Ev v{String((const char*)(e["n"] | "")), !strcmp(k, "bday") ? 'b' : !strcmp(k, "anniv") ? 'a' : !strcmp(k, "trip") ? 't' : 'e', dn, (int)(dn - td), age};
    v.n.toUpperCase(); bool nw = n < mx; int i = nw ? n++ : mx - 1; if (!nw && v.days >= out[i].days) continue; out[i] = v;
    for (int j = i; j > 0 && out[j].days < out[j - 1].days; j--) { Ev tmp = out[j]; out[j] = out[j - 1]; out[j - 1] = tmp; } }
  for (int c = 0; c < calN; c++) { if (calEv[c].hid) continue; Ev v{calEv[c].n, calEv[c].k, calEv[c].dn, (int)(calEv[c].dn - td), 0}; if (v.days < 0) continue;   // + wydarzenia z kalendarzy iCal
    bool nw = n < mx; int i = nw ? n++ : mx - 1; if (!nw && v.days >= out[i].days) continue; out[i] = v;
    for (int j = i; j > 0 && out[j].days < out[j - 1].days; j--) { Ev tmp = out[j]; out[j] = out[j - 1]; out[j - 1] = tmp; } }
  return n; }
static RGB evCol(char k) { return k == 'b' ? RGB{255,120,180} : k == 't' ? CY : k == 'a' ? RED : AMB; }
static void heartI(int cx, int cy, int s, RGB c) { disc(cx - 3 * s, cy - 2 * s, 3 * s, c); disc(cx + 3 * s, cy - 2 * s, 3 * s, c); for (int j = 0; j < 6 * s; j++) rect(cx - 6 * s + j, cy - 2 * s + j, max(1, 12 * s - 2 * j), 1, c); }
static void giftI(int cx, int cy, int s) { RGB c{255,120,180}; rect(cx - 7 * s, cy - 3 * s, 14 * s, 10 * s, c); rect(cx - 8 * s, cy - 6 * s, 16 * s, 4 * s, mixc(c, WHT, .3f)); rect(cx - s, cy - 6 * s, 2 * s, 13 * s, YEL); disc(cx - 3 * s, cy - 8 * s, 2 * s, YEL); disc(cx + 3 * s, cy - 8 * s, 2 * s, YEL); }
static void caseI(int cx, int cy, int s) { rect(cx - 9 * s, cy - 5 * s, 18 * s, 13 * s, CY); rect(cx - 3 * s, cy - 8 * s, 6 * s, 3 * s, GRY); rect(cx - 9 * s, cy, 18 * s, s, BLK); }
static void starI(int cx, int cy, int r) { for (int i = 0; i < 10; i++) { float a = -PI / 2 + i * PI / 5, rr = i % 2 ? r * 0.45f : r; line(cx, cy, cx + cosf(a) * rr, cy + sinf(a) * rr, YEL, 2); } disc(cx, cy, lroundf(r * 0.4f), YEL); }
static void evIcon(char k, int cx, int cy, int s) { if (k == 'b') giftI(cx, cy, s); else if (k == 't') caseI(cx, cy, s); else if (k == 'a') heartI(cx, cy, s * 2, RED); else starI(cx, cy, 6 * s); }
static String inDays(int d) { if (d == 0) return T("DZIŚ","TODAY"); if (d == 1) return T("JUTRO","TOMORROW"); return String(T("ZA ","IN ")) + d + T(" DNI"," DAYS"); }
static void noEv(const char* pl, const char* e) { eF = true; textC(T(pl, e), W / 2, 28, 1, GRY); }
static void oEvW(const Ev& e, const String& head); static void oListW(Ev* E, int m, int pg, int pages); static void oWorkW(int nowM, int st, int en_);
static void evBig(const Ev& e, const String& head) { if (one()) { evIcon(e.k, 32, 10, 1); text3CW(e.n, 62, 32, 21, WHT); textC(String(e.days), 32, 30, 2, evCol(e.k)); text3C(e.days == 1 ? T("DZIEŃ","DAY") : T("DNI","DAYS"), 32, 50, GRY); return; }
  if (W > 128) { oEvW(e, head); return; }
  evIcon(e.k, 32, 30, 2); int c = RF(), w = rwF(); if (head.length()) text3C(head, c, 3, GRY); textC(e.n, c, 12, fitK(e.n, 2, w), WHT); textC(inDays(e.days), c, 32, fitK(inDays(e.days), 2, w), evCol(e.k));
  int y, m, d, wd; dateOf(e.dn, y, m, d, wd); text3C(DN(wd) + " " + pad2(d) + "." + pad2(m) + "." + y + (e.age ? " · " + String(e.age) + T(" LAT"," Y") : ""), c, 54, GRY); }
static void oNext() { Ev E[1]; if (!evAll(E, 1)) { noEv("BRAK WYDARZEŃ","NO EVENTS"); return; } evBig(E[0], T("NAJBLIŻSZE","NEXT UP")); }
static void oList() { Ev E[12]; int n = evAll(E, 12), lim = X()["listDays"] | 60; int m = 0; for (int i = 0; i < n; i++) if (!lim || E[i].days <= lim) E[m++] = E[i];
  if (!m) { noEv("BRAK WYDARZEŃ","NO EVENTS"); return; } int pages, pg = pageOf(m, 4, &pages); if (W > 128) { oListW(E, m, pg, pages); return; } pgDots(pages, pg, 62);
  for (int r = 0; r < 4 && pg * 4 + r < m; r++) { Ev& e = E[pg * 4 + r]; int y = 2 + r * 15; RGB c = evCol(e.k); rect(2, y + 1, 3, 10, c); int yy, mm, dd, wd; dateOf(e.dn, yy, mm, dd, wd);
    if (one()) { text3L(e.n, 40, 8, y + 1, WHT); String s = String(e.days); text3(s, 62 - tw3(s), y + 1, c); text3(pad2(dd) + "." + pad2(mm), 8, y + 8, RGB{100,100,108}); continue; }
    String d = e.days == 0 ? String(T("DZIŚ","TODAY")) : String(e.days) + T(" DNI","D"); text(d, W - tw(d, 1) - 3, y + 2, 1, c);
    String nm = e.n + (e.age && cfg.panels > 2 ? " (" + String(e.age) + ")" : ""); int room = W - tw(d, 1) - 18; if (tw(nm, 1) <= room) text(nm, 9, y + 2, 1, WHT); else text3L(nm, room, 9, y + 3, WHT); } }
static void oFiltered(char k, const char* head, const char* pl, const char* e_) { Ev E[12]; int n = evAll(E, 12); for (int i = 0; i < n; i++) if (E[i].k == k) { evBig(E[i], head); return; } noEv(pl, e_); }
static void oBday() { oFiltered('b', T("URODZINY","BIRTHDAY"), "BRAK URODZIN","NO BIRTHDAYS"); }
static void oTrip() { oFiltered('t', T("WYJAZD","TRIP"), "BRAK WYJAZDÓW","NO TRIPS"); }
static void oToday() { Ev E[6]; int n = evAll(E, 6); if (!n) { noEv("BRAK WYDARZEŃ","NO EVENTS"); return; }
  if (E[0].days) { evBig(E[0], T("DZIŚ BEZ OKAZJI · NAJBLIŻEJ","NOTHING TODAY · NEXT")); return; } Ev& e = E[0];
  RGB C[5] = {RED, YEL, GRN, CY, RGB{255,120,180}}; for (int i = 0; i < cfg.panels * 10; i++) px((i * 37 + (t / 90) * (i % 3 + 1)) % W, (i * 23 + t / 60) % H, C[i % 5]);
  String s1 = e.k == 'b' ? T("WSZYSTKIEGO NAJ","HAPPY BIRTHDAY") : e.k == 'a' ? T("ROCZNICA","ANNIVERSARY") : T("DZIŚ","TODAY"); textC(s1, W / 2, 6, fitK(s1, 2, W - 6), evCol(e.k));
  String l = e.n + (e.age ? " · " + String(e.age) : ""); textC(l, W / 2, 30, fitK(l, 2, W - 6), WHT); }
static void oWork() { int nowM = now.tm_hour * 60 + now.tm_min, st = cfg.workS * 60, en_ = cfg.workE * 60; bool wk = now.tm_wday % 6 != 0;
  if (!wk || nowM < st || nowM >= en_) { textC(T("PO PRACY","AFTER WORK"), W / 2, 16, one() ? 1 : 2, GRN); text3C(String(T("PRACA ","WORK ")) + cfg.workS + ":00-" + cfg.workE + ":00", W / 2, 44, GRY); return; }
  if (W > 128) { oWorkW(nowM, st, en_); return; }
  int left = en_ - nowM; float f = (float)(nowM - st) / max(1, en_ - st); textC(T("DO KOŃCA PRACY","END OF WORK"), W / 2, 3, 1, GRY); textC(String(left / 60) + ":" + pad2(left % 60), W / 2, 15, one() ? 2 : 3, AMB);
  rect(4, 46, W - 8, 6, DIM); rect(4, 46, lroundf((W - 8) * f), 6, GRN); text3(String(cfg.workS) + ":00", 4, 56, GRY); String e = String(cfg.workE) + ":00"; text3(e, W - 4 - tw3(e), 56, GRY); }
static long easterDn(int y) { int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451;
  return dayNum(y, (h + l - 7 * m + 114) / 31, (h + l - 7 * m + 114) % 31 + 1); }
static void egg(int cx, int cy, int r) { for (int y = -r; y <= r; y++) { int w = lroundf(sqrtf(1 - (float)(y * y) / (r * r)) * r * (y < 0 ? 0.72f : 0.85f)); rect(cx - w, cy + y, 2 * w + 1, 1, abs(y - 2) < 2 ? RGB{255,120,180} : abs(y + 5) < 2 ? CY : RGB{250,230,140}); } }

// ---------- data ----------
struct Hol { long dn; const char* pl; const char* en; };
static int hols(int y, Hol* H_) { long E = easterDn(y); int n = 0; auto add = [&](long dn, const char* p, const char* e) { H_[n++] = {dn, p, e}; };
  add(dayNum(y, 1, 1), "NOWY ROK", "NEW YEAR"); add(dayNum(y, 1, 6), "TRZECH KRÓLI", "EPIPHANY"); add(E, "WIELKANOC", "EASTER"); add(E + 1, "PONIEDZ. WIELK.", "EASTER MON");
  add(dayNum(y, 5, 1), "ŚWIĘTO PRACY", "LABOUR DAY"); add(dayNum(y, 5, 3), "3 MAJA", "CONSTITUTION"); add(E + 49, "ZIELONE ŚWIĄTKI", "PENTECOST"); add(E + 60, "BOŻE CIAŁO", "CORPUS CHRISTI");
  add(dayNum(y, 8, 15), "WNIEBOWZIĘCIE", "ASSUMPTION"); add(dayNum(y, 11, 1), "WSZYSTKICH ŚW.", "ALL SAINTS"); add(dayNum(y, 11, 11), "NIEPODLEGŁOŚĆ", "INDEPENDENCE");
  add(dayNum(y, 12, 24), "WIGILIA", "XMAS EVE"); add(dayNum(y, 12, 25), "BOŻE NARODZENIE", "CHRISTMAS"); add(dayNum(y, 12, 26), "DRUGI DZIEŃ ŚWIĄT", "BOXING DAY"); return n; }
bool dayOff(time_t t0) { struct tm q; localtime_r(&t0, &q); if (q.tm_wday == 0 || q.tm_wday == 6) return true; Hol A[30]; int n = hols(q.tm_year + 1900, A); long d = dayNum(q.tm_year + 1900, q.tm_mon + 1, q.tm_mday); for (int i = 0; i < n; i++) if (A[i].dn == d) return true; return false; }
static void flagPL(int x, int y) { rect(x, y, 30, 10, WHT); rect(x, y + 10, 30, 10, RGB{220,20,60}); rect(x - 2, y - 2, 2, 32, GRY); }
static void dHol() { Hol A[30]; int n = hols(now.tm_year + 1900, A); n += hols(now.tm_year + 1901, A + n); long td = today(); int i = 0; while (i < n && A[i].dn < td) i++; if (i >= n) return; Hol& h = A[i];
  int days = h.dn - td, y, m, d, wd; dateOf(h.dn, y, m, d, wd); String nm = T(h.pl, h.en), ds = pad2(d) + "." + pad2(m), head = days == 0 ? String(T("DZIŚ","TODAY")) : inDays(days);
  if (one()) { text3C(T("ŚWIĘTO","HOLIDAY"), 32, 3, GRY); if (tw(nm, 1) <= 62) textC(nm, 32, 14, 1, AMB); else text3C(nm, 32, 16, AMB); textC(String(days), 32, 28, 2, WHT); text3C(ds, 32, 52, GRY); return; }
  if (W > 128) { static int hk; hk = m == 12 && d >= 24 ? 1 : h.dn == easterDn(y) || h.dn == easterDn(y) + 1 ? 2 : (m == 5 && (d == 1 || d == 3)) || (m == 11 && d == 11) ? 3 : 0; infoW(T("NAJBLIŻSZE ŚWIĘTO","NEXT HOLIDAY"), GRY, [](int x, int y) { if (hk == 1) tree(x, 54, 42); else if (hk == 2) egg(x, y, 14); else if (hk == 3) flagPL(18, 22); else starI(x, y, 14); }, nm, AMB, head, WHT, ds + " · " + DN(wd), GRY); return; }
  if (m == 12 && d >= 24) tree(32, 54, 42); else if (h.dn == easterDn(y) || h.dn == easterDn(y) + 1) egg(32, 32, 14); else if ((m == 5 && (d == 1 || d == 3)) || (m == 11 && d == 11)) flagPL(18, 22); else starI(32, 30, 14);
  int c = RF(), w = rwF(); textC(T("NAJBLIŻSZE ŚWIĘTO","NEXT HOLIDAY"), c, 3, 1, GRY); textC(nm, c, 18, fitK(nm, 2, w), AMB); textC(head, c, 40, 1, WHT); textC(ds + " · " + DS(wd), c, 52, 1, GRY); }
static void dBig() { if (W > 128) { dBigW(); return; } int k = 1; String dd = pad2(now.tm_mday), mm = pad2(now.tm_mon + 1); for (int q = 8; q >= 1; q--) if (tw(dd, q) * 2 + 4 * q <= W - 6 && 7 * q <= 44) { k = q; break; }
  int y = (H - 7 * k - 11) / 2, cx = W / 2; text(dd, cx - 2 * k - tw(dd, k), y, k, WHT); rect(cx - k, y + 5 * k, 2 * k, 2 * k, WHT); text(mm, cx + 2 * k, y, k, WHT);
  textC(DN(now.tm_wday) + " " + String(now.tm_year + 1900), W / 2, y + 7 * k + 5, 1, now.tm_wday % 6 == 0 ? RGB{255,90,90} : GRY); }
static float moonAge() { const double syn = 29.530588853, ref = 947182440.0; double a = fmod((time(nullptr) - ref) / 86400.0, syn); if (a < 0) a += syn; return a; }
static void drawMoon(int cx, int cy, int r) { float p = moonAge() / 29.530588853f; for (int y = -r; y <= r; y++) { float w = sqrtf(r * r - y * y); for (int x = -(int)w; x <= (int)w; x++) { float tx = w * cosf(2 * PI * p);
      bool lit = p < 0.5f ? (x >= tx) : (x <= -tx); px(cx + x, cy + y, lit ? RGB{235,232,210} : RGB{40,40,48}); } } }
static void dMoon() { if (W > 128) { dMoonW(); return; } float a = moonAge(); int pct = lroundf((1 - cosf(2 * PI * a / 29.530588853f)) / 2 * 100);
  const char* nm = a < 1.8f ? T("NÓW","NEW MOON") : a < 7.4f ? T("PRZYBYWA","WAXING") : a < 9.2f ? T("PIERWSZA KWADRA","FIRST QTR") : a < 14.8f ? T("PRZYBYWA","WAXING") : a < 16.6f ? T("PEŁNIA","FULL MOON") : a < 22.1f ? T("UBYWA","WANING") : a < 23.9f ? T("OSTATNIA KWADRA","LAST QTR") : T("UBYWA","WANING");
  int toFull = lroundf(fmodf(fmodf(14.77f - a, 29.53f) + 29.53f, 29.53f));
  if (one()) { drawMoon(32, 22, 16); textC(String(pct) + "%", 32, 42, 1, WHT); text3C(nm, 32, 54, GRY); return; }
  if (W > 128) { glow(0, W, RGB{90,100,180}); drawMoon(30, 31, 27); int x0 = 68, w = W - x0 - 4; text(T("FAZA KSIĘŻYCA","MOON PHASE"), x0, 4, 1, GRY); String s = nm; int k = fitK(s, 2, w); text(s, x0, k == 2 ? 15 : 18, k, WHT); text(String(pct) + "%", x0, 34, 2, AMB); String z = String(T("PEŁNIA ZA ","FULL IN ")) + toFull + T(" DNI"," D"); text3(z, W - 5 - tw3(z), 43, GRY); rect(x0, 55, w, 4, RGB{34,34,40}); rect(x0, 55, w * pct / 100, 4, AMB); return; }
  drawMoon(32, 32, 22); int c = RF(), w = rwF(); textC(nm, c, 6, fitK(nm, 2, w), WHT); textC(String(pct) + "%", c, 28, 2, AMB); textC(String(T("PEŁNIA ZA ","FULL IN ")) + toFull + T(" DNI"," D"), c, 50, 1, GRY); }
// ---------- sieć ----------
static int8_t rssiH[48]; static int rssiN = 0; static uint32_t rssiAt = 0;
static void rssiSample() { if (millis() - rssiAt < 30000 && rssiN) return; rssiAt = millis(); int r = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : -100;
  if (rssiN < 48) rssiH[rssiN++] = r; else { memmove(rssiH, rssiH + 1, 47); rssiH[47] = r; } }
static RGB rssiCol(int r) { return r > -67 ? GRN : r > -75 ? YEL : RED; }
static void sIp() { String ip = WiFi.localIP().toString(), host = cfg.host + ".LOCAL"; host.toUpperCase();
  if (one()) { text3C("IP", 32, 6, GRY); text3C(ip, 32, 20, AMB); text3CW(host, 62, 32, 36, WHT); return; }
  if (W > 128) { infoW(T("ADRES PANELU","PANEL ADDRESS"), GRY, icWifi, ip, AMB, host, WHT, T("OTWÓRZ W PRZEGLĄDARCE","OPEN IN A BROWSER"), GRY); return; }
  icWifi(32, 30); int c = RF(), w = rwF(); text3C(T("ADRES PANELU","PANEL ADDRESS"), c, 6, GRY); textC(ip, c, 18, fitK(ip, 2, w), AMB); textC(host, c, 40, fitK(host, 1, w), WHT); }
static void sQr() { String u = "http://" + WiFi.localIP().toString(); qrDraw(u, 7, 7, 2); if (one()) return; int c = RF(), w = rwF(); String host = cfg.host + ".LOCAL"; host.toUpperCase();
  textC(host, c, 10, fitK(host, cfg.panels == 3 ? 2 : 1, w), AMB); text3C(T("ZESKANUJ TELEFONEM","SCAN WITH PHONE"), c, 32, GRY); textC(WiFi.localIP().toString(), c, 48, 1, AMB); }
static void sSig() { rssiSample(); int last = rssiN ? rssiH[rssiN - 1] : WiFi.RSSI(); String s = String(last) + " dBm";
  if (!one()) text(T("SYGNAŁ","SIGNAL"), 2, 2, 1, GRY); text(s, one() ? 32 - tw(s, 1) / 2 : W - tw(s, 1) - 2, one() ? 4 : 2, 1, rssiCol(last));
  if (rssiN < 2) { text3C(T("ZBIERAM POMIARY CO 30 S","SAMPLING EVERY 30 S"), W / 2, 34, SOFT); return; } int x0 = 2, x1 = W - 3, y0 = 16, y1 = 56;
  for (int i = 0; i < rssiN - 1; i++) { auto Y = [&](int r) { return y1 - (y1 - y0) * (constrain(r, -90, -30) + 90) / 60.0f; }; line(x0 + (x1 - x0) * i / (float)(rssiN - 1), Y(rssiH[i]), x0 + (x1 - x0) * (i + 1) / (float)(rssiN - 1), Y(rssiH[i + 1]), rssiCol(rssiH[i + 1])); }
  text3(String(rssiN / 2) + T(" MIN"," MIN"), 2, 59, RGB{90,90,96}); text3(T("TERAZ","NOW"), W - 22, 59, RGB{90,90,96}); }
static void sNet() { String ssid = WiFi.SSID(); ssid.toUpperCase(); String L[5][2] = {{"SSID", ssid}, {T("KANAŁ","CH"), String(WiFi.channel())}, {"MAC", WiFi.macAddress()}, {"GW", WiFi.gatewayIP().toString()}, {"DNS", WiFi.dnsIP().toString()}};
  int rows = one() ? 5 : 5; for (int i = 0; i < rows; i++) { int y = 3 + i * 12; text3(L[i][0], 3, y, GRY); if (one()) text3L(L[i][1], 40, 22, y, WHT); else text(L[i][1], 36, y - 1, 1, WHT); } }
static void sUp() { uint32_t u = millis() / 1000; String d = String(u / 86400) + "D", h = String(u / 3600 % 24) + "H " + pad2(u / 60 % 60) + "M";
  info(T("CZAS PRACY","UPTIME"), GRY, icClock, d + " " + h, WHT, String(T("OD STARTU ","SINCE BOOT")), GRY, String(T("RESET: ","RESET: ")) + String((int)esp_reset_reason()), GRY); }
static void sChip() { float tc = temperatureRead(); RGB c = tc > 70 ? RED : tc > 55 ? AMB : GRN;
  info("ESP32-S3", GRY, icChip, String((int)lroundf(tc)) + "\xC2\xB0" + "C", c, String(T("PAMIĘĆ ","HEAP ")) + (ESP.getFreeHeap() / 1024) + " KB", WHT, "PSRAM " + String(ESP.getFreePsram() / 1024) + " KB", GRY); }
static void sVer2();
static void sVer() { String v = FW_VERSION; if (one()) { textC(T("WERSJA","VERSION"), 32, 4, 1, GRY); text3C(v.substring(0, 9), 32, 18, WHT); text3C(v.substring(9), 32, 26, WHT); textC("DESKDOTS", 32, 42, 1, AMB); return; }
  sVer2(); }
static void sVer2() { String v = FW_VERSION; if (!one()) { icChip(32, 32); int c = RF(); if (W > 128) { text3C(T("WERSJA","VERSION"), c, 14, GRY); textC(v, c, 27, 1, WHT); text3C("DESKDOTS BY MOWMIMEJT", c, 45, AMB); } else { text3C(T("WERSJA","VERSION"), c, 9, GRY); textC(v.substring(0, 9), c, 20, 1, WHT); textC(v.substring(9), c, 31, 1, WHT); text3C("DESKDOTS", c, 49, AMB); } return; }   // cały numer tą samą czcionką
  info(T("WERSJA","VERSION"), GRY, icChip, v.substring(0, 9), WHT, v.substring(9), WHT, "DESKDOTS BY MOWMIMEJT", AMB); }
static void sLost() { sLink(2); }
