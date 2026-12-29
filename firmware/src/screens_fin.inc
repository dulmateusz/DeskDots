// ======================= port z symulatora 26.001512: pogoda (+5), finanse (+14), samoloty (3) =======================
// (dołączane do screens.cpp po screens_more.inc – korzysta z info(), ikon i funkcji pomocniczych)
static String nf(float v, int dec) {   // 412 300 / 5,75 – spacje tysięcy, przecinek po polsku
  bool neg = v < 0; v = fabsf(v); String s = String(v, dec), ip = s, fp = ""; int d = s.indexOf('.'); if (d >= 0) { ip = s.substring(0, d); fp = s.substring(d + 1); }
  String o; for (int i = 0; i < (int)ip.length(); i++) { if (i && (ip.length() - i) % 3 == 0) o += ' '; o += ip[i]; }
  if (fp.length()) o += (en() ? "." : ",") + fp; return (neg ? "-" : "") + o; }
static String pct(float v, int dec = 1) { return (v >= 0 ? "+" : "") + nf(v, dec) + "%"; }
static int dec4(float v) { return v >= 10000 ? 0 : v >= 100 ? 1 : v >= 1 ? 2 : 4; }
static void chartF(const float* v, int n, int x0, int y0, int x1, int y1, RGB c) { if (n < 2) return; float mn = v[0], mx = v[0]; for (int i = 1; i < n; i++) { mn = min(mn, v[i]); mx = max(mx, v[i]); }
  float r = mx - mn; if (r <= 0) r = 1; for (int i = 0; i < n - 1; i++) line(x0 + (x1 - x0) * i / (float)(n - 1), y1 - (y1 - y0) * (v[i] - mn) / r, x0 + (x1 - x0) * (i + 1) / (float)(n - 1), y1 - (y1 - y0) * (v[i + 1] - mn) / r, c); }
static int pageOf(int n, int per, int* pages = nullptr) { int p = max(1, (n + per - 1) / per); if (pages) *pages = p; return p > 1 ? (int)(t / max(2500, cfg.dur * 1000 / p)) % p : 0; }
static void pgDots(int pages, int cur, int y) { if (pages < 2) return; int x0 = W / 2 - (pages * 4 - 2) / 2; for (int k = 0; k < pages; k++) rect(x0 + k * 4, y, 2, 2, k == cur ? WHT : RGB{60,60,66}); }
static void noMkt(const char* pl, const char* en_) { eF = true; textC(T("CZEKAM NA DANE","WAITING FOR DATA"), W / 2, 22, 1, GRY); text3C(T(pl, en_), W / 2, 36, SOFT); }
static float xf(const char* k) { JsonVariant v = X()[k]; if (v.is<float>() || v.is<int>()) return v.as<float>(); String s = v | ""; s.replace(',', '.'); s.replace(" ", ""); return s.toFloat(); }

// ---------- ikony ----------
static void icSnow(int cx, int cy) { RGB c{200,230,255}; for (int a = 0; a < 3; a++) { float q = a * 1.047f; for (int r = -8; r <= 8; r++) px(cx + lroundf(cosf(q) * r), cy + lroundf(sinf(q) * r), c); } }
static void icCoin(int cx, int cy) { disc(cx, cy, 9, YEL); disc(cx, cy, 6, RGB{200,150,0}); text3("ZŁ", cx - 3, cy - 2, BLK); }
static void icChartG(int cx, int cy, RGB c) { rect(cx - 12, cy + 8, 24, 1, GRY); rect(cx - 12, cy - 9, 1, 17, GRY); const int P[] = {6,4,5,2,3,-2,-4,-7}; for (int i = 1; i < 8; i++) line(cx - 10 + (i - 1) * 3, cy + P[i - 1], cx - 10 + i * 3, cy + P[i], c); }
static void icChart(int cx, int cy) { icChartG(cx, cy, GRN); }
static void icChartR(int cx, int cy) { icChartG(cx, cy, RED); }
static void icChartA(int cx, int cy) { icChartG(cx, cy, AMB); }
static void icJacket(int cx, int cy) { rect(cx - 7, cy - 8, 14, 16, BLU); rect(cx - 11, cy - 8, 4, 10, BLU); rect(cx + 7, cy - 8, 4, 10, BLU); rect(cx - 2, cy - 8, 4, 3, BLK); rect(cx, cy - 5, 1, 13, RGB{60,90,160}); }
static void icShirt(int cx, int cy) { rect(cx - 7, cy - 7, 14, 15, AMB); rect(cx - 11, cy - 7, 4, 5, AMB); rect(cx + 7, cy - 7, 4, 5, AMB); rect(cx - 2, cy - 7, 4, 2, BLK); }
static void icUmb(int cx, int cy) { for (int y = -9; y <= 0; y++) for (int x = -11; x <= 11; x++) if (x * x + y * y * 2.2f <= 121) px(cx + x, cy + y, CY); rect(cx, cy, 1, 9, GRY); rect(cx - 3, cy + 8, 4, 1, GRY); }
static void icTmrw(int cx, int cy) { if (wx.ok) wxIcon(wxKind(wx.dcode[1], true), cx, cy - 2, 2); }
static void icPress(int cx, int cy) { ring(cx, cy, 10, GRY); for (int a = -120; a <= 120; a += 30) { float q = (a - 90) * PI / 180; px(cx + lroundf(cosf(q) * 8), cy + lroundf(sinf(q) * 8), GRY); }
  float d = wx.ok ? constrain(wx.hpress[12] - wx.hpress[0], -4.0f, 4.0f) : 0; float q = (d * 25 - 90) * PI / 180; line(cx, cy, cx + cosf(q) * 7, cy + sinf(q) * 7, AMB, 2); disc(cx, cy, 1, WHT); }
