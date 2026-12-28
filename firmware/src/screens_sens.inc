// ======================= ekrany z własnych czujników (SHT45, SCD40, BME688, TSL2591, LIS3DH) =======================
static const RGB LIM{160,220,60}, GRID{45,45,52};
static RGB sTc(float v) { return v < 18 ? CY : v < 20 ? RGB{120,220,200} : v <= 24 ? GRN : v <= 26 ? AMB : RED; }
static RGB sHc(float v) { return v < 30 || v > 70 ? RED : v < 40 || v > 60 ? AMB : GRN; }
static RGB sCc(float v) { return v < 800 ? GRN : v < 1200 ? AMB : RED; }
static RGB sIc(float v) { return v < 50 ? GRN : v < 100 ? LIM : v < 150 ? AMB : RED; }
// liczba ze znakiem stopnia bez przeliczania na °F (kąt, różnica temperatur)
static int degW(const String& s, int k) { return tw(s, k) + 5 * k; }
static void degC(const String& s, int cx, int y, int k, RGB c) { int x = cx - degW(s, k) / 2; text(s, x, y, k, c); x += tw(s, k) + k; rect(x + k, y, 2 * k, k, c); rect(x + k, y + 3 * k, 2 * k, k, c); rect(x, y + k, k, 2 * k, c); rect(x + 3 * k, y + k, k, 2 * k, c); }
static String t1(float v, int w, int k) { String s = String(v, 1) + "°"; return tw(s, k) <= w ? s : deg(v); }
static float dewP(float tt, float h) { float g = logf(max(1.0f, h) / 100) + 17.62f * tt / (243.12f + tt); return 243.12f * g / (17.62f - g); }
static float satP(float tt) { return 6.112f * expf(17.62f * tt / (243.12f + tt)); }

// ---------- wszystko naraz ----------
static void hAll() {
  struct Tl { const char* n; String v; RGB c; } T6[6]; int n = 0;
  if (!isnan(sens.t)) T6[n++] = {T("TEMPERATURA","TEMPERATURE"), t1(sens.t, 60, 2), sTc(sens.t)};
  if (!isnan(sens.h)) T6[n++] = {T("WILGOTNOŚĆ","HUMIDITY"), String((int)lroundf(sens.h)) + "%", sHc(sens.h)};
  if (sens.scd && sens.co2 > 0) T6[n++] = {"CO2 PPM", String(sens.co2), sCc(sens.co2)};
  if (sens.iaq >= 0) T6[n++] = {T("POWIETRZE IAQ","AIR IAQ"), String(sens.iaq), sIc(sens.iaq)};
  if (!isnan(sens.press)) T6[n++] = {T("CIŚNIENIE HPA","PRESSURE HPA"), String((int)lroundf(sens.press)), WHT};
  if (!isnan(sens.lux)) T6[n++] = {T("ŚWIATŁO LX","LIGHT LX"), String((int)lroundf(sens.lux)), YEL};
  if (!n) { noSensor("SHT45 / SCD40 / BME688","SHT45 / SCD40 / BME688"); return; }
  int cols = W / 64, per = cols * 2, pages = (n + per - 1) / per, pg = pages > 1 ? (t / 4000) % pages : 0, m = min(per, n - pg * per), rows = m > cols ? 2 : 1;
  for (int i = 0; i < m; i++) { Tl& q = T6[pg * per + i]; int cx = (i % cols) * 64 + 32, y = rows == 1 ? 20 : (i / cols) * 32 + 4; text3C(q.n, cx, y, GRY); textC(q.v, cx, y + 8, fitK(q.v, 2, 62), q.c); }
  if (rows == 2) for (int x = 2; x < W; x += 3) px(x, 31, GRID);
  for (int c = 1; c < cols; c++) for (int y = 3; y < 61; y += 3) px(c * 64, y, GRID);
}

