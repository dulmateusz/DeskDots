// ======================= imieniny, dni wolne, rowery, komunikaty, dwa przystanki, UniFi łącze i kamery, social z HA =======================
static void dNames() { if (!ext.names.length()) { noMkt("IMIENINY","NAME DAYS"); return; } String n = ext.names; n.replace(", ", " · ");
  if (one()) { text3C(T("IMIENINY","NAME DAY"), 32, 3, GRY); String s = ext.names + ","; int y = 14, k = 0; while (s.length() && k < 5) { int p = s.indexOf(','); String w = s.substring(0, p); w.trim(); s = s.substring(p + 1); if (w.length()) { textC(w.substring(0, 10), 32, y, 1, k ? WHT : AMB); y += 10; k++; } } return; }
  giftI(32, 34, 2); int c = RF(), w = rwF(); text3C(String(T("IMIENINY · ","NAME DAY · ")) + pad2(now.tm_mday) + "." + pad2(now.tm_mon + 1), c, 3, GRY);
  String s = ext.names + ","; int y = 14, k = 0; String line; while (s.length() && y < 60) { int p = s.indexOf(','); String nm = s.substring(0, p); nm.trim(); s = s.substring(p + 1); if (!nm.length()) continue;
    String t2 = line.length() ? line + " " + nm : nm; if (tw(t2, 1) > w && line.length()) { textC(line, c, y, 1, k ? WHT : AMB); y += 11; k++; line = nm; } else line = t2; }
  if (line.length() && y < 60) textC(line, c, y, 1, k ? WHT : AMB); }
static void dFree() { Hol A[30]; int n = hols(now.tm_year + 1900, A); n += hols(now.tm_year + 1901, A + n); long td = today(); int i = 0; while (i < n && A[i].dn < td) i++;
  long lw = -1; int len = 0;   // najbliższy długi weekend: ciąg ≥3 dni wolnych (soboty, niedziele, święta)
  auto off = [&](long dn) { int y, m, d, wd; dateOf(dn, y, m, d, wd); if (wd == 0 || wd == 6) return true; for (int k = 0; k < n; k++) if (A[k].dn == dn && strcmp(A[k].pl, "WIGILIA") != 0) return true; return false; };
  for (long dn = td; dn < td + 200 && lw < 0; dn++) { if (!off(dn)) continue; int l = 0; while (off(dn + l)) l++; if (l >= 3) { lw = dn; len = l; } else dn += l; }
  int leave = X()["leaveDays"] | -1; int y, m, d, wd; String l2; if (lw >= 0) { dateOf(lw, y, m, d, wd); l2 = String(T("DŁUGI WEEKEND ","LONG WEEKEND ")) + pad2(d) + "." + pad2(m) + " · " + len + T(" DNI"," D"); }
  String l1 = i < n ? String(T("ŚWIĘTO: ","HOLIDAY: ")) + T(A[i].pl, A[i].en) + " " + inDays(A[i].dn - td) : String("");
  info(T("DNI WOLNE","DAYS OFF"), GRY, icCal, leave >= 0 ? String(leave) + T(" DNI URLOPU"," LEAVE DAYS") : (lw >= 0 ? inDays(lw - td) : String("--")), GRN, l1, WHT, l2, AMB); }
static void bikeI(int cx, int cy) { icBike(cx, cy); }
static void tBike() { if (!ext.bikeN) { info(T("ROWERY MEVO","MEVO BIKES"), GRY, bikeI, "--", GRY, T("WYBIERZ STACJE W PANELU","PICK STATIONS IN PANEL"), WHT, T("ODJAZDY → MEVO","DEPARTURES → MEVO"), GRY); return; }
  int pages, pg = pageOf(ext.bikeN, one() ? 1 : min(ext.bikeN, (int)cfg.panels), &pages), per = one() ? 1 : min(ext.bikeN, (int)cfg.panels), cw = W / per;
  for (int k = 0; k < per && pg * per + k < ext.bikeN; k++) { auto& b = ext.bike[pg * per + k]; int cx = cw * k + cw / 2; text3C(fit3(b.n, cw - 4), cx, 3, GRY); icBike(cx, 18);
    String v = b.bikes < 0 ? String("--") : String(b.bikes); textC(v, cx, 28, 2, b.bikes > 2 ? GRN : b.bikes > 0 ? AMB : RED); text3C(String(T("W TYM ELEKTR. ","E-BIKES ")) + b.ebikes, cx, 46, CY); text3C(String(T("WOLNE MIEJSCA ","FREE DOCKS ")) + b.docks, cx, 55, GRY);
    if (k) for (int y = 4; y < 60; y += 3) px(cw * k, y, DIM); } pgDots(pages, pg, 62); }