static void plane(int cx, int cy, float trk, int s, RGB c) {   // samolot obrócony zgodnie z kursem (0 = północ)
  float q = trk * PI / 180, dx = sinf(q), dy = -cosf(q), nx = -dy, ny = dx;
  line(cx - dx * 5 * s, cy - dy * 5 * s, cx + dx * 5 * s, cy + dy * 5 * s, c, s > 1 ? 2 : 1);
  line(cx + dx * s - nx * 5 * s, cy + dy * s - ny * 5 * s, cx + dx * s + nx * 5 * s, cy + dy * s + ny * 5 * s, c, s > 1 ? 2 : 1);
  line(cx - dx * 4 * s - nx * 2 * s, cy - dy * 4 * s - ny * 2 * s, cx - dx * 4 * s + nx * 2 * s, cy - dy * 4 * s + ny * 2 * s, c); }
static void icPlane(int cx, int cy) { plane(cx, cy, planes.ok && planes.n ? planes.p[0].trk : 45, 2, WHT); }

// ---------- pogoda ----------
static const char* wxWord(int c) {
  if (c == 0) return T("BEZCHMURNIE","CLEAR"); if (c <= 2) return T("MAŁE ZACHMURZENIE","PARTLY CLOUDY"); if (c == 3) return T("POCHMURNO","OVERCAST");
  if (c == 45 || c == 48) return T("MGŁA","FOG"); if (c >= 51 && c <= 57) return T("MŻAWKA","DRIZZLE"); if (c == 66 || c == 67) return T("MARZNĄCY DESZCZ","FREEZING RAIN");
  if (c >= 61 && c <= 65) return T("DESZCZ","RAIN"); if ((c >= 71 && c <= 77) || c == 85 || c == 86) return T("ŚNIEG","SNOW"); if (c >= 80 && c <= 82) return T("PRZELOTNY DESZCZ","SHOWERS");
  if (c >= 95) return T("BURZA","THUNDERSTORM"); return ""; }
static void wWeek() { if (!wx.ok) { noData(); return; } int n = one() ? 3 : cfg.panels == 2 ? 5 : 7, cw = W / n;
  for (int i = 0; i < n; i++) { int cx = i * cw + cw / 2; text3C(i ? DS((now.tm_wday + i) % 7) : String(T("DZIŚ","TODAY")), cx, 2, i ? GRY : AMB); wxIcon(wxKind(wx.dcode[i], true), cx, 20, 1);
    text3C(deg(wx.dmax[i]), cx, 42, WHT); text3C(deg(wx.dmin[i]), cx, 51, BLU); if (wx.dpp[i] >= 50 && !one()) text3C(String(wx.dpp[i]) + "%", cx, 58, CY); } }
static void wTmrw() { if (!wx.ok) { noData(); return; } String big = deg(wx.dmax[1]) + " / " + deg(wx.dmin[1]);
  String l1 = String(wxWord(wx.dcode[1])); if (wx.dpp[1] >= 30) l1 += " " + String(wx.dpp[1]) + "%";
  info(T("JUTRO","TOMORROW"), GRY, icTmrw, big, WHT, l1, CY, String(T("WIATR ","WIND ")) + (int)lroundf(wx.dwind[1]) + " KM/H", GRY); }