// ---------- wykresy z historii czujników ----------
struct SGraph { float v[120]; int n = 0, hrs = 24; float lo = 0, hi = 0; bool ok = false; uint32_t at = 0; };
static SGraph* sgr[2] = {nullptr, nullptr};   // 0 CO₂, 1 temperatura
static void hGraph(int m, bool has, float cur, const char* nm, const String& big, RGB (*col)(float), float minR, const float* lim, int nl) {
  if (!has) { noSensor(m ? "SHT45 / SCD40" : "SCD40 (CO2)", m ? "SHT45 / SCD40" : "SCD40 (CO2)"); return; }
  if (!sgr[m]) { void* p = ps_malloc(sizeof(SGraph)); if (!p) return; sgr[m] = new (p) SGraph(); } SGraph& g = *sgr[m];
  int x0 = one() ? 3 : 70, x1 = W - 4, y0 = one() ? 29 : 6, y1 = one() ? 54 : 50;
  if (!g.at || millis() - g.at > 15000) { g.at = millis(); g.hrs = histSpan(m); g.n = min(min(120, x1 - x0 + 1), histPoints(g.hrs)); histBins(m, g.hrs, g.v, g.n); g.v[g.n - 1] = cur;
    g.lo = INFINITY; g.hi = -INFINITY; int c = 0; for (int i = 0; i < g.n; i++) if (!isnan(g.v[i])) { c++; g.lo = min(g.lo, g.v[i]); g.hi = max(g.hi, g.v[i]); } g.ok = c >= 3; }
  RGB cc = col(cur); auto fm = [&](float v) { return m ? String(v, 1) + "°" : String((int)lroundf(v)); };
  if (one()) { text3C(nm, 32, 3, GRY); textC(big, 32, 11, fitK(big, 2, 62), cc); }
  else { text3C(nm, 32, 7, GRY); textC(big, 32, 17, fitK(big, 3, 60), cc); if (g.ok) { text3C("MIN " + fm(g.lo), 32, 46, SOFT); text3C(String(T("MAKS ","MAX ")) + fm(g.hi), 32, 54, SOFT); } }
  if (!g.ok) { int c = one() ? 32 : (64 + W) / 2; text3C(T("ZBIERAM DANE","COLLECTING"), c, one() ? 38 : 26, GRY); text3C(T("ZA CHWILĘ WYKRES","CHART IN A MOMENT"), c, one() ? 48 : 36, SOFT); return; }
  float mid = (g.lo + g.hi) / 2, r = max(g.hi - g.lo, minR) * 1.1f, a = mid - r / 2; auto Y = [&](float v) { return y1 - (v - a) / r * (y1 - y0); };
  for (int k = 0; k < nl; k++) { float y = Y(lim[k]); if (y > y0 && y < y1) for (int x = x0; x <= x1; x += 4) rect(x, lroundf(y), 2, 1, mixc(k ? RED : AMB, BLK, .5f)); }
  int pi = -1; for (int i = 0; i < g.n; i++) { if (isnan(g.v[i])) continue; float x = x0 + (float)(x1 - x0) * i / (g.n - 1), y = Y(g.v[i]); RGB c = col(g.v[i]);
    if (pi >= 0) { float px0 = x0 + (float)(x1 - x0) * pi / (g.n - 1), py = Y(g.v[pi]); for (int xx = lroundf(px0); xx <= lroundf(x); xx++) { float yy = py + (y - py) * (xx - px0) / max(1.0f, x - px0); for (int j = lroundf(yy) + 2; j <= y1; j++) if ((xx + j) % 2 == 0) px(xx, j, mixc(c, BLK, .8f)); } line(px0, py, x, y, c); }
    pi = i; }
  if (blink()) rect(x1 - 1, lroundf(Y(cur)) - 1, 3, 3, WHT);
  text3("-" + String(g.hrs) + "H", x0, 57, SOFT); String nw = T("TERAZ","NOW"); text3(nw, x1 - tw3(nw) + 1, 57, SOFT);
}
static void hCo2G() { static const float L[] = {800, 1200}; hGraph(0, sens.scd && sens.co2 > 0, sens.co2, "CO2 PPM", String(sens.co2), sCc, 200, L, 2); }
static void hTempG() { hGraph(1, !isnan(sens.t), sens.t, T("TEMPERATURA","TEMPERATURE"), isnan(sens.t) ? String("") : t1(sens.t, 60, 2), sTc, 2, nullptr, 0); }

