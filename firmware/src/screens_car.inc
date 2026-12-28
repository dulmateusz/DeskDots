// ======================= Motoryzacja – terminy i przebieg z panelu (Ustawienia ekranów → Auto), pogoda z Open-Meteo =======================
static String carN() { String n = X()["carName"] | "AUTO"; n.toUpperCase(); return n; }
static long xDay(const char* k) { return isoDay(X()[k] | ""); }
static String dmy(long dn) { int y, m, d, wd; dateOf(dn, y, m, d, wd); return pad2(d) + "." + pad2(m) + "." + String(y); }
static String daysTxt(long n) { if (n == 0) return T("DZIŚ","TODAY"); if (n == 1) return T("JUTRO","TOMORROW"); if (n < 0) return String(-n) + T(" DNI PO"," DAYS LATE"); return String(n) + (en() ? " DAYS" : " DNI"); }
static RGB daysCol(long n) { return n < 0 ? RED : n <= 14 ? AMB : GRN; }
static void icDoc(int cx, int cy) { rect(cx - 8, cy - 10, 16, 20, WHT); for (int i = 0; i < 4; i++) rect(cx - 5, cy - 6 + i * 4, 10, 1, GRY); }
static void icTire(int cx, int cy) { disc(cx, cy, 10, RGB{50,50,56}); disc(cx, cy, 5, GRY); disc(cx, cy, 2, BLK); for (int a = 0; a < 12; a++) { float q = a * PI / 6; px(cx + lroundf(cosf(q) * 9), cy + lroundf(sinf(q) * 9), GRY); } }
static void icWash(int cx, int cy) { icCar(cx, cy + 3); for (int i = 0; i < 5; i++) { int x = cx - 10 + i * 5, y = cy - 12 + (int)(t / 90 + i * 3) % 8; px(x, y, CY); px(x, y + 1, CY); } }
static void carNoSet(const char* title) { eF = true; info(title, GRY, icCar, "--", GRY, T("UZUPEŁNIJ W PANELU","FILL IN THE PANEL"), WHT, T("EKRANY → AUTO","SCREENS → CAR"), GRY); }
static void aDue(const char* title, const char* key, IconFn ic, const String& l2, long span) { long d = xDay(key); if (d < 0) { carNoSet(title); return; } long n = d - today();
  info(title, GRY, ic, daysTxt(n), daysCol(n), String(T("DO ","UNTIL ")) + dmy(d), WHT, l2, GRY, constrain(1.0f - (float)n / span, 0.0f, 1.0f)); }
static void aIns() { aDue(T("UBEZPIECZENIE OC/AC","INSURANCE"), "dIns", icShield, carN(), 365); }
static void aInsp() { aDue(T("PRZEGLĄD TECHNICZNY","INSPECTION"), "dInsp", icDoc, carN(), 365); }
static long xl(const char* key) { JsonVariant v = X()[key]; if (v.is<long>()) return v.as<long>(); String s = v | ""; s.replace(" ", ""); return s.toInt(); }
static void aOil() { long at = xl("oilKm"), now_ = xl("kmNow"); long d = xDay("dOil"); if (!at && d < 0) { carNoSet(T("WYMIANA OLEJU","OIL CHANGE")); return; }
  long left = at ? at - now_ : 0, dd = d >= 0 ? d - today() : 9999; String big = at ? nf(left, 0) + " KM" : daysTxt(dd);
  RGB c = (at && left < 500) || dd < 14 ? AMB : GRN; if ((at && left < 0) || dd < 0) c = RED;
  info(T("WYMIANA OLEJU","OIL CHANGE"), GRY, icDrop, big, c, d >= 0 ? String(T("LUB DO ","OR BY ")) + dmy(d) : String(T("PRZY ","AT ")) + nf(at, 0) + " KM", WHT, String(X()["oilType"] | ""), GRY, at ? constrain(1.0f - left / 15000.0f, 0.0f, 1.0f) : -1); }
static void aKm() { long k = xl("kmNow"), k0 = xl("km0"); if (!k) { carNoSet(T("PRZEBIEG","MILEAGE")); return; } int doy = now.tm_yday + 1;
  info(T("PRZEBIEG","MILEAGE"), GRY, icCar, nf(k, 0) + " KM", WHT, k0 ? String(T("W TYM ROKU ","THIS YEAR ")) + nf(k - k0, 0) + " KM" : carN(), GRY, k0 ? String(T("ŚR. ","AVG ")) + ((k - k0) / doy) + T(" KM / DZIEŃ"," KM / DAY") : String(""), GRY); }