static void wDress() { if (!wx.ok) { noData(); return; } float f = wx.feel; int rain = 0; for (int i = 0; i < 12; i++) rain = max(rain, wx.rain[i]);
  const char *a, *b; IconFn ic = icJacket;
  if (f <= -5) { a = T("KURTKA ZIMOWA","WINTER COAT"); b = T("CZAPKA I RĘKAWICZKI","HAT AND GLOVES"); }
  else if (f <= 5) { a = T("CIEPŁA KURTKA","WARM JACKET"); b = T("CZAPKA I SZALIK","HAT AND SCARF"); }
  else if (f <= 12) { a = T("KURTKA PRZEJŚCIOWA","LIGHT JACKET"); b = T("BLUZA POD SPÓD","HOODIE UNDERNEATH"); }
  else if (f <= 18) { a = T("BLUZA LUB SWETER","HOODIE OR SWEATER"); b = T("DŁUGIE SPODNIE","LONG TROUSERS"); ic = icShirt; }
  else if (f <= 24) { a = T("T-SHIRT","T-SHIRT"); b = T("LEKKA BLUZA NA WIECZÓR","LIGHT TOP FOR EVENING"); ic = icShirt; }
  else { a = T("KRÓTKI RĘKAW","SHORT SLEEVES"); b = T("CZAPKA OD SŁOŃCA I WODA","SUN HAT AND WATER"); ic = icShirt; }
  if (rain >= 50) { b = T("WEŹ PARASOL","TAKE AN UMBRELLA"); if (f > 5) ic = icUmb; }
  info(T("JAK SIĘ UBRAĆ","WHAT TO WEAR"), GRY, ic, a, CY, b, WHT, String(T("ODCZUWALNA ","FEELS LIKE ")) + deg(f) + "C", GRY); }
static void wPress() { if (!wx.ok) { noData(); return; } float d = wx.hpress[12] - wx.hpress[0]; String ar = d > 1 ? "\xE2\x86\x97" : d < -1 ? "\xE2\x86\x98" : "\xE2\x86\x92"; RGB c = d < -1 ? AMB : d > 1 ? GRN : WHT;
  String now_ = String((int)lroundf(wx.press)); const char* hint = d <= -3 ? T("SZYBKO SPADA – MOŻE PADAĆ","FALLING FAST – RAIN LIKELY") : d < -1 ? T("SPADA – POGODA SIĘ PSUJE","FALLING – WORSENING") : d > 1 ? T("ROŚNIE – POPRAWA POGODY","RISING – IMPROVING") : T("STABILNE","STEADY");
  if (one()) { if (cityOn()) cityFit(62, 32, 2, AMB, false); else text3C(T("CIŚNIENIE","PRESSURE"), 32, 2, GRY); textC(now_, 32, 12, 2, WHT); text3C("HPA " + ar, 32, 30, c); chartF(wx.hpress, 13, 4, 40, 60, 58, c); return; }
  if (cityOn()) { text3(T("CIŚNIENIE","PRESSURE"), 8, 2, GRY); int w = W - 62, r = min(tw3(LOCS[wxi].name), w); cityFit(r, W - 8 - (r + 1) / 2, 2, AMB, false); } else text3C(T("CIŚNIENIE · 12 H","PRESSURE · 12 H"), W / 2, 2, GRY); textC(now_ + " HPA", one() ? 32 : 40, 12, 1, WHT); text3(ar + " " + (d >= 0 ? "+" : "") + nf(d, 1), one() ? 4 : 72, 13, c);
  if (cfg.panels > 2) { if (tw3(hint) <= 78) text3(hint, W - 4 - tw3(hint), 13, c); else { String h2 = hint; int p = h2.indexOf(" – "); if (p > 0) h2 = h2.substring(0, p); text3(h2, W - 4 - tw3(h2), 13, c); } } else text3C(hint, W / 2, 24, c);
  chartF(wx.hpress, 13, 8, cfg.panels > 2 ? 26 : 32, W - 8, 56, c); for (int i = 0; i < 13; i += 3) text3C(String((wx.hour0 + i) % 24), 8 + (W - 16) * i / 12, 59, RGB{90,90,96}); }