// ---------- komfort: ocena temperatury, wilgotności i powietrza ----------
static void hComf() {
  if (isnan(sens.t)) { noSensor("SHT45 / SCD40","SHT45 / SCD40"); return; }
  float p[4] = {0, 0, 0, 0}; p[0] = sens.t < 20 ? (20 - sens.t) * 12 : sens.t > 24 ? (sens.t - 24) * 12 : 0; if (!isnan(sens.h)) p[1] = sens.h < 40 ? (40 - sens.h) * 1.5f : sens.h > 60 ? (sens.h - 60) * 1.5f : 0;
  if (sens.co2 > 800) p[2] = (sens.co2 - 800) / 14.0f; if (sens.iaq > 100) p[3] = (sens.iaq - 100) / 5.0f;
  int k = 0; float sum = 0; for (int i = 0; i < 4; i++) { sum += p[i]; if (p[i] > p[k]) k = i; } int s = constrain((int)lroundf(100 - sum), 0, 100); RGB c = s >= 80 ? GRN : s >= 55 ? AMB : RED;
  String w = p[k] < 5 ? T("W NORMIE","ALL GOOD") : k == 0 ? (sens.t < 20 ? T("ZA CHŁODNO","TOO COLD") : T("ZA CIEPŁO","TOO WARM")) : k == 1 ? (sens.h < 40 ? T("ZA SUCHO","TOO DRY") : T("WILGOTNO","TOO HUMID")) : T("PRZEWIETRZ","VENTILATE");
  int cx = 32, cy = one() ? 18 : 32, r = one() ? 14 : 22; for (int q = 0; q < 2; q++) ring(cx, cy, r - q, c); int e = one() ? 1 : 2; bool shut = t % 4200 < 160;
  for (int d : {-1, 1}) { int ex = cx + d * r / 3, ey = cy - r / 4; if (shut) rect(ex - e, ey, 2 * e + 1, 1, c); else disc(ex, ey, e, c); }
  float b = s >= 80 ? 1 : s >= 55 ? 0 : -1; int mw = r / 2; for (int x = -mw; x <= mw; x++) { float f = (float)x / mw; int y = lroundf(cy + r * 0.42f - b * r * 0.22f * f * f + (b > 0 ? r * .08f : b < 0 ? -r * .02f : 0)); rect(cx + x, y, 1, one() ? 1 : 2, c); }
  if (one()) { textC(String(s) + "%", 32, 37, 1, c); textC(w, 32, 50, 1, WHT); return; }
  int cc = (64 + W) / 2, wd = W - 68; text3C(W > 128 ? T("KOMFORT W POKOJU","ROOM COMFORT") : T("KOMFORT","COMFORT"), cc, 6, GRY); { String v = String(s) + "%"; int q = fitK(v, 3, wd); textC(v, cc, q == 3 ? 17 : 20, q, c); }; textC(w, cc, 48, fitK(w, W > 128 ? 2 : 1, wd), WHT);
}

// ---------- punkt rosy i ryzyko pleśni ----------
// wilgotność przy najzimniejszym miejscu ściany (czynnik fRsi = 0,7 jak w normach budowlanych); od 80 % może rosnąć pleśń
static void hMold() {
  if (isnan(sens.t) || isnan(sens.h)) { noSensor("SHT45 / SCD40","SHT45 / SCD40"); return; }
  float dw = dewP(sens.t, sens.h), ts2 = WX[0].ok ? WX[0].t + 0.7f * (sens.t - WX[0].t) : sens.t - 4; ts2 = min(ts2, sens.t); float rh = constrain(100 * satP(dw) / satP(ts2), 0.0f, 100.0f);
  RGB c = rh < 70 ? GRN : rh < 80 ? AMB : RED; String w = rh < 70 ? T("NISKIE","LOW") : rh < 80 ? T("ŚREDNIE","MEDIUM") : T("WYSOKIE","HIGH"); static const float Z[] = {0, 70, 80, 100}; static const RGB ZC[] = {GRN, AMB, RED};
  if (one()) { text3C(T("PUNKT ROSY","DEW POINT"), 32, 3, GRY); String v = t1(dw, 62, 2); textC(v, 32, 11, 2, CY); text3C(T("RYZYKO PLEŚNI","MOULD RISK"), 32, 31, GRY); textC(w, 32, 39, 1, c); gauge(4, 58, 56, rh, 100, Z, ZC, 3); return; }
  text3C(T("PUNKT ROSY","DEW POINT"), 32, 7, GRY); String v = t1(dw, 60, 2); textC(v, 32, 17, 2, CY); for (int i = 0; i < 5; i++) { float f = fmodf(t / 2600.0f + i * .37f, 1); int x = 12 + i * 10; if (f < .5f) disc(x, 40, f < .25f ? 0 : 1, mixc(BLK, CY, .3f + f)); else { rect(x, 40 + lroundf((f - .5f) * 40), 1, 3, mixc(CY, BLK, (f - .5f) * 1.6f)); } }
  int cc = (64 + W) / 2; text3C(T("RYZYKO PLEŚNI","MOULD RISK"), cc, 7, GRY); textC(w, cc, W > 128 ? 17 : 24, fitK(w, W > 128 ? 3 : 1, W - 68), c); text3C(String(W > 128 ? T("PRZY ŚCIANIE ","AT THE WALL ") : T("ŚCIANA ","WALL ")) + (int)lroundf(rh) + "%", cc, 43, SOFT); gauge(70, 58, W - 76, rh, 100, Z, ZC, 3);
}