static void aSrv() {   // najbliższy termin: przegląd, OC, olej
  long best = 99999; const char* what = ""; long d;
  if ((d = xDay("dInsp")) >= 0 && d - today() < best) { best = d - today(); what = T("PRZEGLĄD","INSPECTION"); }
  if ((d = xDay("dIns")) >= 0 && d - today() < best) { best = d - today(); what = T("UBEZPIECZENIE","INSURANCE"); }
  if ((d = xDay("dOil")) >= 0 && d - today() < best) { best = d - today(); what = T("WYMIANA OLEJU","OIL CHANGE"); }
  if (best == 99999) { carNoSet(T("SERWIS AUTA","CAR SERVICE")); return; }
  info(String(T("SERWIS · ","SERVICE · ")) + carN(), GRY, icCar, daysTxt(best), daysCol(best), what, WHT, String(T("NAJBLIŻSZY TERMIN","NEXT DATE")), GRY); }
static void aSwap() { String ty = X()["tires"] | "w"; bool win = ty == "w", all = ty == "a"; long d = xDay("dTires"); float avg = 0; int n = 0;
  if (wx.ok) for (int i = 0; i < 7; i++) { avg += (wx.dmax[i] + wx.dmin[i]) / 2; n++; } if (n) avg /= n;
  String hint = all ? String(T("WIELOSEZONOWE · BEZ ZMIANY","ALL-SEASON")) : !n ? String("") : win && avg > 7 ? String(T("CIEPŁO – CZAS NA LETNIE","WARM – TIME FOR SUMMER")) : !win && avg < 7 ? String(T("PONIŻEJ 7°C – ZAŁÓŻ ZIMOWE","BELOW 7°C – FIT WINTER")) : String(T("OPONY PASUJĄ DO POGODY","TYRES SUIT THE WEATHER"));
  bool warn = (win && avg > 7) || (!win && !all && avg < 7);
  info(T("OPONY","TYRES"), GRY, win ? icSnow : icTire, all ? T("CAŁOROCZNE","ALL-SEASON") : win ? T("ZIMOWE","WINTER") : T("LETNIE","SUMMER"), win ? RGB{200,230,255} : AMB,
    d >= 0 ? String(T("ZAŁOŻONE ","FITTED ")) + dmy(d).substring(0, 5) : String(""), WHT, hint, warn ? AMB : GRY); }
static void aWash() { if (!wx.ok) { noData(); return; } int dry = 0; for (int i = 0; i < 7 && wx.dpp[i] < 35 && wx.dsnow[i] < 0.1f; i++) dry++;
  long last = xDay("dWash"); String l2 = last >= 0 ? String(T("OSTATNIO ","LAST ")) + (today() - last) + T(" DNI TEMU"," DAYS AGO") : String(T("MIN ","MIN ")) + deg(wx.dmin[0]);
  bool good = dry >= 2 && wx.dmin[0] > -5;
  info(T("MYJNIA","CAR WASH"), GRY, icWash, good ? T("DOBRY DZIEŃ","GOOD DAY") : T("NIE WARTO","NOT TODAY"), good ? GRN : AMB,
    dry >= 7 ? String(T("TYDZIEŃ BEZ OPADÓW","DRY ALL WEEK")) : dry ? String(dry) + T(" DNI BEZ OPADÓW"," DRY DAYS") : String(T("DZIŚ PADA","RAIN TODAY")), WHT, l2, GRY); }
static void aFrost() { if (!wx.ok) { noData(); return; } bool morning = now.tm_hour < 10; float tm = morning ? wx.t : wx.dmin[1]; bool ice = tm <= 0 || (tm <= 2 && wx.hum > 85);
  info(T("SZYBY","WINDSCREEN"), GRY, icSnow, ice ? T("SZRON","FROST") : T("CZYSTE","CLEAR"), ice ? RGB{200,230,255} : GRN, deg(tm) + "C " + (morning ? T("TERAZ","NOW") : T("RANO","MORNING")), WHT,
    ice ? T("WYJDŹ 5 MIN WCZEŚNIEJ","LEAVE 5 MIN EARLIER") : T("BEZ SKROBANIA","NO SCRAPING"), ice ? AMB : GRY); }
