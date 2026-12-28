// ---------- moduł garażowy: parkowanie i komunikaty (ten sam wygląd co w symulatorze) ----------
static uint32_t garSimT = 0;                       // start symulacji wjazdu (0 = nie trwa)
static float gpDist = 300, gpLat = 0;              // odległość od ściany i przesunięcie w bok [cm]
void garSimStart() { garSimT = millis() | 1; }
static bool gBlink() { return (t / 280) % 2 == 0; }
struct GZone { char k; float rem; RGB col; };      // g = jedź, o = w punkcie STOP, x = za blisko
static GZone gZone() { float rem = gpDist - cfg.garStop; int tol = X()["garTol"] | 5;
  if (rem < -tol) return {'x', rem, gBlink() ? RED : RGB{90,0,0}}; if (rem <= tol) return {'o', rem, GRN};
  return {'g', rem, mixc(YEL, RED, constrain(rem / 200.0f, 0.0f, 1.0f))}; }
static String gLatW() { return gpLat > 8 ? T("< LEWO","< LEFT") : gpLat < -8 ? T("PRAWO >","RIGHT >") : T("PROSTO","STRAIGHT"); }
static void gpNum(int ox, const GZone& z, bool lat) {
  String s = z.k == 'o' ? String("OK") : z.k == 'x' ? "-" + String(min(99, (int)lroundf(-z.rem))) : String(min(999, (int)lroundf(z.rem)));
  textC(s, ox + 32, 4, 3, z.col); textC(z.k == 'o' ? T("IDEALNIE","PERFECT") : z.k == 'x' ? T("ZA BLISKO","TOO CLOSE") : T("CM DO STOP","CM TO STOP"), ox + 32, 30, 1, GRY);
  int f = z.k == 'g' ? constrain((int)lroundf((1 - z.rem / 200) * 9), 0, 9) : 10;
  for (int i = 0; i < 10; i++) rect(ox + 3 + i * 6, 41, 5, 7, i < f ? (z.k == 'x' ? z.col : i == 9 ? GRN : mixc(RED, YEL, i / 8.0f)) : DIM);
  bool l = lat && z.k == 'g' && fabsf(gpLat) > 8; String w = l ? gLatW() : String(z.k == 'o' ? "STOP" : z.k == 'x' ? T("COFNIJ","BACK UP") : z.rem > 100 ? T("JEDŹ","GO") : T("WOLNO","SLOW"));
  textC(w, ox + 32, 54, 1, z.k == 'x' ? z.col : l ? AMB : WHT); }
static void gpCar(int ox, const GZone& z) {
  rect(ox, 0, 64, 2, z.k == 'x' ? z.col : RGB{150,150,150}); for (int y = 2; y < 64; y++) { px(ox + 1, y, RGB{70,70,72}); px(ox + 62, y, RGB{70,70,72}); } for (int x = ox + 4; x < ox + 60; x += 4) rect(x, 10, 2, 1, GRN);
  const int cw = 24, ln = 42; int fy = lroundf(11 + max(-9.0f, z.rem) * 0.25f), cx = ox + 32 + lroundf(gpLat * 0.35f) - cw / 2; RGB b = mixc(z.k == 'x' ? RED : z.col, BLK, .35f), r = mixc(b, BLK, .35f), g{40,55,85};
  for (int a = 0; a < 4; a++) rect(a % 2 ? cx + cw : cx - 2, fy + (a < 2 ? 6 : 29), 2, 8, RGB{95,95,100});
  rect(cx, fy, cw, ln, b); rect(cx + 2, fy, 5, 2, RGB{255,250,200}); rect(cx + cw - 7, fy, 5, 2, RGB{255,250,200}); rect(cx + 3, fy + 9, cw - 6, 6, g); rect(cx + 3, fy + 15, cw - 6, 15, r); rect(cx + 3, fy + 30, cw - 6, 5, g);
  rect(cx, fy + ln - 2, 4, 2, RGB{200,0,0}); rect(cx + cw - 4, fy + ln - 2, 4, 2, RGB{200,0,0});
  if (z.k != 'x' && fabsf(gpLat) > 8 && gBlink()) { int dir = gpLat > 8 ? 1 : -1, x = dir > 0 ? ox + 6 : ox + 57; for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) for (int d = 0; d < 2; d++) { px(x + dir * (i + k * 5 + d), 26 + i, AMB); px(x + dir * (i + k * 5 + d), 38 - i, AMB); } } }
static void gpLight(int ox, const GZone& z) {
  disc(ox + 32, 25, 23, z.col); if (z.k == 'o') textC("STOP", ox + 32, 19, 2, BLK);
  else if (z.k == 'x') { for (int j = 0; j < 12; j++) rect(ox + 32 - (11 - j), 21 + j, 2 * (11 - j) + 1, 1, BLK); rect(ox + 29, 9, 7, 12, BLK); }
  else { for (int j = 0; j < 12; j++) rect(ox + 32 - j, 10 + j, 2 * j + 1, 1, BLK); rect(ox + 29, 22, 7, 12, BLK); }
  bool st = fabsf(gpLat) <= 8; textC(gLatW(), ox + 32, 55, 1, st ? GRY : AMB); }