static void wSnow() { if (!wx.ok) { noData(); return; } float h = 0; int first = -1; for (int i = 0; i < 13; i++) { h += wx.hsnow[i]; if (first < 0 && wx.hsnow[i] > 0.05f) first = i; }
  if (h >= 0.5f) { String big = nf(h, h < 10 ? 1 : 0) + " CM"; info(T("ŚNIEG","SNOW"), GRY, icSnow, big, RGB{200,230,255}, String(T("OD ","FROM ")) + pad2((wx.hour0 + first) % 24) + ":00 · 12 H", WHT,
      h >= 2 ? T("ODŚNIEŻ PODJAZD RANO","CLEAR THE DRIVEWAY") : T("ŚLISKO NA DROGACH","SLIPPERY ROADS"), AMB); return; }
  int d = -1; for (int i = 0; i < 7; i++) if (wx.dsnow[i] >= 0.5f) { d = i; break; }
  if (d < 0) { info(T("ŚNIEG","SNOW"), GRY, icSnow, "0 CM", GRY, T("BEZ ŚNIEGU","NO SNOW"), WHT, T("W NAJBLIŻSZYM TYGODNIU","IN THE NEXT 7 DAYS"), GRY); return; }
  info(T("ŚNIEG","SNOW"), GRY, icSnow, nf(wx.dsnow[d], wx.dsnow[d] < 10 ? 1 : 0) + " CM", RGB{200,230,255}, d == 0 ? String(T("DZIŚ","TODAY")) : d == 1 ? String(T("JUTRO","TOMORROW")) : DN((now.tm_wday + d) % 7), WHT,
    String(T("MIN ","MIN ")) + deg(wx.dmin[d]) + " · MAX " + deg(wx.dmax[d]), GRY); }

// ---------- finanse ----------
static void fFx1() { if (!fx.ok) { noData(); return; } int n = min(fx.n, 3); int i = pageOf(n, 1); float v = fx.val[i], d = v - fx.prev[i]; bool up = d >= 0; RGB c = up ? GRN : RED;
  const float* h = mkt.fxH[i]; int hn = mkt.fxHN[i];
  if (one()) { textC(fx.code[i], 32, 3, 1, GRY); textC(nf(v, 2), 32, 14, 2, WHT); textC((up ? "+" : "") + nf(d, 3), 32, 34, 1, c); if (hn > 1) chartF(h, hn, 4, 44, 60, 60, c); return; }
  textC(fx.code[i] + "/PLN", 32, 6, 1, GRY); textC(nf(v, 2), 32, 18, 2, WHT); textC((up ? "+" : "") + nf(d, 3), 32, 36, 1, c); pgDots(n, i, 60);
  if (hn > 1) { chartF(h, hn, SPL + 6, 8, W - 6, 54, c); text3(T("30 DNI","30 DAYS"), W - 30, 1, GRY); } else text3C(T("WYKRES – CZEKAM","CHART – WAITING"), RF(), 30, SOFT); }
static void fConv() { if (!fx.ok) { noData(); return; } String s = nf(100 * fx.val[0], 0) + T(" ZŁ"," PLN"); textC("100 " + fx.code[0], W / 2, 6, one() ? 1 : 2, GRY);
  textC(s, W / 2, one() ? 24 : 27, fitK(s, 3, W - 4), WHT); if (!one()) text3C(String("NBP · ") + pad2(now.tm_mday) + "." + pad2(now.tm_mon + 1) + "." + (now.tm_year + 1900), W / 2, 57, RGB{100,100,108}); }
static void fStk() {
  if (!mkt.wig.ok && !mkt.stkN) { noMkt("AKCJE · YAHOO FINANCE","STOCKS · YAHOO FINANCE"); return; }
  text("WIG20", 2, 2, 1, GRY); if (mkt.wig.ok) { String ch = pct(mkt.wig.chg()); text(ch, W - tw(ch, 1) - 2, 2, 1, mkt.wig.chg() >= 0 ? GRN : RED); }
  int k = 2, tot = 0; String seg[24]; RGB col[24]; int sn = 0;
  for (int i = 0; i < mkt.stkN && sn < 20; i++) { Quote& q = mkt.stk[i]; if (!q.ok) continue; String nm = q.sym; nm.replace(".US", ""); seg[sn] = nm; col[sn++] = WHT; seg[sn] = nf(q.v, q.v >= 1000 ? 0 : 2); col[sn++] = RGB{200,200,200};
    seg[sn] = pct(q.chg()); col[sn++] = q.chg() >= 0 ? GRN : RED; seg[sn] = " "; col[sn++] = BLK; }
  for (int i = 0; i < sn; i++) tot += tw(seg[i], k) + 6 * k;
  if (tot) { int x = W - (int)(t / 28) % (tot + W); for (int i = 0; i < sn; i++) { text(seg[i], x, 13, k, col[i]); x += tw(seg[i], k) + 6 * k; } }
  if (mkt.wig.hn > 1) chartF(mkt.wig.h, mkt.wig.hn, 0, 34, W - 1, 62, mkt.wig.chg() >= 0 ? GRN : RED); }
