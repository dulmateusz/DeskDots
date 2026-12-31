// ======================= port z symulatora 26.001512: pogoda (+5), finanse (+14), samoloty (3) =======================
// (dołączane do screens.cpp po screens_more.inc – korzysta z info(), ikon i funkcji pomocniczych)
static String nf(float v, int dec) {   // 412 300 / 5.75 – spacje tysięcy, zawsze kropka (decyzja z 31.12)
  bool neg = v < 0; v = fabsf(v); String s = String(v, dec), ip = s, fp = ""; int d = s.indexOf('.'); if (d >= 0) { ip = s.substring(0, d); fp = s.substring(d + 1); }
  String o; for (int i = 0; i < (int)ip.length(); i++) { if (i && (ip.length() - i) % 3 == 0) o += ' '; o += ip[i]; }
  if (fp.length()) o += "." + fp; return (neg ? "-" : "") + o; }
static String pct(float v, int dec = 1) { return (v >= 0 ? "+" : "") + nf(v, dec) + "%"; }
static int dec4(float v) { return v >= 10000 ? 0 : v >= 100 ? 1 : v >= 1 ? 2 : 4; }
static void chartF(const float* v, int n, int x0, int y0, int x1, int y1, RGB c) { if (n < 2) return; float mn = v[0], mx = v[0]; for (int i = 1; i < n; i++) { mn = min(mn, v[i]); mx = max(mx, v[i]); }
  float r = mx - mn; if (r <= 0) r = 1; for (int i = 0; i < n - 1; i++) line(x0 + (x1 - x0) * i / (float)(n - 1), y1 - (y1 - y0) * (v[i] - mn) / r, x0 + (x1 - x0) * (i + 1) / (float)(n - 1), y1 - (y1 - y0) * (v[i + 1] - mn) / r, c); }
static int pageOf(int n, int per, int* pages = nullptr) { int p = max(1, (n + per - 1) / per); if (pages) *pages = p; return p > 1 ? (int)(t / max(2500, cfg.dur * 1000 / p)) % p : 0; }
static void pgDots(int pages, int cur, int y) { if (pages < 2) return; if (W > 128) { int n = min(pages, 12); rect(W - 3, 1, 3, n * 5 + 1, BLK); for (int k = 0; k < n; k++) rect(W - 2, 2 + k * 5, 2, 4, k == cur ? AMB : RGB{58,58,66}); return; } int x0 = W / 2 - (pages * 4 - 2) / 2; for (int k = 0; k < pages; k++) rect(x0 + k * 4, y, 2, 2, k == cur ? WHT : RGB{60,60,66}); }
static void noMkt(const char* pl, const char* en_) { eF = true; textC(T("CZEKAM NA DANE","WAITING FOR DATA"), W / 2, 22, 1, GRY); text3C(T(pl, en_), W / 2, 36, SOFT); }
static float xf(const char* k) { JsonVariantConst v = X()[k]; if (v.is<float>() || v.is<int>()) return v.as<float>(); String s = v | ""; s.replace(',', '.'); s.replace(" ", ""); return s.toFloat(); }

// ---------- ikony ----------
static void icSnow(int cx, int cy) { RGB c{200,230,255}; for (int a = 0; a < 3; a++) { float q = a * 1.047f; for (int r = -8; r <= 8; r++) px(cx + lroundf(cosf(q) * r), cy + lroundf(sinf(q) * r), c); } }
static void icCoin(int cx, int cy) { disc(cx, cy, 9, YEL); disc(cx, cy, 6, RGB{170,129,0}); text3("ZŁ", cx - 3, cy - 2, BLK); }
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
static const char* PLI[2][9] = {{"....#....","....#....","....#....","...###...",".#######.","#...#...#","....#....","...###...","..#...#.."},{"........#",".......#.",".######..","...####..","....###..","...#.##..","###...#..","..#...#..","..#......"}};   // na północ i na północny wschód
static void plane(int cx, int cy, float trk, int s, RGB c) {   // samolot z góry, osiem kierunków (0 = północ), s = wielkość
  int d = ((int)lroundf(trk / 45) % 8 + 8) % 8; for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) if (PLI[d % 2][y][x] == '#') { int a = x - 4, b = y - 4; for (int k = 0; k < d / 2; k++) { int z = a; a = -b; b = z; } rect(cx + a * s - (s > 1), cy + b * s - (s > 1), s, s, c); } }
static void icPlane(int cx, int cy) { plane(cx, cy, planes.ok && planes.n ? planes.p[0].trk : 45, 2, WHT); }