static void gPark() { GZone z = gZone(); gpNum(0, z, W < 192); if (W >= 128) gpCar(64, z); if (W >= 192) gpLight(128, z); }
// symulacja: 7 s wjazdu od 3 m do punktu STOP, potem 5 s „OK”
static bool garSimStep() { if (!garSimT) return false; float f = (millis() - garSimT) / 7000.0f; if (f > 1.7f) { garSimT = 0; return false; }
  f = min(1.0f, f); float e = 1 - powf(1 - f, 3); gpDist = 300 - (300 - cfg.garStop) * e; gpLat = lroundf(24 * (1 - min(1.0f, f * 1.4f))); return true; }
static void gParkDemo() { float f = (t % 12000) / 7000.0f; f = min(1.0f, f); gpDist = 300 - (300 - cfg.garStop) * (1 - powf(1 - f, 3)); gpLat = lroundf(24 * (1 - min(1.0f, f * 1.4f))); gPark(); }
static void gWarn(int cx, int top, int h, RGB c) { for (int j = 0; j < h; j++) { int w = j * 0.58f; rect(cx - w, top + j, 2 * w + 1, 1, c); } int u = max(1, (int)lroundf(h / 12.0f)); rect(cx - u, top + lroundf(h * .35f), 2 * u + 1, lroundf(h * .35f), BLK); rect(cx - u, top + h - 3 * u - 1, 2 * u + 1, 2 * u, BLK); }
static void gaCo() { if (gBlink()) rect(0, 0, W, H, RGB{90,0,0}); int lim = X()["garCo"] | 60;
  if (one()) { gWarn(32, 3, 22, YEL); textC(T("ALARM CO","CO ALARM"), 32, 31, 1, WHT); textC(T("WYWIETRZ","VENTILATE"), 32, 42, 1, WHT); textC(T("GARAŻ","GARAGE"), 32, 53, 1, WHT); return; }
  gWarn(32, 8, 40, YEL); int c = RF(), w = rwF(); String h = T("ALARM CO","CO ALARM"), a = T("WYWIETRZ GARAŻ","VENTILATE GARAGE"), b = String(T("PONAD ","OVER ")) + lim + " PPM"; textC(h, c, 8, fitK(h, 2, w), WHT); if (tw(a, 1) <= w) textC(a, c, 30, 1, WHT); else text3C(a, c, 31, WHT); textC(b, c, 46, 1, YEL); }
static void gaDoor() { int m = X()["garDoor"] | 15; String a[3] = {T("BRAMA","GATE"), T("OTWARTA","OPEN"), String(m) + " MIN"}; auto dr = [](int x, int y, int w, int h) { RGB g{150,150,150}; rect(x, y, w, 2, g); rect(x, y, 2, h, g); rect(x + w - 2, y, 2, h, g); int c = lroundf((h - 2) * .35f); for (int j = 2; j < 2 + c; j += 3) rect(x + 3, y + j, w - 6, 2, AMB); };
  if (one()) { dr(18, 3, 28, 22); for (int i = 0; i < 3; i++) textC(a[i], 32, 30 + i * 11, 1, i == 1 ? AMB : i ? GRY : WHT); return; } dr(12, 10, 40, 40); for (int i = 0; i < 3; i++) textC(a[i], RF(), 4 + i * 20, fitK(a[i], 2, rwF()), i == 1 ? AMB : WHT); }
static void gaFault() { if (one()) { gWarn(32, 2, 18, AMB); textC(T("AWARIA","FAULT"), 32, 24, 1, AMB); textC(T("CZUJNIK","SENSOR"), 32, 35, 1, WHT); textC("L1", 32, 46, 2, gBlink() ? RED : RGB{110,0,0}); return; }
  gWarn(32, 8, 40, AMB); int c = RF(), w = rwF(); String h = T("AWARIA","FAULT"), u = T("SPRAWDŹ PRZEWÓD","CHECK THE CABLE"); textC(h, c, 6, fitK(h, 2, w), AMB); textC(T("CZUJNIK L1","SENSOR L1"), c, 28, 1, gBlink() ? RED : WHT); if (tw(u, 1) <= w) textC(u, c, 44, 1, GRY); else text3C(u, c, 45, GRY); }