static void fStk1() { if (!mkt.stkN) { noMkt("DODAJ SPÓŁKI W PANELU","ADD STOCKS IN THE PANEL"); return; } int pages; int i = pageOf(mkt.stkN, 1, &pages); Quote& q = mkt.stk[i];
  if (!q.ok) { noMkt("NOTOWANIA · YAHOO","QUOTES · YAHOO"); return; } String nm = q.sym; nm.replace(".US", ""); float d = q.chg(); RGB c = d >= 0 ? GRN : RED; String p = nf(q.v, q.v > 999 ? 0 : 2);
  if (one()) { textC(nm, 32, 3, 1, GRY); textC(p, 32, 14, fitK(p, 2, 62), WHT); textC(pct(d), 32, 34, 1, c); chartF(q.h, q.hn, 4, 44, 60, 60, c); return; }
  textC(nm, 32, 6, 1, GRY); textC(p, 32, 18, fitK(p, 2, 60), WHT); textC(pct(d), 32, 38, 1, c); pgDots(pages, i, 60); chartF(q.h, q.hn, SPL + 6, 8, W - 6, 56, c); text3(T("DZIŚ","TODAY"), W - 24, 1, GRY); }
static void fWig() { Quote& q = mkt.wig; if (!q.ok) { noMkt("WIG20 · YAHOO FINANCE","WIG20 · YAHOO FINANCE"); return; } float d = q.chg(); RGB c = d >= 0 ? GRN : RED; String s = nf(q.v, 1);
  if (one()) { text3("WIG20", 2, 2, GRY); text3(pct(d), 62 - tw3(pct(d)), 2, c); textC(s, 32, 9, 1, WHT); }
  else { text("WIG20", 2, 2, 1, WHT); text(s, W - tw(s, 1) - 2, 2, 1, WHT); text3(pct(d), 2, 12, c); }
  chartF(q.h, q.hn, 2, 20, W - 3, 56, c); text3("9:00", 2, 59, RGB{90,90,96}); text3("17:00", W - 22, 59, RGB{90,90,96}); }
static String crFmt(float p) { return p >= 100000 ? nf(p / 1000, 0) + "K" : p >= 1000 ? nf(p, 0) : p >= 10 ? nf(p, 1) : p >= 0.01f ? nf(p, 2) : nf(p, 6); }
static void fCrypto() { if (!mkt.crN) { noMkt("WYBIERZ KRYPTOWALUTY","CHOOSE CRYPTO"); return; } int per = one() ? 2 : min(3, mkt.crN), pages, pg = pageOf(mkt.crN, per, &pages); pgDots(pages, pg, 62);
  int n = min(per, mkt.crN - pg * per), cw = W / max(1, n);
  for (int k = 0; k < n; k++) { Quote& q = mkt.cr[pg * per + k]; float d = q.chg(); RGB c = d >= 0 ? GRN : RED; String s = q.ok ? crFmt(q.v) : String("--");
    if (one()) { int y = k * 32; text3(q.sym, 3, y + 3, AMB); text3(pct(d), 61 - tw3(pct(d)), y + 3, c); textC(s, 32, y + 12, fitK(s, 2, 60), WHT); if (k) for (int x = 4; x < 60; x += 3) px(x, 31, DIM); continue; }
    int cx = cw * k + cw / 2; textC(q.sym, cx, 4, 1, AMB); textC(s, cx, 18, fitK(s, 2, cw - 8), WHT); textC(pct(d), cx, 38, 1, c); text3C(T("ZŁ","PLN"), cx, 52, GRY); if (k) for (int y = 4; y < 60; y += 3) px(cw * k, y, DIM); } }