static void tAlert() { if (!ext.alertN) { info(T("UTRUDNIENIA","DISRUPTIONS"), GRY, icShield, T("BRAK","NONE"), GRN, T("KOMUNIKATY ZTM GDAŃSK","ZTM GDAŃSK NOTICES"), WHT, deps.stop, GRY); return; }
  int pages, pg = pageOf(ext.alertN, 1, &pages); String a = ext.alert[pg]; int c = a.indexOf(": "); String st = c > 0 ? a.substring(0, c) : "", msg = c > 0 ? a.substring(c + 2) : a;
  text3C(T("UTRUDNIENIA ZTM","ZTM NOTICES"), W / 2, 2, AMB); text3C(fit3(st, W - 4), W / 2, 12, GRY);
  int y = 22; String w = msg + " ", line; while (w.length() && y < 56) { int p = w.indexOf(' '); String word = w.substring(0, p); w = w.substring(p + 1); String t2 = line.length() ? line + " " + word : word;
    if (tw(t2, 1) > W - 6 && line.length()) { textC(line, W / 2, y, 1, WHT); y += 10; line = word; } else line = t2; } if (line.length() && y < 56) textC(line, W / 2, y, 1, WHT); pgDots(pages, pg, 62); }
static void tTwo() { Deps* S2[2] = {&deps, &deps2}; if (!deps.ok) { depEmpty(0); return; } int cols = one() ? 1 : 2, cw = W / cols; time_t now_ = time(nullptr);
  for (int k = 0; k < (one() ? 1 : 2); k++) { Deps& D = *S2[one() ? (t / 4000) % 2 : k]; int x0 = cw * k; String nm = D.ok ? D.stop : String(T("DRUGI PRZYSTANEK","2ND STOP")); text3C(fit3(nm, cw - 4), x0 + cw / 2, 2, AMB);
    if (!D.ok) { text3C(T("DODAJ W ODJAZDACH","ADD IN DEPARTURES"), x0 + cw / 2, 28, SOFT); continue; } int r = 0;
    for (int i = 0; i < D.n && r < 4; i++) { int m = (D.d[i].at - now_) / 60; if (m < 0) continue; int y = 12 + r * 12; String l = D.d[i].line, mm = String(m) + "'"; text(l, x0 + 3, y, 1, isRail(l) ? RGB{90,180,255} : WHT); text(mm, x0 + cw - 3 - tw(mm, 1), y, 1, m <= 2 ? AMB : GRN);
      int room = cw - tw(mm, 1) - tw(l, 1) - 12; if (room > 12) text3(fit3(D.d[i].dest, room), x0 + tw(l, 1) + 6, y + 1, GRY); r++; }
    if (k) for (int y = 4; y < 60; y += 3) px(x0, y, DIM); } }
static String mbps(float v) { return v >= 100 ? nf(v, 0) : v >= 1 ? nf(v, 1) : nf(v * 1000, 0); }   // Mb/s, a poniżej 1 – kb/s
static const char* mbu(float v) { return v >= 1 ? "MBIT/S" : "KBIT/S"; }
static void uWan() { if (!uni.ok) { uniWait(); return; }
  if (!uwan.ok) { bool cl = !strcmp(X()["uniMode"] | "local", "cloud"); info(T("ŁĄCZE","INTERNET"), GRY, icWifi, "--", GRY, cl ? T("RUCH TYLKO Z KONSOLI W SIECI","TRAFFIC NEEDS LOCAL CONSOLE") : T("BRAK DANYCH Z BRAMY","NO GATEWAY DATA"), WHT, "", GRY); return; }
  float V[2] = {uwan.rx, uwan.tx}; RGB C[2] = {CY, AMB};
  if (one()) { text3C(T("RUCH TERAZ","TRAFFIC NOW"), 32, 3, GRY); for (int i = 0; i < 2; i++) { arrow(9, 16 + i * 23, i == 1, 6, C[i]); textC(mbps(V[i]), 38, 14 + i * 23, 1, WHT); text3C(mbu(V[i]), 38, 24 + i * 23, GRY); } return; }
  int cw = W / (cfg.panels == 3 ? 3 : 2); const char* N[2] = {T("POBIERANIE","DOWNLOAD"), T("WYSYŁANIE","UPLOAD")};
  for (int i = 0; i < 2; i++) { int cx = cw * i + cw / 2; String v = mbps(V[i]); int k = tw(v, 2) <= cw - 6 ? 2 : 1; text3C(N[i], cx, 3, GRY); arrow(cx, 13, i == 1, 6, C[i]); textC(v, cx, 25, k, WHT); text3C(mbu(V[i]), cx, 43, GRY); }
  if (cfg.panels == 3) { text3C(T("BRAMA","GATEWAY"), 160, 3, GRY); textC("CPU " + String((int)uwan.cpu) + "%", 160, 14, 1, WHT); textC("RAM " + String((int)uwan.mem) + "%", 160, 27, 1, WHT); long dd = uwan.upt / 86400; text3C(String(T("DZIAŁA ","UP ")) + (dd ? String(dd) + (dd == 1 ? T(" DZIEŃ"," DAY") : T(" DNI"," DAYS")) : String(uwan.upt / 3600) + " H"), 160, 43, GRN); }
  text3C(T("RUCH W TEJ CHWILI","TRAFFIC RIGHT NOW"), cw, 54, SOFT); }