static void gaWork() { rect(0, 0, W, H, RGB{150,148,140}); textC(T("ŚWIATŁO","LIGHT"), W / 2, 6, 1, RGB{60,60,60}); textC(String(30 - (int)(t / 1000 % 31)) + "S", W / 2, 22, one() ? 2 : 3, RGB{20,20,20}); }   // przygaszone – pełna biel to największy pobór prądu
static void gaHello() { int pos = (t / 6) % (W + 60) - 30; for (int x = 0; x < W; x++) { int d = abs(x - pos); if (d < 20) rect(x, 0, 1, H, mixc(BLK, RGB{0,200,120}, 1 - d / 20.0f)); } int k = cfg.panels + 1; textC(T("WITAJ","HELLO"), W / 2, (64 - 7 * k) / 2, k, WHT); }
static void gaBye() { String s = T("SZEROKIEJ DROGI","HAVE A SAFE TRIP"); int w = tw(s, 2); bool ice = wx.ok && wx.t <= 1; text(s, W - (int)(t / 28 % (w + W)), 6, 2, WHT); textC(wx.ok ? deg(wx.t) + "C" : String("--"), W / 2, 26, 2, CY); if (ice) textC(one() ? T("ŚLISKO","ICY") : T("UWAGA ŚLISKO","ICY ROADS"), W / 2, 52, 1, gBlink() ? AMB : RGB{120,80,0}); }
static void gStats() { text(T("PARKOWANIA","PARKING"), 2, 2, 1, GRY); String p = T("PRZYKŁAD","EXAMPLE"); if (!one()) text(p, W - tw(p, 1) - 2, 2, 1, AMB); String s = one() ? T("ŚR 1.8 CM","AVG 1.8 CM") : T("ŚREDNIO 1.8 CM","AVERAGE 1.8 CM"); textC(s, W / 2, 13, fitK(s, 2, W - 4), GRN);
  int n = (W - 4) / 3; rect(0, 47, W, 1, DIM); for (int i = 0; i < n; i++) { int d = lroundf(sinf(i * 1.7f) * 4 + sinf(i * .37f) * 3), a = abs(d), h = constrain(a * 2, 1, 14); RGB c = a <= 3 ? GRN : a <= 6 ? AMB : RED; if (d > 0) rect(2 + i * 3, 47 - h, 2, h, c); else rect(2 + i * 3, 48, 2, h, c); } }
// ---------- Internet (ping) ----------
static void sPing() {
  auto col = [](int ms) { return ms < 0 ? RED : ms < 60 ? GRN : ms < 150 ? AMB : RED; }; auto val = [](const PingH& p) { return !p.at ? String("...") : p.ms < 0 ? String(T("BRAK","NONE")) : String(p.ms) + " MS"; };
  const char* sw = X()["pingShow"] | "name"; bool both = !strcmp(sw, "both"), adr = !strcmp(sw, "addr"); auto nm = [&](const PingH& p) { return p.name.length() && !adr ? p.name : p.host; };
  if (!pngN) { textC("PING", W / 2, 20, 2, GRY); textC(T("SPRAWDZAM","CHECKING"), W / 2, 42, 1, WHT); return; }
  if (pngN == 1) { const PingH& p = PNG[0]; RGB c = p.at ? col(p.ms) : GRY; textC("PING", W / 2, 3, 1, GRY); textC(val(p), W / 2, 17, one() ? 1 : 3, c); String h = nm(p); bool two = both && p.name.length(); int yy = two ? 44 : 50; if (tw(h, 1) <= W - 4) textC(h, W / 2, yy, 1, WHT); else text3C(h, W / 2, yy + 1, WHT); if (two) text3C(p.host, W / 2, 56, GRY); return; }
  int per = one() ? 2 : 4, pg = (t / 3000) % ((pngN + per - 1) / per), a = pg * per, n = min(per, pngN - a), rh = one() ? 30 : 64 / n;
  for (int i = 0; i < n; i++) { const PingH& p = PNG[a + i]; int y = i * rh; RGB c = p.at ? col(p.ms) : GRY; String v = val(p);
    if (one()) { text3C(nm(p).substring(0, 15), 32, y + 4, WHT); textC(v, 32, y + 14, 1, c); }
    else { int ty = y + (rh - 7) / 2; String h = nm(p); bool two = both && p.name.length(); int hy = two ? y + (rh - 13) / 2 : ty; if (tw(h, 1) <= W - 66) text(h, 4, hy, 1, WHT); else text3(h.substring(0, (W - 66) / 4), 4, hy + 1, WHT); if (two) text3(p.host.substring(0, (W - 66) / 4), 4, hy + 8, GRY); text(v, W - tw(v, 1) - 24, ty, 1, c);
      int b = !p.at || p.ms < 0 ? 0 : p.ms < 60 ? 3 : p.ms < 150 ? 2 : 1; for (int k = 0; k < 3; k++) rect(W - 18 + k * 5, y + rh / 2 + 2 - k * 3, 3, k * 3 + 3, k < b ? c : DIM); }
    if (i) for (int x = 4; x < W - 4; x += 3) px(x, y, DIM); } }