// ---------- w domu i na dworze ----------
static void hInOut() {
  if (isnan(sens.t)) { noSensor("SHT45 / SCD40","SHT45 / SCD40"); return; } bool ok = WX[0].ok; float to = WX[0].t, d = sens.t - to; bool F = !strcmp(X()["tUnit"] | "C", "F"); String ds = String(fabsf(d) * (F ? 1.8f : 1), 1);
  String a = t1(sens.t, 60, 2), b = ok ? t1(to, 60, 2) : String("--"); RGB cb = to <= 0 ? RGB{170,215,255} : to < 15 ? CY : to < 25 ? AMB : RED;
  if (one()) { text3C(T("W DOMU","INDOORS"), 32, 5, GRY); textC(a, 32, 13, 2, sTc(sens.t)); for (int x = 4; x < 60; x += 3) px(x, 32, GRID); text3C(T("NA DWORZE","OUTDOORS"), 32, 37, GRY); textC(b, 32, 45, 2, cb); return; }
  text3C(T("W DOMU","INDOORS"), 32, 7, GRY); textC(a, 32, 17, 2, sTc(sens.t)); text3C(T("NA DWORZE","OUTDOORS"), 96, 7, GRY); textC(b, 96, 17, 2, cb); for (int y = 5; y < (W > 128 ? 59 : 34); y += 3) px(64, y, GRID);
  String adv = !ok ? T("BRAK POGODY","NO WEATHER") : to > sens.t && to > 22 ? T("ZAMKNIJ OKNA","CLOSE WINDOWS") : d > 12 ? T("WIETRZ KRÓTKO","AIR BRIEFLY") : T("MOŻNA WIETRZYĆ","OK TO AIR"); RGB ac = !ok ? GRY : to > sens.t && to > 22 ? AMB : GRN;
  if (W > 128) { if (!isnan(sens.h)) text3C(String(T("WILG. ","HUM. ")) + (int)lroundf(sens.h) + "%", 32, 42, SOFT); if (ok) text3C(String(T("WILG. ","HUM. ")) + WX[0].hum + "%", 96, 42, SOFT); for (int y = 5; y < 59; y += 3) px(128, y, GRID);
    text3C(T("RÓŻNICA","DIFFERENCE"), 160, 7, GRY); if (ok) degC(ds, 160, 17, 2, WHT); else textC("--", 160, 17, 2, GRY); text3C(adv, 160, 42, ac); return; }
  for (int x = 4; x < W - 3; x += 3) px(x, 37, GRID); text3C(T("RÓŻNICA","DIFFERENCE"), 32, 47, GRY); if (ok) degC(ds, 96, 42, 1, WHT); text3C(adv, 96, 54, ac);
}

// ---------- poziomica z wbudowanego akcelerometru ----------
static void hLevel() {
  if (!sens.lis || isnan(sens.ax)) { noSensor("LIS3DH","LIS3DH"); return; }
  String u = X()["upAx"] | "y+"; float up = u[0] == 'x' ? sens.ax : u[0] == 'z' ? sens.az : sens.ay, sd = u[0] == 'x' ? sens.ay : sens.ax, fw = u[0] == 'z' ? sens.ay : sens.az; if (up < 0) { up = -up; sd = -sd; }
  static float ro = 0, pi_ = 0; static uint32_t la = 0; float r0 = atan2f(sd, max(up, 0.1f)) * 180 / PI, p0 = atan2f(fw, max(up, 0.1f)) * 180 / PI, k = millis() - la > 1000 ? 1 : 0.15f; la = millis(); ro += (r0 - ro) * k; pi_ += (p0 - pi_) * k;
  if (up < 4) { textC(T("POSTAW PIONOWO","STAND IT UP"), W / 2, one() ? 24 : 22, 1, GRY); return; }
  float v = fabsf(ro); RGB c = v < 0.5f ? GRN : v < 3 ? AMB : RED; String s = String(v, 1), w = v < 0.5f ? T("PROSTO","LEVEL") : T("KRZYWO","TILTED");
  int cx = W / 2, cy = 52, hw = one() ? 23 : 55, rr = 7; for (int x = -hw; x <= hw; x++) { px(cx + x, cy - rr, GRY); px(cx + x, cy + rr, GRY); } for (int a = -90; a <= 90; a += 6) { float q = a * PI / 180; px(cx + hw + cosf(q) * (rr - .3f), cy + sinf(q) * rr, GRY); px(cx - hw - cosf(q) * (rr - .3f), cy + sinf(q) * rr, GRY); }
  int bx = cx + lroundf(constrain(ro / 10, -1.0f, 1.0f) * (hw - 2)); disc(bx, cy, 5, c); px(bx - 2, cy - 3, WHT); px(bx - 1, cy - 3, WHT); for (int d : {-9, 9}) rect(cx + d, cy - rr + 1, 1, 2 * rr - 1, WHT);
  if (one()) { text3C(w, 32, 4, c); degC(s, 32, 16, 2, c); return; }
  int bk = degW(s, 3) <= 62 ? 3 : 2; text3C(T("POZIOMICA","SPIRIT LEVEL"), 32, 7, GRY); textC(w, 32, 20, 1, c); degC(s, 96, bk == 3 ? 9 : 13, bk, c); if (W == 128) return;
  text3C(T("PRZÓD-TYŁ","FRONT-BACK"), 160, 7, GRY); degC(String(fabsf(pi_), 1), 160, 20, 1, WHT);
}