static void camI(int cx, int cy) { rect(cx - 10, cy - 6, 16, 12, WHT); for (int j = 0; j < 8; j++) rect(cx + 6, cy - j / 2, 1, j + 1, WHT); disc(cx - 2, cy, 3, BLK); }
static void uCams() { if (!uni.ok) { uniWait(); return; } if (!uwan.cam) { info(T("KAMERY","CAMERAS"), GRY, camI, "--", GRY, T("BRAK KAMER PROTECT","NO PROTECT CAMERAS"), WHT, T("SPRAWDŹ W PANELU: UNIFI","CHECK IN PANEL: UNIFI"), GRY); return; }
  bool all = uwan.camOn == uwan.cam; String off; for (int i = 0; i < min(uwan.cam, 6); i++) if (!uwan.camUp[i]) { off = uwan.camName[i]; break; }
  info(T("KAMERY PROTECT","PROTECT CAMERAS"), GRY, camI, String(uwan.camOn) + "/" + String(uwan.cam), all ? GRN : RED, all ? String(T("WSZYSTKIE POŁĄCZONE","ALL CONNECTED")) : String(T("ROZŁĄCZONA: ","OFFLINE: ")) + off, all ? WHT : RED, "UNIFI PROTECT", GRY); }
static void socHa(int i, const char* nm, RGB c, const char* what) { HaE& e = home.soc[i]; if (!e.id.length()) { info(nm, c, nullptr, "--", GRY, T("CZUJNIK Z HOME ASSISTANT","SENSOR FROM HOME ASSISTANT"), WHT, T("MEDIA → INNE SERWISY","MEDIA → OTHER SERVICES"), GRY); return; }
  static float day0[4] = {NAN, NAN, NAN, NAN}; static int dayOf[4] = {-1, -1, -1, -1}; float v = e.st.toFloat(); if (dayOf[i] != now.tm_yday && v > 0) { dayOf[i] = now.tm_yday; day0[i] = v; }
  float dv = isnan(day0[i]) ? 0 : v - day0[i]; String big = v >= 100000 ? nf(v / 1000, 1) + "K" : nf(v, 0);
  info(nm, c, icChart, big, WHT, what, GRY, dv != 0 ? (dv > 0 ? "+" : "") + nf(dv, 0) + T(" DZIŚ"," TODAY") : String(""), dv >= 0 ? GRN : RED); }
static void mTt() { socHa(0, "TIKTOK", RGB{255,40,90}, T("OBSERWUJĄCYCH","FOLLOWERS")); }
static void mIg() { socHa(1, "INSTAGRAM", RGB{225,70,160}, T("OBSERWUJĄCYCH","FOLLOWERS")); }
static void mX() { socHa(2, "X", WHT, T("OBSERWUJĄCYCH","FOLLOWERS")); }
static void mLi() { socHa(3, "LINKEDIN", RGB{40,120,200}, T("KONTAKTÓW","CONNECTIONS")); }
static void nUpd2() { if (String(X()["updUrl"] | "") == "off") { nUpd(); return; }
  info(T("AKTUALIZACJA","UPDATE"), GRY, icShield, ext.updNew ? T("JEST NOWA","NEW VERSION") : T("AKTUALNA","UP TO DATE"), ext.updNew ? AMB : GRN, ext.updNew ? ext.updVer : String(FW_VERSION), WHT,
    ext.updErr.length() ? String(T("BŁĄD ","ERROR ")) + ext.updErr : String(T("SPRAWDZANE CO DOBĘ","CHECKED DAILY")), GRY); }
static void uniW(const char* k, int x, int y) {   // kafelki dashboardu z UniFi
  if (!uni.ok) { text3C("UNIFI –", x + 32, y + 13, GRY); return; }
  if (!strcmp(k, "clients")) { text3C(T("URZĄDZENIA","DEVICES"), x + 32, y + 3, GRY); textC(String(uni.clients), x + 32, y + 11, 2, WHT); text3C("WIFI " + String(uni.wifi) + " · LAN " + String(uni.wired), x + 32, y + 26, GRY); return; }
  if (!strcmp(k, "aps")) { int on = 0, cl = 0; for (int i = 0; i < uni.apN; i++) { on += uni.ap[i].on; cl += uni.ap[i].cl; } text3C(T("PUNKTY WIFI","ACCESS POINTS"), x + 32, y + 3, GRY);
    textC(String(on) + "/" + String(uni.apN), x + 32, y + 11, 2, on == uni.apN ? GRN : RED); text3C(String(cl) + T(" KLIENTÓW"," CLIENTS"), x + 32, y + 26, CY); return; }
  text3C("PROTECT", x + 32, y + 3, GRY); textC(String(uwan.camOn) + "/" + String(uwan.cam), x + 32, y + 11, 2, uwan.camOn == uwan.cam ? GRN : RED); text3C(T("KAMERY","CAMERAS"), x + 32, y + 26, SOFT); }