// ---------- pogoda ----------
static const char* wxWord(int c) {
  if (c == 0) return T("BEZCHMURNIE","CLEAR"); if (c <= 2) return T("MAŁE ZACHMURZENIE","PARTLY CLOUDY"); if (c == 3) return T("POCHMURNO","OVERCAST");
  if (c == 45 || c == 48) return T("MGŁA","FOG"); if (c >= 51 && c <= 57) return T("MŻAWKA","DRIZZLE"); if (c == 66 || c == 67) return T("MARZNĄCY DESZCZ","FREEZING RAIN");
  if (c >= 61 && c <= 65) return T("DESZCZ","RAIN"); if ((c >= 71 && c <= 77) || c == 85 || c == 86) return T("ŚNIEG","SNOW"); if (c >= 80 && c <= 82) return T("PRZELOTNY DESZCZ","SHOWERS");
  if (c >= 95) return T("BURZA","THUNDERSTORM"); return ""; }
static void wWeek() { if (W > 128) { wWeekW(); return; } if (!wx.ok) { noData(); return; } int n = one() ? 3 : cfg.panels == 2 ? 5 : 7, cw = W / n;
  for (int i = 0; i < n; i++) { int cx = i * cw + cw / 2; text3C(i ? DS((now.tm_wday + i) % 7) : String(T("DZIŚ","TODAY")), cx, 2, i ? GRY : AMB); wxIcon(wxKind(wx.dcode[i], true), cx, 20, 1);
    text3C(deg(wx.dmax[i]), cx, 42, WHT); text3C(deg(wx.dmin[i]), cx, 51, BLU); if (wx.dpp[i] >= 50 && !one()) text3C(String(wx.dpp[i]) + "%", cx, 58, CY); } }
static void wTmrw() { if (W > 128) { wTmrwW(); return; } if (!wx.ok) { noData(); return; } String big = deg(wx.dmax[1]) + " / " + deg(wx.dmin[1]);
  String l1 = String(wxWord(wx.dcode[1])); if (wx.dpp[1] >= 30) l1 += " " + String(wx.dpp[1]) + "%";
  info(T("JUTRO","TOMORROW"), GRY, icTmrw, big, WHT, l1, CY, String(T("WIATR ","WIND ")) + (int)lroundf(wx.dwind[1]) + " KM/H", GRY); }
static void wPress() { if (W > 128) { wPressW(); return; } if (!wx.ok) { noData(); return; } float d = wx.hpress[12] - wx.hpress[0]; String ar = d > 1 ? "\xE2\x86\x97" : d < -1 ? "\xE2\x86\x98" : "\xE2\x86\x92"; RGB c = d < -1 ? AMB : d > 1 ? GRN : WHT;
  String now_ = String((int)lroundf(wx.press)); const char* hint = d <= -3 ? T("SZYBKO SPADA – MOŻE PADAĆ","FALLING FAST – RAIN LIKELY") : d < -1 ? T("SPADA – POGODA SIĘ PSUJE","FALLING – WORSENING") : d > 1 ? T("ROŚNIE – POPRAWA POGODY","RISING – IMPROVING") : T("STABILNE","STEADY");
  if (one()) { if (cityOn()) cityFit(62, 32, 2, AMB, false); else text3C(T("CIŚNIENIE","PRESSURE"), 32, 2, GRY); textC(now_, 32, 12, 2, WHT); text3C("HPA " + ar, 32, 30, c); chartF(wx.hpress, 13, 4, 40, 60, 58, c); return; }
  if (cityOn()) { text3(T("CIŚNIENIE","PRESSURE"), 8, 2, GRY); int w = W - 62, r = min(tw3(LOCS[wxi].name), w); cityFit(r, W - 8 - (r + 1) / 2, 2, AMB, false); } else text3C(T("CIŚNIENIE · 12 H","PRESSURE · 12 H"), W / 2, 2, GRY); textC(now_ + " HPA", one() ? 32 : 40, 12, 1, WHT); text3(ar + " " + (d >= 0 ? "+" : "") + nf(d, 1), one() ? 4 : 72, 13, c);
  if (cfg.panels > 2) { if (tw3(hint) <= 78) text3(hint, W - 4 - tw3(hint), 13, c); else { String h2 = hint; int p = h2.indexOf(" – "); if (p > 0) h2 = h2.substring(0, p); text3(h2, W - 4 - tw3(h2), 13, c); } } else text3C(hint, W / 2, 24, c);
  chartF(wx.hpress, 13, 8, cfg.panels > 2 ? 26 : 32, W - 8, 56, c); for (int i = 0; i < 13; i += 3) text3C(String((wx.hour0 + i) % 24), 8 + (W - 16) * i / 12, 59, RGB{90,90,96}); }