static void goldbar(int x, int y, RGB col) { for (int j = 0; j < 12; j++) rect(x + 8 - lroundf(j * 0.4f), y + j, 32 + lroundf(j * 0.8f), 1, mixc(col, mixc(col, BLK, .45f), j / 12.0f)); rect(x + 12, y + 3, 6, 2, mixc(col, WHT, .6f)); }
static void fGold() { if (!mkt.metN) { noMkt("WYBIERZ METALE","CHOOSE METALS"); return; } int n = one() ? 1 : min(mkt.metN, (int)cfg.panels), pages, pg = pageOf(mkt.metN, n, &pages), cw = W / n;
  for (int k = 0; k < n && pg * n + k < mkt.metN; k++) { Quote& q = mkt.met[pg * n + k]; const char* nm; RGB col;
    if (q.sym == "XAU") { nm = T("ZŁOTO","GOLD"); col = RGB{255,205,60}; } else if (q.sym == "XAG") { nm = T("SREBRO","SILVER"); col = RGB{200,205,215}; }
    else if (q.sym == "XPT") { nm = T("PLATYNA","PLATINUM"); col = RGB{170,190,200}; } else if (q.sym == "XPD") { nm = T("PALLAD","PALLADIUM"); col = RGB{190,170,160}; } else { nm = q.sym.c_str(); col = RGB{200,130,90}; }
    int cx = cw * k + cw / 2; goldbar(cx - 24, 6, col); textC(nm, cx, 24, 1, col); String v = q.ok ? nf(q.v, 2) : String("--"); textC(v, cx, 34, fitK(v, 2, cw - 6), WHT);
    bool g = q.sym.length() == 3 && q.sym[0] == 'X'; text3C(String(g ? T("ZŁ/G ","PLN/G ") : "") + pct(q.chg()), cx, 55, q.chg() >= 0 ? GRN : RED); if (k) for (int y = 4; y < 60; y += 3) px(cw * k, y, DIM); }
  pgDots(pages, pg, 62); }
static void fBtc1() { if (!mkt.crN || !mkt.cr[0].ok) { noMkt("KRYPTO · YAHOO FINANCE","CRYPTO · YAHOO FINANCE"); return; } Quote& q = mkt.cr[0]; String nm = q.sym == "BTC" ? "BITCOIN" : q.sym == "ETH" ? "ETHEREUM" : q.sym;
  if (!one() && cfg.panels == 3 && q.hn > 1) { info(nm, GRY, nullptr, nf(q.v, q.v > 1000 ? 0 : 2) + T(" ZŁ"," PLN"), WHT, pct(q.chg()) + " 24 H", q.chg() >= 0 ? GRN : RED, String(T("TYDZIEŃ ","WEEK ")) + pct(mkt.wk), GRY);
    chartF(q.h, q.hn, 4, 10, SPL - 4, 54, q.chg() >= 0 ? GRN : RED); text3C(T("30 DNI","30 D"), SPL / 2, 58, SOFT); return; }
  info(nm, GRY, q.chg() >= 0 ? icChart : icChartR, nf(q.v, q.v > 1000 ? 0 : 2) + T(" ZŁ"," PLN"), WHT, pct(q.chg()) + " 24 H", q.chg() >= 0 ? GRN : RED, String(T("TYDZIEŃ ","WEEK ")) + pct(mkt.wk), GRY); }
static void fPort() { String p = X()["portf"] | ""; if (!p.length()) { eF = true; info(T("PORTFEL","PORTFOLIO"), GRY, icCoin, "--", GRY, T("WPISZ SKŁAD W PANELU","SET IT UP IN THE PANEL"), WHT, T("FINANSE → PORTFEL","FINANCE → PORTFOLIO"), GRY); return; }
  float d; float v = portfolioValue(&d); info(T("PORTFEL","PORTFOLIO"), GRY, icCoin, nf(v, 0) + T(" ZŁ"," PLN"), WHT, pct(d) + T(" DZIŚ"," TODAY"), d >= 0 ? GRN : RED, String(X()["portfNote"] | ""), GRY); }
static void fHeat() { int n = mkt.heatN; if (!n) { noMkt("WIG20 · YAHOO FINANCE","WIG20 · YAHOO FINANCE"); return; } int cols = one() ? 3 : cfg.panels == 2 ? 4 : 6, rows = (12 + cols - 1) / cols, cw = W / cols, ch = (H - 10) / rows;
  text3C(T("WIG20 · MAPA","WIG20 · HEATMAP"), W / 2, 1, GRY);
  for (int i = 0; i < min(n, cols * rows); i++) { Quote& q = mkt.heat[i]; float v = q.chg(); RGB c = !q.ok ? DIM : v > 0 ? mixc(RGB{0,60,20}, GRN, min(1.0f, v / 3)) : mixc(RGB{60,0,0}, RED, min(1.0f, -v / 3));
    int x = (i % cols) * cw, y = 9 + (i / cols) * ch; rect(x + 1, y + 1, cw - 2, ch - 2, c); text3C(q.sym, x + cw / 2, y + ch / 2 - (one() ? 2 : 5), WHT); if (!one() && q.ok) text3C(pct(v), x + cw / 2, y + ch / 2 + 1, WHT); } }
