// ======================= Czujnik obecności: radar z góry, ruch w strefach, dzień i tydzień przy biurku =======================
static const RGB PRC{128,130,142};   // bezruch
static String hmin_(int m) { return m >= 60 ? String(m / 60) + "H " + pad2(m % 60) + "M" : String(m) + " MIN"; }
static bool ldMiss() { if (sens.ldOk) return false; noSensor("LD2410C (UART)", "LD2410C (UART)"); return true; }
static String mts(int cm) { return nf(cm / 100.0f, 2) + " M"; }
static float ldS() { return (X()["ldRes"] | 0) ? .2f : .75f; }   // szerokość strefy radaru
static float ldG() { if (X()["ldRes"] | 0) return X()["ldGateF"] | 1.6f; float g = X()["ldGate"] | 3.0f; return g < 1 ? 3 : g; }
// widok z góry: radar zna odległość, ale nie stronę, więc zaznacza łuk
static void hPFan() {
  if (ldMiss()) return; float g = ldG(); bool p = sens.ldState != 0, mv = sens.ldState & 1; int R = W > 128 ? 58 : W > 64 ? 46 : 35, cx = W > 128 ? 56 : W > 64 ? 40 : 32, cy = W > 64 ? 61 : 46; RGB c = mv ? AMB : PRC;
  static float sd = 0; float d = min(g, sens.ldDist / 100.0f); sd = p ? (sd > 0 ? sd + (d - sd) * .15f : d) : 0;
  for (int y = cy - R; y <= cy; y++) for (int x = max(0, cx - R); x <= min(W - 1, cx + R); x++) { float dx = x - cx, dy = cy - y, r = sqrtf(dx * dx + dy * dy); if (r > R + .5f || r < 4 || fabsf(dx) > dy * 1.732f + .5f) continue; float m = r / R * g; bool edge = fabsf(fabsf(dx) - dy * 1.732f) < 1.0f || r > R - .5f;
    if (p && fabsf(m - sd) * R / g < (W > 64 ? 2.2f : 1.6f)) px(x, y, c); else if (edge) px(x, y, RGB{84,88,102}); else if (fabsf(m - roundf(m)) * R / g < .5f && roundf(m) > 0 && (x + y) % 2) px(x, y, RGB{58,62,76}); }
  rect(cx - 3, cy, 7, 2, WHT); if (W <= 64) { text3C(p ? mts(sens.ldDist) : String(T("PUSTO","EMPTY")), 32, 2, p ? WHT : GRY); text3C(p ? (mv ? T("RUCH","MOVING") : T("BEZRUCH","STILL")) : "", 32, 55, c); return; }
  int x0 = W > 128 ? 124 : 86, w = W - x0 - 2; text3(p ? T("KTOŚ JEST","SOMEONE") : T("NIKOGO","NOBODY"), x0, 6, p ? GRN : GRY); if (!p) { text(T("PUSTO","EMPTY"), x0, 22, fitK(T("PUSTO","EMPTY"), 2, w), GRY); return; }
  String s = nf(sens.ldDist / 100.0f, W > 128 ? 2 : 1); int k = fitK(s, 3, w - 8); text(s, x0, 17, k, WHT); text3("M", x0 + tw(s, k) + 2, 17 + 7 * k - 5, GRY); text3(mv ? T("RUCH","MOVING") : T("BEZRUCH","STILL"), x0, 45, c); int e = mv ? sens.ldMove : sens.ldStill; rect(x0, 54, w - 4, 3, SLOT); rect(x0, 54, (w - 4) * min(100, e) / 100, 3, c); }
// siła odbicia w strefach co 0,75 m albo 0,2 m; próg = czułość z ustawień
static void hPZone() {
  if (ldMiss()) return; ldWatch(); float g = ldG(); int act = constrain((int)roundf(g / ldS()), 1, 9), n = act, cw = (W - 2) / n, x0 = (W - cw * n) / 2, yb = 54, h = W > 64 ? 38 : 40; static float a[9], b[9]; bool p = sens.ldState != 0;
  text3(W > 64 ? T("RUCH W STREFACH","MOVEMENT BY ZONE") : T("STREFY","ZONES"), 2, 2, GRY); String s = p ? mts(sens.ldDist) : String(T("PUSTO","EMPTY")); text3(s, W - 2 - tw3(s), 2, p ? WHT : GRY);
  for (int i = 0; i < n; i++) { int x = x0 + i * cw, bw = max(1, (cw - 4) / 2); bool in = i < act; a[i] += (min((int)ldGM[i], 100) - a[i]) * .2f; b[i] += (min((int)ldGS[i], 100) - b[i]) * .2f; int hm = lroundf(a[i] * h / 100), hs = lroundf(b[i] * h / 100); RGB cm = in ? AMB : RGB{70,54,0}, cs = in ? PRC : RGB{44,45,52};
    rect(x + 1, yb - hm, bw, hm, cm); rect(x + 2 + bw, yb - hs, bw, hs, cs); if (in) { int tm_ = ldThr(i, true), ts_ = ldThr(i, false); for (int q = 0; q < bw; q += 2) { px(x + 1 + q, yb - tm_ * h / 100, WHT); if (i > 1) px(x + 2 + bw + q, yb - ts_ * h / 100, WHT); } }
    rect(x + 1, yb, cw - 2, 1, RGB{70,74,88}); String l = nf(i * ldS(), ldS() < .5f ? (i % 5 ? 1 : 0) : i % 4 ? 1 : 0); if (cw >= 12 || i % 2 == 0) text3(l, x + 1, 58, in ? GRY : SOFT); }
  if (W > 128) { int x = 74; rect(x, 2, 4, 4, AMB); text3(T("RUCH","MOVE"), x + 6, 2, GRY); x += 28; rect(x, 2, 4, 4, PRC); text3(T("BEZRUCH","STILL"), x + 6, 2, GRY); } }