// ---------- finanse ----------
// kurs na tle wykresu przez trzy panele
static void chWide(const String& nm, const String& v, const char* u, const String& d1, const String& d2, const char* span, const float* h, int n, RGB c) {
  if (n > 1) { float mn = h[0], mx = h[0]; for (int i = 1; i < n; i++) { mn = min(mn, h[i]); mx = max(mx, h[i]); } if (mx <= mn) mx = mn + 1; int py = -1; for (int x = 0; x < W; x++) { float q = (float)x / (W - 1) * (n - 1); int i = (int)q; float a = h[i], b = h[min(n - 1, i + 1)], z = a + (b - a) * (q - i); int y = 62 - lroundf((z - mn) / (mx - mn) * 34); for (int k = y; k < H; k++) px(x, k, mixc(c, BLK, min(.97f, .72f + (k - y) / 90.0f))); if (py >= 0) for (int k = min(py, y); k <= max(py, y); k++) px(x, k, mixc(c, BLK, .15f)); else px(x, y, c); py = y; } }
  text(nm, 4, 3, 1, GRY); int k = tw(v, 3) + tw(u, 1) + tw(d1, 1) + 24 <= W ? 3 : 2; text(v, 4, 14, k, WHT); text(u, 8 + tw(v, k), 14 + 7 * k - 7, 1, GRY); text(d1, W - 4 - tw(d1, 1), 14, 1, c); if (d2.length() && tw3(d2) < W - 16 - tw(v, k) - tw(u, 1)) text3(d2, W - 4 - tw3(d2), 25, WHT); text3(span, W - 4 - tw3(span), 4, SOFT); }
static void fFx1() { if (!fx.ok) { noData(); return; } int n = min(fx.n, 3); int i = pageOf(n, 1); float v = fx.val[i], d = v - fx.prev[i]; bool up = d >= 0; RGB c = up ? GRN : RED;
  const float* h = mkt.fxH[i]; int hn = mkt.fxHN[i];
  if (one()) { textC(fx.code[i], 32, 3, 1, GRY); textC(nf(v, 2), 32, 14, 2, WHT); textC((up ? "+" : "") + nf(d, 3), 32, 34, 1, c); if (hn > 1) chartF(h, hn, 4, 44, 60, 60, c); return; }
  if (W > 128) { chWide(fx.code[i], nf(v, 4), T("ZŁ","PLN"), (up ? "+" : "") + nf(d, 3), "NBP", T("30 DNI","30 DAYS"), h, hn, c); pgDots(n, i, 1); return; }
  textC(fx.code[i] + "/PLN", 32, 6, 1, GRY); textC(nf(v, 2), 32, 18, 2, WHT); textC((up ? "+" : "") + nf(d, 3), 32, 36, 1, c); pgDots(n, i, 60);
  if (hn > 1) { chartF(h, hn, SPL + 6, 8, W - 6, 54, c); text3(T("30 DNI","30 DAYS"), W - 30, 1, GRY); } else text3C(T("WYKRES – CZEKAM","CHART – WAITING"), RF(), 30, SOFT); }
static void fConv() { if (!fx.ok) { noData(); return; } if (W > 128) { fConvW(); return; } String s = nf(100 * fx.val[0], 0) + T(" ZŁ"," PLN"); textC("100 " + fx.code[0], W / 2, 6, one() ? 1 : 2, GRY);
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
  if (W > 128) { chWide(nm, p, q.sym.endsWith(".US") ? "USD" : T("ZŁ","PLN"), pct(d), "", T("DZIŚ","TODAY"), q.h, q.hn, c); pgDots(pages, i, 1); return; }
  textC(nm, 32, 6, 1, GRY); textC(p, 32, 18, fitK(p, 2, 60), WHT); textC(pct(d), 32, 38, 1, c); pgDots(pages, i, 60); chartF(q.h, q.hn, SPL + 6, 8, W - 6, 56, c); text3(T("DZIŚ","TODAY"), W - 24, 1, GRY); }