static void fRates() { if (!mkt.ratesOk) { noMkt("STOPY NBP","NBP RATES"); return; } String from = mkt.refFrom.length() >= 10 ? mkt.refFrom.substring(8, 10) + "." + mkt.refFrom.substring(5, 7) + "." + mkt.refFrom.substring(0, 4) : mkt.refFrom;
  info(T("STOPA REFERENCYJNA NBP","NBP REFERENCE RATE"), GRY, icChartA, nf(mkt.ref, 2) + "%", AMB, String(T("LOMB. ","LOMB. ")) + nf(mkt.lom, 2) + "% · " + T("DEP. ","DEP. ") + nf(mkt.dep, 2) + "%", WHT, String(T("OD ","SINCE ")) + from, GRY); }
static void fInfl() { String v = X()["inflV"] | "3,1", m = X()["inflM"] | "LISTOPAD 2026"; m.toUpperCase(); float f = v.toFloat(); String vv = v; vv.replace('.', ',');
  info(T("INFLACJA","INFLATION"), GRY, f > 3.5f ? icChartR : icChartA, vv + "%", f > 3.5f ? RED : f > 2.5f ? AMB : GRN, m + T(" R/R"," Y/Y"), WHT, T("CEL NBP 2,5% ± 1","NBP TARGET 2.5% ± 1"), GRY); }
static void fBudget() { float b = xf("budAmt"), s = xf("budSpent"); if (b <= 0) { eF = true; info(T("BUDŻET MIESIĄCA","MONTHLY BUDGET"), GRY, icCoin, "--", GRY, T("USTAW KWOTĘ W PANELU","SET AMOUNT IN THE PANEL"), WHT, "", GRY); return; }
  static const int DM[] = {31,28,31,30,31,30,31,31,30,31,30,31}; int dim = DM[now.tm_mon] + (now.tm_mon == 1 && isLeap(now.tm_year + 1900)), left = dim - now.tm_mday + 1; float rest = b - s;
  info(T("BUDŻET MIESIĄCA","MONTHLY BUDGET"), GRY, icCoin, nf(rest, 0) + T(" ZŁ"," PLN"), rest >= 0 ? GRN : RED, String(T("ZOSTAŁO Z ","LEFT OF ")) + nf(b, 0), WHT,
    String(left) + T(" DNI · ", " DAYS · ") + nf(max(0.0f, rest) / max(1, left), 0) + T(" ZŁ/DZIEŃ"," /DAY"), GRY, constrain(rest / b, 0.0f, 1.0f)); }
static void fFuel() { const char* K[3] = {"PB95","ON","LPG"}; const char* KK[3] = {"fuelPb","fuelOn","fuelLpg"}; RGB C[3] = {GRN, AMB, CY}; String V[3]; bool any = false;
  for (int i = 0; i < 3; i++) { V[i] = X()[KK[i]] | ""; V[i].replace('.', ','); if (V[i].length()) any = true; else V[i] = "--"; }
  if (!any) { eF = true; info(T("CENY PALIW","FUEL PRICES"), GRY, nullptr, "--", GRY, T("WPISZ CENY W PANELU","ENTER PRICES IN THE PANEL"), WHT, "", GRY); return; }
  if (one()) { text3C(T("CENY PALIW","FUEL PRICES"), 32, 2, GRY); for (int i = 0; i < 3; i++) { text3(K[i], 4, 16 + i * 14, GRY); text(V[i], 60 - tw(V[i], 1), 14 + i * 14, 1, C[i]); } return; }
  String st = X()["fuelSt"] | ""; st.toUpperCase(); textC(st.length() && cfg.panels > 2 ? String(T("CENY PALIW · ","FUEL · ")) + st : String(T("CENY PALIW","FUEL PRICES")), W / 2, 2, 1, GRY);
  int cw = (W - 8) / 3; for (int i = 0; i < 3; i++) { int cx = 4 + cw * i + cw / 2; text3C(K[i], cx, 18, GRY); textC(V[i], cx, 28, cfg.panels > 2 ? 2 : 1, C[i]); text3C(T("ZŁ/L","PLN/L"), cx, 48, SOFT); } }