static bool pNone(const PresDay& d) { if (!sens.mot) { noSensor("LD2410C / PIR", "LD2410C / PIR"); return true; } if (!d.any) { eF = true; info(T("OBECNOŚĆ","PRESENCE"), GRY, nullptr, "--", GRY, T("ZBIERAM DANE","COLLECTING DATA"), WHT, "", GRY); return true; } return false; }
static const PresDay& pDay(int i) { static PresDay D[7]; static uint32_t at = 0; if (!at || millis() - at > 20000) { at = millis() | 1; for (int k = 0; k < 7; k++) D[k] = presDay(k); } return D[i]; }
static void hPDay() {
  const PresDay& d = pDay(0); if (pNone(d)) return; static uint8_t B[180]; static uint32_t at = 0; static int bw_ = 0; int n = W > 128 ? 180 : W > 64 ? 120 : 60, st = 1440 / n, x0 = (W - n) / 2, y = 44, h = 9; if (!at || bw_ != n || millis() - at > 20000) { at = millis() | 1; bw_ = n; presBand(0, st, B, n); }
  for (int i = 0; i < n; i++) if (B[i]) rect(x0 + i, B[i] == 1 ? y + h / 2 : y, 1, B[i] == 1 ? 1 : h, B[i] == 3 ? AMB : B[i] == 2 ? PRC : RGB{70,74,88}); int nw = (now.tm_hour * 60 + now.tm_min) / st; for (int i = nw + 1; i < n; i += 3) px(x0 + i, y + h / 2, RGB{48,50,60}); rect(x0 + nw, y - 2, 1, h + 4, WHT);
  for (int k = 0; k <= 24; k += W > 64 ? 6 : 12) { String s = String(k); int x = x0 + k * 60 / st; text3(s, constrain(x - tw3(s) / 2, 0, W - tw3(s)), 58, GRY); }
  String t1 = hmin_(d.min); if (W <= 64) { text3C(T("PRZY BIURKU","AT THE DESK"), 32, 3, GRY); textC(t1, 32, 14, fitK(t1, 2, 62), WHT); text3C(String(T("PRZERWY ","BREAKS ")) + d.breaks, 32, 34, GRY); return; }
  int cw = W > 128 ? 104 : 74; text3(T("DZIŚ PRZY BIURKU","AT THE DESK TODAY"), 5, 3, GRY); int k = fitK(t1, W > 128 ? 3 : 2, cw); text(t1, 5, k == 3 ? 13 : 17, k, WHT); int x = W > 128 ? 124 : 84;
  text3(T("PRZERWY","BREAKS"), x, 3, GRY); text(String(d.breaks), x, 10, 1, WHT); text3(T("NAJDŁUŻEJ","LONGEST"), x, 22, GRY); String l = hmin_(d.longest); if (tw(l, 1) <= W - x - 2) text(l, x, 29, 1, d.longest >= 90 ? AMB : WHT); else text3(l, x, 30, d.longest >= 90 ? AMB : WHT); }
static void hPWeek() {
  bool any = false; int mx = 240, sum = 0, cnt = 0; for (int i = 0; i < 7; i++) { const PresDay& q = pDay(i); if (q.any) { any = true; mx = max(mx, q.min); if (i && q.min) { sum += q.min; cnt++; } } } { PresDay z; z.any = any; if (pNone(z)) return; }
  bool wide = W > 128; int xr = wide ? 132 : W, cw = (xr - 4) / 7, yb = 53, h = 36; for (int i = 0; i < 7; i++) { int ago = 6 - i, wd = (now.tm_wday + 7 - ago) % 7, x = 2 + i * cw, cx = x + cw / 2; const PresDay& q = pDay(ago); int v = q.min * h / mx; bool td = !ago; if (q.any && v) rect(x + 1, yb - v, cw - 2, v, td ? AMB : PRC); else rect(x + 1, yb - 1, cw - 2, 1, RGB{70,74,88});
    if (v && cw >= 14) text3C(q.min >= 600 ? String((q.min + 30) / 60) : nf(q.min / 60.0f, 1), cx, max(8, yb - v - 7), td ? AMB : WHT); String l = DS(wd); text3C(cw >= 10 ? l : l.substring(0, (uint8_t)l[0] >= 0xC0 ? 2 : 1), cx, 57, wd % 6 ? (td ? AMB : GRY) : WK); }
  text3(wide ? T("GODZINY PRZY BIURKU","HOURS AT THE DESK") : T("GODZINY","HOURS"), 2, 1, GRY); if (!wide) return; int x = 138; for (int y = 4; y < 60; y += 3) px(133, y, RGB{70,74,88}); String a = hmin_(pDay(0).min), b = cnt ? hmin_(sum / cnt) : String("--");
  text3(T("DZIŚ","TODAY"), x, 8, GRY); text(a, x, 16, 1, AMB); text3(T("ŚREDNIO","AVERAGE"), x, 34, GRY); text(b, x, 42, 1, WHT); }