static void fWig() { Quote& q = mkt.wig; if (!q.ok) { noMkt("WIG20 · YAHOO FINANCE","WIG20 · YAHOO FINANCE"); return; } if (W > 128) { chWide("WIG20", nf(q.v, 1), T("PKT","PTS"), pct(q.chg()), "", T("DZIŚ","TODAY"), q.h, q.hn, q.chg() >= 0 ? GRN : RED); return; } float d = q.chg(); RGB c = d >= 0 ? GRN : RED; String s = nf(q.v, 1);
  if (one()) { text3("WIG20", 2, 2, GRY); text3(pct(d), 62 - tw3(pct(d)), 2, c); textC(s, 32, 9, 1, WHT); }
  else { text("WIG20", 2, 2, 1, WHT); text(s, W - tw(s, 1) - 2, 2, 1, WHT); text3(pct(d), 2, 12, c); }
  chartF(q.h, q.hn, 2, 20, W - 3, 56, c); text3("9:00", 2, 59, RGB{90,90,96}); text3("17:00", W - 22, 59, RGB{90,90,96}); }
static String crFmt(float p) { return p >= 100000 ? nf(p / 1000, 0) + "K" : p >= 1000 ? nf(p, 0) : p >= 10 ? nf(p, 1) : p >= 0.01f ? nf(p, 2) : nf(p, 6); }
static void fCrypto() { if (!mkt.crN) { noMkt("WYBIERZ KRYPTOWALUTY","CHOOSE CRYPTO"); return; } if (!one()) { fCryptoW(); return; } int per = one() ? 2 : min(3, mkt.crN), pages, pg = pageOf(mkt.crN, per, &pages); pgDots(pages, pg, 62);
  int n = min(per, mkt.crN - pg * per), cw = W / max(1, n);
  for (int k = 0; k < n; k++) { Quote& q = mkt.cr[pg * per + k]; float d = q.chg(); RGB c = d >= 0 ? GRN : RED; String s = q.ok ? crFmt(q.v) : String("--");
    if (one()) { int y = k * 32; text3(q.sym, 3, y + 3, AMB); text3(pct(d), 61 - tw3(pct(d)), y + 3, c); textC(s, 32, y + 12, fitK(s, 2, 60), WHT); if (k) for (int x = 4; x < 60; x += 3) px(x, 31, DIM); continue; }
    int cx = cw * k + cw / 2; textC(q.sym, cx, 4, 1, AMB); textC(s, cx, 18, fitK(s, 2, cw - 8), WHT); textC(pct(d), cx, 38, 1, c); text3C(T("ZŁ","PLN"), cx, 52, GRY); if (k) for (int y = 4; y < 60; y += 3) px(cw * k, y, DIM); } }
static void goldbar(int x, int y, RGB col) { for (int j = 0; j < 12; j++) rect(x + 8 - lroundf(j * 0.4f), y + j, 32 + lroundf(j * 0.8f), 1, mixc(col, mixc(col, BLK, .45f), j / 12.0f)); rect(x + 12, y + 3, 6, 2, mixc(col, WHT, .6f)); }
static void fGold() { if (!mkt.metN) { noMkt("WYBIERZ METALE","CHOOSE METALS"); return; } if (W > 128) { fMetW(); return; } int n = one() ? 1 : min(mkt.metN, (int)cfg.panels), pages, pg = pageOf(mkt.metN, n, &pages), cw = W / n;
  for (int k = 0; k < n && pg * n + k < mkt.metN; k++) { Quote& q = mkt.met[pg * n + k]; const char* nm; RGB col;
    if (q.sym == "XAU") { nm = T("ZŁOTO","GOLD"); col = RGB{255,205,60}; } else if (q.sym == "XAG") { nm = T("SREBRO","SILVER"); col = RGB{200,205,215}; }
    else if (q.sym == "XPT") { nm = T("PLATYNA","PLATINUM"); col = RGB{170,190,200}; } else if (q.sym == "XPD") { nm = T("PALLAD","PALLADIUM"); col = RGB{190,170,160}; } else { nm = q.sym.c_str(); col = RGB{200,130,90}; }
    int cx = cw * k + cw / 2; goldbar(cx - 24, 6, col); textC(nm, cx, 24, 1, col); String v = q.ok ? nf(q.v, 2) : String("--"); textC(v, cx, 34, fitK(v, 2, cw - 6), WHT);
    bool g = q.sym.length() == 3 && q.sym[0] == 'X'; text3C(String(g ? T("ZŁ/G ","PLN/G ") : "") + pct(q.chg()), cx, 55, q.chg() >= 0 ? GRN : RED); if (k) for (int y = 4; y < 60; y += 3) px(cw * k, y, DIM); }
  pgDots(pages, pg, 62); }