// ---------- samoloty ----------
static const char* cdir(float b) { static const char* N[] = {"N","NE","E","SE","S","SW","W","NW"}; static const char* P[] = {"PN","PN-WSCH","WSCH","PD-WSCH","PD","PD-ZACH","ZACH","PN-ZACH"}; int i = ((int)lroundf(b / 45)) % 8; return en() ? N[i] : P[i]; }
static void tPlane() { if (!planes.ok) { noMkt("ADS-B","ADS-B"); return; }
  int r = X()["plR"] | 40; if (!planes.n) { eF = true; info(T("NIEBO","THE SKY"), GRY, icPlane, T("PUSTO","EMPTY"), GRY, String(T("BRAK SAMOLOTÓW DO ","NO PLANES WITHIN ")) + r + " KM", WHT, "", GRY); return; }
  Plane& p = planes.p[0]; String rt = p.route, iata, city; if (rt.length()) { int a = rt.indexOf('|'), b = rt.indexOf('|', a + 1); iata = rt.substring(0, a); city = rt.substring(a + 1, b); }
  String title = p.cs + (p.type.length() ? " · " + p.type : ""), big = iata.length() ? iata : p.cs;
  String l1 = nf(p.alt, 0) + " M" + (cfg.panels < 3 ? String("") : " · " + String(p.spd) + " KM/H"), l2 = nf(p.dist, 1) + " KM " + cdir(p.brg) + (city.length() && cfg.panels > 2 ? " · " + city : "");
  info(title, AMB, icPlane, big, WHT, l1, CY, l2, GRY); }
static void tPlanes() { if (!planes.ok) { noMkt("ADS-B","ADS-B"); return; } text3C(String(T("SAMOLOTY · ","PLANES · ")) + planes.n, W / 2, 2, GRY);
  if (!planes.n) { eF = true; textC(T("NIEBO PUSTE","SKY IS EMPTY"), W / 2, 28, 1, GRY); return; } int rows = min(planes.n, 5);
  for (int i = 0; i < rows; i++) { Plane& p = planes.p[i]; int y = 11 + i * 10; plane(5, y + 2, p.trk, 1, i ? GRY : AMB); text3(p.cs, 13, y, i ? WHT : AMB);
    if (one()) { String d = nf(p.dist, 0) + "KM"; text3(d, 62 - tw3(d), y, GRY); continue; }
    String a = nf(p.alt, 0) + " M", d = nf(p.dist, 1) + " KM"; text3(a, W / 2 - (cfg.panels > 2 ? 20 : 4), y, CY); text3(d, W - 2 - tw3(d), y, GRY);
    if (cfg.panels > 2 && p.type.length()) text3(p.type, 54, y, RGB{140,140,150}); } }
static void tPlRadar() { if (!planes.ok || !planes.n) eF = true;   /* puste niebo – pomiń */ int cx = one() ? 32 : 32, cy = 32, R = 29, r = X()["plR"] | 40;
  ring(cx, cy, R, RGB{30,70,40}); ring(cx, cy, R / 2, RGB{20,50,30}); for (int i = -R; i <= R; i += 2) { px(cx + i, cy, RGB{20,45,28}); px(cx, cy + i, RGB{20,45,28}); }
  float sw = (t % 3000) / 3000.0f * 2 * PI; for (int d = 2; d < R; d++) px(cx + lroundf(sinf(sw) * d), cy - lroundf(cosf(sw) * d), RGB{40,140,70});
  rect(cx - 2, cy - 1, 5, 4, GRY); rect(cx - 1, cy - 2, 3, 1, GRY); px(cx, cy - 3, GRY); text3("N", cx - 1, 0, GRY);
  if (planes.ok) for (int i = 0; i < planes.n; i++) { Plane& p = planes.p[i]; float q = p.brg * PI / 180, d = min(1.0f, p.dist / r) * (R - 3);
    int x = cx + lroundf(sinf(q) * d), y = cy - lroundf(cosf(q) * d); plane(x, y, p.trk, 1, i ? WHT : AMB); }
  if (one()) return; int c = (64 + W) / 2, w = W - 68; text3C(String(T("PROMIEŃ ","RADIUS ")) + r + " KM", c, 3, GRY);
  if (!planes.ok) { eF = true; text3C(T("CZEKAM NA ADS-B","WAITING FOR ADS-B"), c, 28, SOFT); return; } if (!planes.n) { eF = true; text3C(T("NIEBO PUSTE","SKY IS EMPTY"), c, 28, GRY); return; }
  Plane& p = planes.p[0]; textC(p.cs, c, 14, fitK(p.cs, 2, w), AMB); String rt = p.route; if (rt.length()) text3C(rt.substring(0, rt.indexOf('|')), c, 32, WHT);
  text3C(nf(p.alt, 0) + " M" + (cfg.panels > 2 ? " · " + String(p.spd) + " KM/H" : String("")), c, 42, CY); text3C(nf(p.dist, 1) + " KM " + cdir(p.brg), c, 52, GRY); }