static void aVign() { String v = X()["vign"] | ""; if (!v.length()) { carNoSet(T("WINIETY","VIGNETTES")); return; }   // linie „CH 2027-12-31”
  String L[4]; long D[4]; int n = 0; v += "\n"; while (v.length() && n < 4) { int e = v.indexOf('\n'); String l = v.substring(0, e); v = v.substring(e + 1); l.trim(); int sp = l.lastIndexOf(' '); if (sp < 1) continue;
    L[n] = l.substring(0, sp); L[n].toUpperCase(); D[n] = isoDay(l.substring(sp + 1).c_str()); if (D[n] >= 0) n++; }
  if (!n) { carNoSet(T("WINIETY","VIGNETTES")); return; } int pages, i = pageOf(n, 1, &pages); long left = D[i] - today();
  info(T("WINIETY","VIGNETTES"), GRY, icDoc, L[i], left < 0 ? RED : GRN, left < 0 ? String(T("WYGASŁA ","EXPIRED ")) + dmy(D[i]) : String(T("DO ","UNTIL ")) + dmy(D[i]), left < 14 ? AMB : WHT,
    left < 0 ? String(T("KUP NOWĄ","BUY A NEW ONE")) : String(T("ZOSTAŁO ","LEFT ")) + daysTxt(left), GRY); }
// przypomnienia (grupa „Auto” w Powiadomieniach) – raz dziennie o 9:00
static void ntCar() { static long day = -1; long td = today(); if (now.tm_hour < 9 || day == td) return; day = td;
  long d; static const int AT[] = {30, 14, 7, 1, 0};
  for (int a : AT) { if ((d = xDay("dInsp")) >= 0 && d - td == a) notifyShow(String(T("PRZEGLĄD ","INSPECTION ")) + daysTxt(a), carN(), "auto.service", "AUTO", a <= 1);
    if ((d = xDay("dIns")) >= 0 && d - td == a) notifyShow(String(T("OC/AC KOŃCZY SIĘ ","INSURANCE ENDS ")) + daysTxt(a), carN(), "auto.ins", "AUTO", a <= 1); }
  long at = xl("oilKm"), k = xl("kmNow"); if (at && k && at - k <= 500 && td % 7 == 0) notifyShow(T("WYMIANA OLEJU","OIL CHANGE"), String(T("ZA ","IN ")) + nf(max(0L, at - k), 0) + " KM", "auto.oil", "AUTO", false);
  if (wx.ok) { String ty = X()["tires"] | "w"; float avg = 0; for (int i = 0; i < 7; i++) avg += (wx.dmax[i] + wx.dmin[i]) / 14; if ((ty == "s" && avg < 7) || (ty == "w" && avg > 9)) if (td % 3 == 0)
      notifyShow(T("ZMIEŃ OPONY","CHANGE TYRES"), ty == "s" ? T("TEMP. PONIŻEJ 7°C","BELOW 7°C") : T("CIEPŁO – LETNIE","WARM – SUMMER TYRES"), "auto.tires", "AUTO", false); }
  String v = X()["vign"] | ""; v += "\n"; while (v.length()) { int e = v.indexOf('\n'); String l = v.substring(0, e); v = v.substring(e + 1); l.trim(); int sp = l.lastIndexOf(' '); if (sp < 1) continue;
    long dd = isoDay(l.substring(sp + 1).c_str()); if (dd >= 0 && (dd - td == 7 || dd - td == 1)) notifyShow(String(T("WINIETA ","VIGNETTE ")) + l.substring(0, sp), String(T("KOŃCZY SIĘ ","ENDS ")) + daysTxt(dd - td), "auto.vignette", "AUTO", false); }
}
static void ntFrostCar() { static long day = -1; long td = today(); if (now.tm_hour < 6 || now.tm_hour > 8 || day == td || !wx.ok) return; day = td;
  if (wx.t <= 0 || (wx.t <= 2 && wx.hum > 85)) notifyShow(T("SKROBACZKA!","ICE SCRAPER!"), deg(wx.t) + "C · " + T("WYJDŹ 5 MIN WCZEŚNIEJ","LEAVE 5 MIN EARLIER"), "auto.ice", "AUTO", false); }