static void fBtc1() { if (!mkt.crN || !mkt.cr[0].ok) { noMkt("KRYPTO · YAHOO FINANCE","CRYPTO · YAHOO FINANCE"); return; } Quote& q = mkt.cr[0]; String nm = q.sym == "BTC" ? "BITCOIN" : q.sym == "ETH" ? "ETHEREUM" : q.sym;
  if (W > 128) { chWide(nm, nf(q.v, q.v > 1000 ? 0 : 2), T("ZŁ","PLN"), pct(q.chg()) + " 24 H", String(T("TYDZIEŃ ","WEEK ")) + pct(mkt.wk), T("30 DNI","30 DAYS"), q.h, q.hn, q.chg() >= 0 ? GRN : RED); return; }
  if (!one() && cfg.panels == 3 && q.hn > 1) { info(nm, GRY, nullptr, nf(q.v, q.v > 1000 ? 0 : 2) + T(" ZŁ"," PLN"), WHT, pct(q.chg()) + " 24 H", q.chg() >= 0 ? GRN : RED, String(T("TYDZIEŃ ","WEEK ")) + pct(mkt.wk), GRY);
    chartF(q.h, q.hn, 4, 10, SPL - 4, 54, q.chg() >= 0 ? GRN : RED); text3C(T("30 DNI","30 D"), SPL / 2, 58, SOFT); return; }
  info(nm, GRY, q.chg() >= 0 ? icChart : icChartR, nf(q.v, q.v > 1000 ? 0 : 2) + T(" ZŁ"," PLN"), WHT, pct(q.chg()) + " 24 H", q.chg() >= 0 ? GRN : RED, String(T("TYDZIEŃ ","WEEK ")) + pct(mkt.wk), GRY); }
static void fWorld() { if (!mkt.wldN) { noMkt("GIEŁDY · YAHOO FINANCE","MARKETS · YAHOO FINANCE"); return; } if (W > 128) { fWorldW(); return; } int rh = 62 / 4; for (int i = 0; i < mkt.wldN; i++) { Quote& q = mkt.wld[i]; int y = 3 + i * rh; RGB c = !q.ok ? GRY : q.chg() >= 0 ? GRN : RED; String p = q.ok ? pct(q.chg()) : String("--"); text3(q.sym, 2, y + 1, WHT); if (one()) text3(p, W - 2 - tw3(p), y + 1, c); else { String v = q.ok ? nf(q.v, 0) : String("--"); text3(v, 78 - tw3(v), y + 1, GRY); text(p, W - 2 - tw(p, 1), y, 1, c); } } }
static void fHeat() { int n = mkt.heatN; if (!n) { noMkt("WIG20 · YAHOO FINANCE","WIG20 · YAHOO FINANCE"); return; } int cols = one() ? 3 : cfg.panels == 2 ? 4 : 6, rows = (12 + cols - 1) / cols, cw = W / cols, ch = H / rows;
  for (int i = 0; i < min(n, cols * rows); i++) { Quote& q = mkt.heat[i]; float v = q.chg(), a = min(1.0f, fabsf(v) / 3); RGB hc = v >= 0 ? GRN : RED, c = !q.ok ? GRY : v >= 0 ? RGB{70,255,110} : RGB{255,95,85};   // ciemne tło, jasny napis, siła zmiany na pasku u dołu
    int x = (i % cols) * cw, y = (i / cols) * ch, cx = x + cw / 2; if (q.ok) rect(x + 1, y + 1, cw - 2, ch - 2, mixc(hc, BLK, .93f - .1f * a)); else rect(x + 1, y + 1, cw - 2, ch - 2, RGB{14,14,18}); String p = q.ok ? pct(v) : String("--");
    if (rows == 2) { textC(q.sym, cx, y + 5, 1, WHT); if (tw(p, 1) <= cw - 3) textC(p, cx, y + 16, 1, c); else text3C(p, cx, y + 17, c); rect(x + 3, y + ch - 5, cw - 6, 2, RGB{34,36,42}); if (q.ok) rect(x + 3, y + ch - 5, max(1, (int)lroundf((cw - 6) * a)), 2, c); }
    else { text3C(q.sym, cx, y + ch / 2 - 5, WHT); text3C(one() ? String(q.ok ? (v >= 0 ? "+" : "-") + nf(fabsf(v), 1) : "--") : p, cx, y + ch / 2 + 2, c); } } }

// ---------- samoloty ----------
static const char* cdir(float b) { static const char* N[] = {"N","NE","E","SE","S","SW","W","NW"}; int i = ((int)lroundf(b / 45)) % 8; return N[i]; }   // kierunki zawsze po angielsku
