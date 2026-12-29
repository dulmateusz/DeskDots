// ======================= port z symulatora 26.001512: tapety, zegary, data, garaż, odliczanie, sieć =======================
// (dołączane do screens.cpp przed tablicą SCREENS – korzysta z jego funkcji pomocniczych)
static const RGB LY{242,184,0}, LG{138,138,138};
static String fit3(String s, int w) { while (s.length() && tw3(s) > w) { int sp = s.lastIndexOf(' '); s = sp > 0 ? s.substring(0, sp) : s.substring(0, s.length() - 1); s.trim(); } return s; }
// wspólny układ: ikona po lewej, tytuł / duża wartość / dwie linie po prawej
// trzy panele: poświata w kolorze treści, ikona na całą wysokość, liczba tak duża, jak się da, linie pod nią i pasek przez całą szerokość
static void glow(int x0, int x1, RGB c, float f) { f *= .62f; for (int y = 20; y < H; y++) { float q = (y - 20) / 43.0f; RGB g = mixc(BLK, c, f * q * q); for (int x = x0; x < x1; x++) px(x, y, g); } }
static bool isUnit(const String& u) { if (!u.length() || tw3(u) > 23) return false; for (size_t i = 0; i < u.length(); i++) if (isdigit(u[i])) return false; return true; }
static int twN(const String& s, int k) { int n = tw(s, k); for (int i = 1; i + 1 < (int)s.length(); i++) if (s[i] == ' ' && isdigit(s[i - 1]) && isdigit(s[i + 1])) n -= 3 * k; return n; }
static void textN(const String& s, int x, int y, int k, RGB c) { int a = 0, L = s.length(); for (int i = 1; i <= L; i++) if (i == L || (s[i] == ' ' && i + 1 < L && isdigit(s[i - 1]) && isdigit(s[i + 1]))) { String p = s.substring(a, i); text(p, x, y, k, c); x += tw(p, k) + 4 * k; a = i + 1; } }   // „12 480” z węższym odstępem
static int iconBig(IconFn icon, int cy, int maxW, int maxH, int cxv) {   // rysuje ikonę powiększoną do miejsca, zwraca zajętą szerokość
  if (!icon) return 0; static RGB* B = nullptr; if (!B) B = psArr<RGB>(64 * 64); static uint8_t* bg = nullptr; if (!bg) bg = psArr<uint8_t>(64 * 64 * 3); for (int y = 0; y < 64; y++) memcpy(bg + y * 192, fb + y * W * 3, 192); for (int y = 0; y < 64; y++) memset(fb + y * W * 3, 0, 192);
  icon(32, 32); int x0 = 64, x1 = -1, y0 = 64, y1 = -1; for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { uint8_t* p = fb + (y * W + x) * 3; B[y * 64 + x] = RGB{p[0], p[1], p[2]}; if (p[0] | p[1] | p[2]) { x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); } }
  for (int y = 0; y < 64; y++) memcpy(fb + y * W * 3, bg + y * 192, 192); if (x1 < 0) return 0; int w = x1 - x0 + 1, h = y1 - y0 + 1, k = max(1, min(4, min(maxW / w, maxH / h))), ox = cxv < 0 ? 3 : cxv - w * k / 2, oy = cy - h * k / 2;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { RGB c = B[y * 64 + x]; if (c.r | c.g | c.b) rect(ox + (x - x0) * k, oy + (y - y0) * k, k, k, c); } return w * k + 3; }
static void infoW(const String& title, RGB tc, IconFn icon, const String& big, RGB bc, const String& l1, RGB c1, const String& l2, RGB c2, float bar) {
  if (c2.r == DIM.r && c2.g == DIM.g && c2.b == DIM.b) c2 = SOFT; RGB gl = bc.r > 200 && bc.g > 200 && bc.b > 200 ? (tc.r > 150 || tc.b > 150 ? tc : RGB{70,110,170}) : bc; glow(0, W, gl); bool b = bar >= 0; int bot = b ? 57 : 62;
  String v = big, u; int sp = big.lastIndexOf(' '); if (sp > 0 && isUnit(big.substring(sp + 1)) && isdigit(big[sp - 1])) { u = big.substring(sp + 1); v = big.substring(0, sp); }   // „175 DNI” = duża liczba i mniejsza jednostka
  int iw = iconBig(icon, b ? 28 : 31, 38, 38), x0 = iw ? iw + 9 : 6, w = W - x0 - 4; bool two = l1.length() && l2.length(), same = two && tw3(l1) + tw3(l2) + 10 <= w; int rows = (l1.length() ? 1 : 0) + (l2.length() ? 1 : 0) - (same ? 1 : 0);
  int yT = 3, yB = title.length() ? 13 : 5, yL = bot - 6 - (rows == 2 ? 8 : 0), room = yL - yB - 3; if (!rows) room = bot - yB; int uw = u.length() ? tw(u, 2) + 5 : 0, k = 1; for (int q = 3; q > 1; q--) if (twN(v, q) + uw <= w && 7 * q <= room) { k = q; break; }
  if (u.length() && k < 3) { v = big; u = ""; uw = 0; k = 1; for (int q = 3; q > 1; q--) if (twN(v, q) <= w && 7 * q <= room) { k = q; break; } }
  if (title.length()) { textL(title, w, x0, yT, tc); } int y = yB + (room - 7 * k) / 2; if (twN(v, k) <= w) textN(v, x0, y, k, bc); else textL(v, w, x0, y, bc);
  if (u.length()) text(u, x0 + twN(v, k) + 5, y + 7 * k - 14, 2, mixc(bc, BLK, .35f));
  if (l1.length()) text3L(l1, same ? tw3(l1) : w, x0, yL, c1); if (l2.length()) { if (same) text3(l2, W - 4 - tw3(l2), yL, c2); else text3L(l2, w, x0, l1.length() ? yL + 8 : yL, c2); }
  if (b) { rect(0, 60, W, 3, RGB{34,34,40}); rect(0, 60, lroundf(W * constrain(bar, 0.0f, 1.0f)), 3, bc); } }
static void info(const String& title, RGB tc, IconFn icon, const String& big, RGB bc, const String& l1, RGB c1, const String& l2, RGB c2, float bar = -1) {
  // blok treści wyśrodkowany w pionie (tytuł, duża wartość, dwie linie, pasek) – jak w symulatorze
  if (W > 128) { infoW(title, tc, icon, big, bc, l1, c1, l2, c2, bar); return; }
  bool o = one(); int c = o ? 32 : RF(), w = o ? 62 : rwF(), k = fitK(big, o ? 2 : (W > 128 ? 3 : 2), w); if (c2.r == DIM.r && c2.g == DIM.g && c2.b == DIM.b) c2 = SOFT;
  int h = (title.length() ? 5 + (o ? 5 : 6) : 0) + 7 * k + (l1.length() ? (o ? 6 : 7) + 5 : 0) + (l2.length() ? 4 + 5 : 0) + (bar >= 0 ? 5 + 3 : 0), y = max(1, (H - h) / 2);
  if (!o && icon) icon(32, 32);
  if (title.length()) { text3CW(title, w, c, y, tc); y += 5 + (o ? 5 : 6); }
  textC(big, c, y, k, bc); y += 7 * k;
  if (l1.length()) { y += o ? 6 : 7; text3CW(l1, w, c, y, c1); y += 5; }
  if (l2.length()) { y += 4; text3CW(l2, w, c, y, c2); y += 5; }
  if (bar >= 0) { y += 5; rect(c - w / 2, y, w, 3, DIM); rect(c - w / 2, y, (int)(w * bar), 3, bc); } }
// ikony czujników do wspólnego wzoru (rysowane małe, powiększane do miejsca)
static void icThermo(int cx, int cy) { rect(cx - 2, cy - 9, 5, 14, GRY); rect(cx - 1, cy - 8, 3, 13, BLK); rect(cx, cy - 3, 1, 9, RGB{255,90,50}); disc(cx, cy + 7, 3, GRY); disc(cx, cy + 7, 2, RGB{255,90,50}); }
static void icDropI(int cx, int cy) { for (int j = 0; j < 7; j++) rect(cx - j * 5 / 7, cy - 9 + j, 2 * (j * 5 / 7) + 1, 1, CY); disc(cx, cy + 2, 6, CY); rect(cx - 4, cy + 1, 1, 3, WHT); }
static void icAirI(int cx, int cy) { static const int O[] = {0, 1, 1, 0, -1, -1}; for (int k = 0; k < 3; k++) for (int x = 0; x < 18; x++) rect(cx - 9 + x, cy - 6 + k * 6 + O[(x + (int)(t / 180)) % 6], 1, 2, k == 1 ? RGB{120,150,170} : RGB{90,200,220}); }
static void icManI(int cx, int cy) { RGB c = sens.present ? GRN : RGB{110,110,120}; disc(cx, cy - 6, 3, c); for (int j = 0; j < 9; j++) rect(cx - min(7, 3 + j), cy - 1 + j, 2 * min(7, 3 + j) + 1, 1, c); }
// ikony
static void icCar(int cx, int cy) { RGB c{200,200,210}; rect(cx - 12, cy - 1, 24, 7, c); rect(cx - 7, cy - 6, 14, 6, c); rect(cx - 5, cy - 5, 4, 4, BLK); rect(cx + 1, cy - 5, 4, 4, BLK); disc(cx - 7, cy + 6, 3, RGB{60,60,66}); disc(cx + 7, cy + 6, 3, RGB{60,60,66}); px(cx + 11, cy + 1, YEL); px(cx - 12, cy + 1, RED); }
static void icCarOff(int cx, int cy) { RGB c{60,60,66}; rect(cx - 12, cy - 1, 24, 7, c); rect(cx - 7, cy - 6, 14, 6, c); }
static void icGate(int cx, int cy) { RGB c{160,160,170}; rect(cx - 12, cy - 9, 24, 2, c); for (int i = 0; i < 6; i++) rect(cx - 11 + i * 4, cy - 7, 2, 16, c); }
static void icPark(int cx, int cy) { rect(cx - 9, cy - 9, 18, 18, RGB{60,120,230}); text("P", cx - 2, cy - 3, 1, WHT); }
static void icRuler(int cx, int cy) { rect(cx - 12, cy - 3, 24, 6, AMB); for (int i = 0; i < 12; i++) rect(cx - 11 + i * 2, cy - 3, 1, i % 2 ? 2 : 4, BLK); }
static void icBulb(int cx, int cy) { disc(cx, cy - 2, 6, YEL); rect(cx - 3, cy + 4, 6, 4, GRY); }
static void icDrop(int cx, int cy) { for (int j = 0; j < 12; j++) { int w = (int)roundf(j < 5 ? j * 1.4f : 7 - abs(j - 8) * 0.6f) * 2; rect(cx - (w >> 1), cy - 8 + j, max(1, w), 1, CY); } disc(cx, cy + 3, 5, CY); }
static void icBike(int cx, int cy) { disc(cx - 7, cy + 3, 5, CY); disc(cx - 7, cy + 3, 3, BLK); disc(cx + 7, cy + 3, 5, CY); disc(cx + 7, cy + 3, 3, BLK); line(cx - 7, cy + 3, cx - 1, cy - 4, CY); line(cx - 1, cy - 4, cx + 7, cy + 3, CY); line(cx - 1, cy - 4, cx + 4, cy - 4, CY); }
static void icShield(int cx, int cy) { for (int j = 0; j < 16; j++) { int w = j < 10 ? 14 : 14 - (int)((j - 10) * 2.3f); rect(cx - w / 2, cy - 8 + j, w, 1, GRN); } }
static void icWifi(int cx, int cy) { for (int r = 3; r <= 11; r += 4) for (float a = -0.8f; a <= 0.8f; a += 0.08f) px(cx + (int)roundf(sinf(a) * r), cy + 4 - (int)roundf(cosf(a) * r), CY); disc(cx, cy + 5, 1, CY); }
static void icClock(int cx, int cy) { disc(cx, cy, 9, WHT); disc(cx, cy, 7, BLK); line(cx, cy, cx, cy - 5, WHT); line(cx, cy, cx + 4, cy, WHT); }
static void icChip(int cx, int cy) { rect(cx - 10, cy - 6, 20, 12, GRN); for (int i = 0; i < 5; i++) { rect(cx - 9 + i * 4, cy - 9, 2, 3, GRY); rect(cx - 9 + i * 4, cy + 6, 2, 3, GRY); } }
static void icCal(int cx, int cy) { rect(cx - 9, cy - 8, 18, 17, WHT); rect(cx - 9, cy - 8, 18, 5, RED); text3(pad2(now.tm_mday), cx - 4, cy - 1, BLK); }
static void icSun(int cx, int cy) { sunI(cx, cy, 6); }

// ---------- tapety (16) ----------
static void logoDots(int cx, int cy, int r, int n = 6) { int g = r * 2 + max(2, (int)roundf(r * 0.8f)); for (int i = 0; i < 6; i++) { int c = i % 3, rw = i / 3; disc(cx + (c - 1) * g, cy + (int)roundf((rw - 0.5f) * g), r, i < n ? (i % 2 == 0 ? LY : LG) : RGB{30,30,32}); } }
static void logoSmall() { rect(W / 2 - 24, H / 2 - 6, 48, 12, BLK); textC("DESKDOTS", W / 2, H / 2 - 3, 1, WHT); }
static void wLogo() { if (one()) { logoDots(32, 24, 5); textC("DESKDOTS", 32, 46, 1, WHT); return; } int k = W > 128 ? 2 : 1, c = RF(); logoDots(24, 32, W > 128 ? 6 : 5);
  textC("DESKDOTS", c, 32 - (7 * k) / 2 - 4, k, WHT); if (k == 2) textC("BY MOWMIMEJT", c, 32 + 7 + 2, 1, GRY); else text3C("BY MOWMIMEJT", c, 32 + 4 + 2, GRY); }
static void wGrid() { float ph = t / 1600.0f; for (int y = 0; y < 8; y++) for (int x = 0; x < W / 8; x++) { float v = 0.5f + 0.5f * sinf(ph + x * 0.35f - y * 0.5f); disc(x * 8 + 4, y * 8 + 4, v > 0.75f ? 2 : 1, mixc(BLK, (x + y) % 2 == 0 ? LY : LG, 0.25f + 0.75f * v)); } rect(W / 2 - 28, 20, 56, 24, BLK); textC("DESKDOTS", W / 2, 29, 1, WHT); }
static void wPulse() { int cx = W / 2, cy = 32; float ph = (t % 2400) / 2400.0f; for (int k = 0; k < 3; k++) { float f = fmodf(ph + k / 3.0f, 1), r = f * max(W, 64) * 0.6f;
    for (int a = 0; a < 360; a += 4) { float q = a * PI / 180; int x = cx + cosf(q) * r, y = cy + sinf(q) * r; if (((x + y) / 3) % 2 == 0) px(x, y, mixc(BLK, k % 2 ? LG : LY, 1 - f)); } }
  rect(cx - 20, cy - 12, 40, 24, BLK); logoDots(cx, cy, 4); }
static void wRainLogo() { float ph = (t % 6000) / 6000.0f; int cx = W / 2, cy = 30, r = one() ? 5 : 6, g = r * 2 + 4;
  for (int i = 0; i < 6; i++) { int c = i % 3, rw = i / 3, tx = cx + (c - 1) * g, ty = (int)roundf(cy + (rw - 0.5f) * g); float f = min(1.0f, max(0.0f, (ph - i / 10.0f) * 8));
    if (ph > 0.85f) disc(tx, ty, r, mixc(BLK, i % 2 == 0 ? LY : LG, 1 - (ph - 0.85f) / 0.15f)); else disc(tx, (int)roundf(-8 + (ty + 8) * f), r, i % 2 == 0 ? LY : LG); }
  for (int i = 0; i < cfg.panels * 8; i++) { int x = (i * 41) % W, y = (i * 17 + t / 35) % H; if (abs(x - cx) > 3 * g) px(x, y, i % 2 ? RGB{60,50,10} : RGB{45,45,45}); } }
static void wBorder() { int per = 2 * (W + H) - 4, pos = t / 60; for (int i = 0; i < per; i += 3) { bool on = ((i / 3 + pos) % 4) < 2; int x, y;
    if (i < W) { x = i; y = 0; } else if (i < W + H - 1) { x = W - 1; y = i - W + 1; } else if (i < 2 * W + H - 2) { x = W - 1 - (i - W - H + 2); y = H - 1; } else { x = 0; y = H - 1 - (i - 2 * W - H + 3); }
    px(x, y, on ? ((i / 3) % 2 ? LG : LY) : RGB{30,30,32}); }
  int k = one() ? 1 : W > 128 ? 3 : 2; textC("DESKDOTS", W / 2, 32 - (7 * k) / 2 - (one() ? 4 : 0), k, WHT); if (one()) logoDots(32, 46, 2); }
static float hh(int i) { float v = sinf(i * 12.9898f + 78.233f) * 43758.5453f; return v - floorf(v); }
static inline void pxf(float x, float y, RGB c) { px((int)lroundf(x), (int)lroundf(y), c); }
static const RGB OR{240,130,20}, OR2{150,40,0};
// tapety: tylko barwy logo (żółty, szary, biel), zawsze z logo albo napisem DESKDOTS
static uint8_t* wmM = nullptr; static int wmK = 0, wmX = 0, wmY = 0, wmW = 0;
static bool wmLoad(int k) {   // maska napisu na środku ekranu: 1 = piksel litery
  if (!wmM) wmM = psArr<uint8_t>(192 * 64); static int lk = 0, lw = 0; wmK = k; wmW = tw("DESKDOTS", k); wmX = (W - wmW) / 2; wmY = 32 - 7 * k / 2; if (lk == k && lw == W) return true; lk = k; lw = W;
  gClear(); text("DESKDOTS", wmX, wmY, k, WHT); for (int i = 0; i < W * H; i++) wmM[i] = fb[i * 3] ? 1 : 0; gClear(); return true; }
static int wmBig() { return W > 128 ? 3 : W > 64 ? 2 : 1; }
// gwiazdozbiór: migoczące kropki, logo łączone linią
static void wNight() { for (int i = 0; i < cfg.panels * 24; i++) { float q = max(0.0f, sinf(t / (600.0f + hh(i + 9) * 900) + i * 1.7f)); pxf(hh(i) * W, hh(i + 50) * H, mixc(BLK, i % 3 == 0 ? LY : i % 3 == 1 ? LG : WHT, .12f + .7f * q * q)); }
  int cx = W / 2, g = one() ? 18 : 34, gy = 26; static const int8_t O[7] = {0, 1, 2, 5, 4, 3, 0}; float ph = (t % 9000) / 9000.0f * 8.4f; auto P = [&](int i, float& x, float& y) { x = cx + (i % 3 - 1) * g; y = 32 + (i / 3 ? gy : -gy) / 2.0f; }; rect(cx - g - 7, 32 - gy / 2 - 7, 2 * g + 15, gy + 15, BLK);
  for (int k = 0; k < 6; k++) { float f = constrain(ph - k, 0.0f, 1.0f), x0, y0, x1, y1; P(O[k], x0, y0); P(O[k + 1], x1, y1); int n = 40; for (int j = 0; j <= n * f; j++) if (j % 2 == 0) pxf(x0 + (x1 - x0) * j / n, y0 + (y1 - y0) * j / n, RGB{90, 84, 60}); }
  for (int k = 0; k < 6; k++) { float x, y; int i = O[k]; P(i, x, y); bool on = ph >= k; disc(x, y, on ? (one() ? 3 : 5) : 1, on ? (i % 2 ? LG : LY) : RGB{70, 70, 74}); } }
// fala światła przechodzi przez napis i siatkę kropek
static void wPlasma() { wmLoad(wmBig()); float c = fmodf(t / 14.0f, W + 120) - 60; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float d = (x + (y - 32) * .5f - c) / 26.0f, g = expf(-d * d); if (wmM[y * W + x]) px(x, y, mixc(RGB{205, 205, 208}, LY, g)); else if (x % 4 == 1 && y % 4 == 1) px(x, y, mixc(RGB{24, 24, 27}, LY, g * .75f)); } }
// kropki spadają kolumnami i układają napis
static void wCode() { wmLoad(wmBig()); float ph = t % 9000; bool out = ph > 7600; for (int x = 0; x < W; x++) { float dl = hh(x / wmK + 3) * 1700 + (x - wmX) * 6.0f; for (int y = H - 1; y >= 0; y--) { if (!wmM[y * W + x]) continue; float f = out ? 1 - constrain((ph - 7600 - hh(x / wmK) * 500) / 700, 0.0f, 1.0f) : constrain((ph - dl - (H - y) * 9) / 650, 0.0f, 1.0f); if (f <= 0) continue; float yy = out ? y + (1 - f) * 60 : y - (1 - f * f) * 60; int i = (x - wmX) / (6 * wmK); px(x, lroundf(yy), f < 1 ? (i % 2 ? LG : LY) : WHT); } } }
// iskry unoszą się z logo
static void wFire() { int r = one() ? 6 : 8, cy = 44; for (int i = 0; i < cfg.panels * 26; i++) { float life = 1800 + hh(i) * 2200, q = fmodf(t + hh(i + 7) * 9000, life) / life, x = W / 2 + (hh(i + 3) - .5f) * 60 + sinf(q * 7 + i) * 5 + (hh(i + 5) - .5f) * q * (W > 64 ? 150 : 50), y = cy - 6 - q * 58; RGB c = i % 3 ? LY : LG; pxf(x, y, mixc(BLK, c, powf(1 - q, 1.2f))); if (q < .35f) pxf(x + 1, y, mixc(BLK, c, .6f)); } logoDots(W / 2, cy, r); }
// śnieg z kropek osiada na napisie
static void wSnowfall() { wmLoad(wmBig()); for (int k = 0; k < cfg.panels * 34; k++) { int x = (k * 53 + (int)roundf(4 * sinf(t / 900.0f + k)) + W) % W, y = (int)fmodf(t / (60.0f + (k % 5) * 18) + k * 7, H); px(x, y, k % 6 == 0 ? LY : k % 3 ? LG : WHT); }
  float h = min(1.0f, (t % 24000) / 18000.0f) * wmK * 1.6f; for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) if (wmM[y * W + x]) { px(x, y, LY); if (y == 0 || !wmM[(y - 1) * W + x]) { int n = lroundf(h * (.7f + .3f * sinf(x * .9f))); for (int j = 1; j <= n; j++) px(x, y - j, WHT); } } }
// lot przez kropki: rosną, gdy są bliżej; na środku logo
static void wWarp() { float cx = W / 2.0f, cy = 32; for (int k = 0; k < cfg.panels * 26; k++) { float a = hh(k) * 6.283f, sp = .6f + hh(k + 5) * .8f, z = fmodf(t / 3600.0f * sp + hh(k + 9), 1), r = 12 + z * z * W * .62f, x = cx + cosf(a) * r, y = cy + sinf(a) * r * .8f; RGB c = mixc(BLK, k % 2 ? LG : LY, min(1.0f, z * 1.6f)); if (z > .8f) disc(lroundf(x), lroundf(y), 2, c); else if (z > .45f) disc(lroundf(x), lroundf(y), 1, c); else pxf(x, y, c); } rect(W / 2 - 17, 21, 34, 22, BLK); logoDots(W / 2, 32, 4); }
// dywan kropek w perspektywie, nad nim napis
static void wAurora() { for (int r = 0; r < 9; r++) { float z = (r + 1) / 9.0f, yb = 24 + z * z * 40, sp = 5 + z * 9; for (int i = -24; i <= 24; i++) { float v = sinf(i * .45f + t / 700.0f) + cosf(r * .7f - t / 900.0f), x = W / 2 + i * sp, y = yb - v * (1.5f + 3 * z); if (x < -2 || x > W + 2) continue; RGB c = mixc(LG, LY, constrain(v * .5f + .5f, 0.0f, 1.0f)); c = mixc(BLK, c, .25f + .75f * z); if (z > .6f) disc(lroundf(x), lroundf(y), 1, c); else pxf(x, y, c); } } int k = W > 128 ? 2 : 1; textC("DESKDOTS", W / 2, 4, k, WHT); }
// rozsypane kropki składają się w logo i znów rozsypują
static void wLife() { float ph = (t % 9000) / 9000.0f, f = ph < .35f ? ph / .35f : ph < .75f ? 1 : 1 - (ph - .75f) / .25f; f = f * f * (3 - 2 * f); int R = one() ? 8 : 11, g = 2 * R + (one() ? 3 : 6), n = 0; for (int i = 0; i < 6; i++) { int cx = W / 2 + (i % 3 - 1) * g, cy = 32 + (i / 3 ? g : -g) / 2; for (int y = -R; y <= R; y += 3) for (int x = -R; x <= R; x += 3) { if (x * x + y * y > R * R) continue; n++; float e = constrain(f * 1.5f - hh(n) * .5f, 0.0f, 1.0f), sx = hh(n + 11) * W + sinf(t / 1300.0f + n) * 6, sy = hh(n + 77) * H + cosf(t / 1500.0f + n) * 5; RGB c = i % 2 ? LG : LY; int X_ = lroundf(sx + (cx + x - sx) * e), Y_ = lroundf(sy + (cy + y - sy) * e); rect(X_, Y_, 2, 2, mixc(mixc(BLK, c, .45f), c, e)); } } }
// logo odbija się od krawędzi, przy odbiciu zamienia kolory
static void wBounce() { int r = one() ? 3 : 5, g = r * 2 + 2, bw = 3 * g, bh = 2 * g, sx = W - bw, sy = H - bh;
  for (int k = 4; k >= 0; k--) { float tt = (float)t - k * 70, a = tt / 28, b = tt / 38, x = fabsf(fmodf(a, 2 * sx) - sx), y = fabsf(fmodf(b, 2 * sy) - sy); int sw = ((int)(a / sx) + (int)(b / sy)) % 2; float fade = k ? 0.25f * (1 - k / 5.0f) : 1;
    for (int i = 0; i < 6; i++) { RGB c = ((i % 3 + i / 3) % 2 == sw) ? LY : LG; disc(lroundf(x + r + (i % 3) * g), lroundf(y + r + (i / 3) * g), r, mixc(BLK, c, fade)); } } }
// wielki napis z okrągłych kropek przesuwa się w poprzek
static void wEqualizer() { static uint8_t (&M)[7][64] = psNew<uint8_t[7][64]>(); static int mw = 0; if (!mw) { mw = min(64, tw("DESKDOTS", 1)); gClear(); text("DESKDOTS", 0, 10, 1, WHT); for (int y = 0; y < 7; y++) for (int x = 0; x < mw; x++) M[y][x] = fb[((10 + y) * W + x) * 3] ? 1 : 0; gClear(); }
  const int c = 8, full = (mw + 6) * c; int off = (t / 28) % full; for (int x = 0; x * c < W + c; x++) for (int y = 0; y < 7; y++) { int q = (off / c + x) % (mw + 6), X_ = x * c - off % c + 3, Y_ = 8 + y * c; if (q < mw && M[y][q]) disc(X_, Y_, 3, (q / 6) % 2 ? LG : LY); else px(X_, Y_, RGB{34, 34, 38}); } }

// ---------- zegary (+6) ----------
static void cWord() { static const char* NOM[] = {"DWUNASTA","PIERWSZA","DRUGA","TRZECIA","CZWARTA","PIĄTA","SZÓSTA","SIÓDMA","ÓSMA","DZIEWIĄTA","DZIESIĄTA","JEDENASTA"};
  static const char* GEN[] = {"DWUNASTEJ","PIERWSZEJ","DRUGIEJ","TRZECIEJ","CZWARTEJ","PIĄTEJ","SZÓSTEJ","SIÓDMEJ","ÓSMEJ","DZIEWIĄTEJ","DZIESIĄTEJ","JEDENASTEJ"};
  int h = now.tm_hour % 12, R = (int)roundf(now.tm_min / 5.0f) * 5, nx = (h + 1) % 12; String l1, l2;
  if (cfg.lang == "en") { static const char* EN[] = {"TWELVE","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT","NINE","TEN","ELEVEN"}; auto nm = [](int r) -> String { switch (r) { case 5: return "FIVE"; case 10: return "TEN"; case 15: return "QUARTER"; case 20: return "TWENTY"; case 25: return "TWENTY FIVE"; default: return "HALF"; } };
    if (R == 0 || R == 60) { l2 = EN[R == 60 ? nx : h]; } else if (R <= 30) { l1 = nm(R) + " PAST"; l2 = EN[h]; } else { l1 = nm(60 - R) + " TO"; l2 = EN[nx]; }
    if (!l1.length()) { textC(l2, W / 2, 22, fitK(l2, 2, W - 4), WARM); return; } textC(l1, W / 2, 10, fitK(l1, 2, W - 4), WARM); textC(l2, W / 2, 34, fitK(l2, 2, W - 4), WARM); return; }
  if (R == 0 || R == 60) l2 = NOM[R == 60 ? nx : h]; else if (R < 30) { l1 = (R == 15 ? String("KWADRANS") : String(R)) + " PO"; l2 = GEN[h]; }
  else if (R == 30) { l1 = "WPÓŁ DO"; l2 = GEN[nx]; } else { l1 = "ZA " + (R == 45 ? String("KWADRANS") : String(60 - R)); l2 = NOM[nx]; }
  if (!l1.length()) { textC(l2, W / 2, 22, fitK(l2, 2, W - 4), WARM); return; } textC(l1, W / 2, 10, fitK(l1, 2, W - 4), WARM); textC(l2, W / 2, 34, fitK(l2, 2, W - 4), WARM); }
static void cFlip() { if (W > 128) { cFlipW(); return; } String d = pad2(now.tm_hour) + pad2(now.tm_min); int cw = one() ? 13 : W > 128 ? 32 : 24, gap = one() ? 2 : W > 128 ? 6 : 4, mid = one() ? 4 : 10, tot = 4 * cw + 3 * gap + mid, x0 = W / 2 - tot / 2;
  for (int i = 0; i < 4; i++) { int x = x0 + i * (cw + gap) + (i > 1 ? mid : 0); rect(x, 14, cw, 32, RGB{38,38,44}); rect(x, 29, cw, 1, BLK); textC(String(d[i]), x + cw / 2, one() ? 25 : 20, one() ? 1 : 3, WHT); }
  if (!one()) text3C(DN(now.tm_wday), W / 2, 52, GRY); }
static void cDayBar() { if (W > 128) { cDayW(); return; } int mins = now.tm_hour * 60 + now.tm_min; float p = mins / 1440.0f; textC(pad2(now.tm_hour) + ":" + pad2(now.tm_min), W / 2, 6, one() ? 1 : 2, WHT); int y = one() ? 26 : 34, w = W - 8;
  for (int h = 0; h < 24; h++) { int x = 4 + w * h / 24; RGB c = h < 6 || h >= 22 ? RGB{40,40,80} : h < 9 ? RGB{200,120,40} : h < 17 ? RGB{220,180,40} : RGB{200,90,40}; rect(x, y, (w + 23) / 24 - 1, 6, mixc(c, BLK, h * 60 > mins ? 0.7f : 0)); }
  rect(4 + (int)(w * p), y - 3, 1, 12, WHT); text3C(String((int)roundf(p * 100)) + T("% DNIA","% OF DAY"), W / 2, y + 12, GRY); }
static void cDots() { for (int i = 0; i < 24; i++) { int x = (i % 12) * (W / 12) + W / 24, y = i < 12 ? 14 : 24; disc(x, y, one() ? 1 : 2, i < now.tm_hour ? AMB : RGB{40,40,46}); }
  for (int i = 0; i < 60; i++) { int x = (i % 20) * (W / 20) + W / 40, y = 38 + (i / 20) * 7; disc(x, y, 1, i < now.tm_min ? CY : RGB{40,40,46}); } text3C(pad2(now.tm_hour) + ":" + pad2(now.tm_min), W / 2, 2, GRY); }

// ---------- data (+6) ----------
static void dTwoWeeks() { if (W > 128) { d3wW(); return; } int dn = (now.tm_wday + 6) % 7, cw = W / 7; time_t base = time(nullptr) - dn * 86400L; static const char* DL_[2][7] = {{"PN","WT","ŚR","CZ","PT","SB","ND"},{"MO","TU","WE","TH","FR","SA","SU"}}; const char* const* D = DL_[en()];
  for (int i = 0; i < 7; i++) text3C(D[i], i * cw + cw / 2, 1, i > 4 ? RED : GRY);
  for (int w = 0; w < 2; w++) for (int i = 0; i < 7; i++) { time_t x = base + (w * 7 + i) * 86400L; struct tm a; localtime_r(&x, &a); bool td = w == 0 && i == dn; int cx = i * cw + cw / 2, y = 12 + w * 26;
    if (td) rect(cx - (one() ? 5 : 9), y - 2, one() ? 10 : 18, one() ? 10 : 18, AMB); if (one()) text3C(String(a.tm_mday), cx, y, td ? BLK : i > 4 ? RED : WHT); else textC(String(a.tm_mday), cx, y + 2, 1, td ? BLK : i > 4 ? RED : WHT); } }
static void dQuote() { static const char* Q[] = {"PROSTOTA JEST SZCZYTEM WYRAFINOWANIA","NIE LICZ DNI, SPRAW BY DNI SIĘ LICZYŁY","MAŁE KROKI TEŻ PROWADZĄ DO CELU","DOBRY DZIEŃ ZACZYNA SIĘ OD KAWY"};
  String q = Q[now.tm_mday % 4] + String(" "); text3C(T("MYŚL DNIA","THOUGHT OF THE DAY"), W / 2, 2, AMB); String L[6]; int n = 0; String cur;
  while (q.length() && n < 6) { int sp = q.indexOf(' '); String w = q.substring(0, sp); q = q.substring(sp + 1); String c2 = cur.length() ? cur + " " + w : w; if (tw(c2, 1) > W - 6 && cur.length()) { L[n++] = cur; cur = w; } else cur = c2; }
  if (cur.length() && n < 6) L[n++] = cur; int y0 = (H + 8) / 2 - n * 5; for (int i = 0; i < n && i < 5; i++) textC(L[i], W / 2, y0 + i * 10, 1, WHT); }
static void dMprog() { if (W > 128) { dMprogW(); return; } int dim = (now.tm_mon == 1) ? 28 + isLeap(now.tm_year + 1900) : (now.tm_mon == 3 || now.tm_mon == 5 || now.tm_mon == 8 || now.tm_mon == 10) ? 30 : 31; float p = (now.tm_mday - 1 + now.tm_hour / 24.0f) / dim;
  info(T("POSTĘP MIESIĄCA","MONTH PROGRESS"), GRY, icCal, String((int)roundf(p * 100)) + "%", AMB, String(dim - now.tm_mday) + T(" DNI DO KOŃCA"," DAYS LEFT"), WHT, "", DIM, p); }
static void dWeek() { if (W > 128) { dWkW(); return; } int wk = isoWeek(); info(T("TYDZIEŃ","WEEK"), GRY, icCal, String(wk), WHT, T("Z 52","OF 52"), GRY, DN(now.tm_wday), DIM, wk / 52.0f); }
static void dWeekend() { if (W > 128) { dWkndW(); return; } int wd = now.tm_wday, left = (wd == 0 || wd == 6) ? 0 : (5 - wd) * 24 + 24 - now.tm_hour; String s = left ? String(left / 24) + T(" DNI "," D ") + String(left % 24) + "H" : String(T("WEEKEND!","WEEKEND!"));
  text3C(T("DO WEEKENDU","TO THE WEEKEND"), W / 2, 4, GRY); int k = fitK(s, 3, W - 4); textC(s, W / 2, (int)roundf(29.5f - 3.5f * k), k, left ? AMB : GRN);
  static const char* DL_[2][5] = {{"PN","WT","ŚR","CZ","PT"},{"MO","TU","WE","TH","FR"}}; const char* const* D = DL_[en()]; int cw = (W - 8) / 5; for (int i = 0; i < 5; i++) { rect(4 + i * cw + 1, 48, cw - 2, 4, i < wd - 1 ? GRN : i == wd - 1 ? AMB : DIM); text3C(D[i], 4 + i * cw + cw / 2, 55, GRY); } }
static void dSeason() { if (W > 128) { dSeasonW(); return; } int m = now.tm_mon; String s = m == 11 || m < 2 ? T("ZIMA","WINTER") : m < 5 ? T("WIOSNA","SPRING") : m < 8 ? T("LATO","SUMMER") : T("JESIEŃ","AUTUMN"); RGB c = m == 11 || m < 2 ? BLU : m < 5 ? GRN : m < 8 ? YEL : AMB;
  info(T("PORA ROKU","SEASON"), GRY, icSun, s, c, dateShort(), WHT, "", DIM); }

// ---------- garaż (GaragePilot – odległość z czujnika, reszta z ustawień) ----------
static int garCm() { if (sens.ldOk && sens.ldDist > 0) return sens.ldDist; int v = X()["garCm"] | -1; return v; }   // radar LD2410C albo wartość z GaragePilot
static void gDist() { int d = garCm(); if (d < 0) { eF = true; info(T("DO ŚCIANY","TO WALL"), GRY, icRuler, "--", GRY, T("BRAK CZUJNIKA","NO SENSOR"), GRY, "", DIM); return; }
  int stop = cfg.garStop; RGB col = d < stop ? RED : d < stop * 2 + 10 ? AMB : GRN; float f = min(1.0f, d / 150.0f);
  if (one()) { text3C(T("DO ŚCIANY","TO WALL"), 32, 2, GRY); textC(String(d), 32, 14, 3, col); text3C("CM", 32, 40, GRY); rect(4, 52, 56, 6, DIM); rect(4, 52, (int)(56 * f), 6, col); return; }
  text3C(T("DO ŚCIANY","TO WALL"), W / 2, 2, GRY); textC(String(d) + " CM", W / 2, 12, W > 128 ? 3 : 2, col); int w = W - 12; rect(6, 46, w, 8, DIM); rect(6, 46, (int)(w * f), 8, col); rect(6 + w * stop / 150, 44, 1, 12, RED); }
static void gStop() { if ((t / 300) % 2) rect(0, 0, W, H, RGB{160,0,0}); textC("STOP", W / 2, one() ? 18 : 14, one() ? 2 : 4, WHT); if (!one() && garCm() >= 0) text3C(String(garCm()) + " CM", W / 2, 50, WHT); }
static void gArrows() { int d = garCm(); int sp = (t / 120) % 8; RGB col = d >= 0 && d < 60 ? AMB : GRN;
  for (int k = 0; k < (one() ? 2 : 4); k++) { int x0 = (one() ? 16 : W / 2 - 36) + k * 16 + ((sp + k) % 2); for (int j = 0; j < 6; j++) { rect(x0 + j, 20 + j, 2, 1, col); rect(x0 + j, 32 - j, 2, 1, col); } }
  textC(d >= 0 ? String(d) + " CM" : String("--"), W / 2, 44, 1, WHT); }
static void gDoor() { bool open = X()["garOpen"] | false; info(T("BRAMA GARAŻOWA","GARAGE DOOR"), GRY, icGate, open ? T("OTWARTA","OPEN") : T("ZAMKNIĘTA","CLOSED"), open ? AMB : GRN, T("MODUŁ GARAŻOWY","GARAGE MODULE"), GRY, "", DIM); }
static void gCar() { int d = garCm(); bool in = d >= 0 && d < 200; info(T("AUTO W GARAŻU","CAR IN GARAGE"), GRY, in ? icCar : icCarOff, in ? T("JEST","YES") : T("BRAK","NO"), in ? GRN : GRY, in ? String(d) + T(" CM OD ŚCIANY"," CM FROM WALL") : String(T("MIEJSCE WOLNE","SPACE FREE")), WHT, "", DIM); }
static void gTemp() { info(T("W GARAŻU","IN GARAGE"), GRY, icDrop, isnan(sens.t) ? String("--") : String(sens.t, 1) + "°", WHT, isnan(sens.h) ? String("") : String(T("WILG. ","HUM. ")) + String((int)sens.h) + "%", CY, "", DIM); }
static void gLight() { info(T("ŚWIATŁO W GARAŻU","GARAGE LIGHT"), GRY, icBulb, sens.present ? T("WŁĄCZONE","ON") : T("WYŁĄCZONE","OFF"), sens.present ? YEL : GRY, T("CZUJNIK RUCHU","MOTION SENSOR"), GRY, "", DIM); }
static void gBike() { info(T("ROWERY","BIKES"), GRY, icBike, X()["bikes"] | "2 / 2", GRN, T("W GARAŻU","IN GARAGE"), WHT, "", DIM); }

// ---------- odliczanie (+5) ----------
static int daysTo(int m, int d) { long a = today(), b = dayNum(now.tm_year + 1900, m, d); if (b < a) b = dayNum(now.tm_year + 1901, m, d); return b - a; }
static void oSummerW(); static void oFriW();
static void oSummer() { if (W > 128) { oSummerW(); return; } int n = daysTo(6, 21); info(T("DO LATA","TO SUMMER"), GRY, icSun, String(n) + T(" DNI"," DAYS"), YEL, "21.06", WHT, T("NAJDŁUŻSZY DZIEŃ","LONGEST DAY"), DIM); }
static void oFriday() { if (W > 128) { oFriW(); return; } int wd = now.tm_wday, left = wd == 5 ? max(0, 15 - now.tm_hour) : ((5 - wd + 7) % 7) * 24 + 15 - now.tm_hour; if (wd == 6 || wd == 0) left = ((5 - wd + 7) % 7) * 24 + 15 - now.tm_hour;
  info(T("DO PIĄTKU 15:00","TO FRIDAY 15:00"), GRY, icCal, String(left) + " H", AMB, wd == 5 && left > 0 ? T("JUŻ DZIŚ!","TODAY!") : "", WHT, "", DIM, max(0.0f, 1 - left / 120.0f)); }
// ---------- połączenie (+5) ----------
static void nRssi() { int r = WiFi.RSSI(); float q = max(0.0f, min(1.0f, (r + 90) / 50.0f)); info("WIFI", GRY, icWifi, String(r) + " dBm", q > 0.6f ? GRN : q > 0.3f ? AMB : RED, cfg.ssid + T(" · KANAŁ "," · CH ") + String(WiFi.channel()), WHT, String(T("JAKOŚĆ ","QUALITY ")) + String((int)(q * 100)) + "%", DIM, q); }
static void nDns() { info("DNS", GRY, icShield, WiFi.dnsIP().toString(), GRN, T("SERWER NAZW","NAME SERVER"), GRY, "", DIM); }
static void nNtp() { info(T("CZAS","TIME"), GRY, icClock, ts.synced ? T("ZSYNCHRONIZOWANY","SYNCED") : T("BRAK SYNCHRONIZACJI","NOT SYNCED"), ts.synced ? GRN : RED, cfg.ntp, WHT, "", DIM); }
static void nUpd() { info(T("WERSJA","VERSION"), GRY, icShield, T("AKTUALNA","CURRENT"), GRN, FW_VERSION, WHT, "", DIM); }
static void nHeap() { info(T("PAMIĘĆ","MEMORY"), GRY, icChip, String(ESP.getFreeHeap() / 1024) + " KB", GRN, "PSRAM " + String(ESP.getFreePsram() / 1024) + " KB", WHT, String(T("NAJMNIEJ ","MIN ")) + String(ESP.getMinFreeHeap() / 1024) + " KB", DIM); }

// ---------- odjazdy (+5) – z tych samych danych co „Najbliższe odjazdy” ----------
static bool isRail(const String& l) { return l == "SKM" || l == "PKM" || l.startsWith("ZKA") || (l.length() > 1 && (l[0] == 'S' || l[0] == 'R') && (isdigit(l[1]) || l[1] == 'E')); }
static bool isTb(const String& l) { return l.startsWith("T") && l.length() > 1 && isdigit(l[1]); }
static void depKind(const char* title, int kind) {   // 0 pociągi, 1 autobusy, 2 trolejbusy, 3 nocne, 4 w kierunku, 5 opóźnione
  Dep A[10], D[4]; int na = depList(A, 10), n = 0; String dir = X()["depDest"] | ""; dir.toUpperCase();
  for (int i = 0; i < na && n < 4; i++) { bool r = isRail(A[i].line), tb = isTb(A[i].line);
    if ((kind == 0 && r) || (kind == 1 && !r && !tb) || (kind == 2 && tb) || (kind == 3 && A[i].line.startsWith("N")) || (kind == 4 && dir.length() && A[i].dest.indexOf(dir) >= 0) || (kind == 5 && A[i].delay >= 120)) D[n++] = A[i]; }
  if (kind == 4 && !dir.length()) { eF = true; textC(T("USTAW KIERUNEK W PANELU","SET DIRECTION IN PANEL"), W / 2, 26, 1, GRY); return; }
  if (kind == 5 && !n && deps.ok) { textC(T("BEZ OPÓŹNIEŃ","NO DELAYS"), W / 2, 22, one() ? 1 : 2, GRN); text3C(deps.stop, W / 2, 44, GRY); return; }
  if (depEmpty(n)) return;
  if (one()) { text3CW(title, 62, 32, 2, GRY); for (int i = 0; i < n && i < 3; i++) { int y = 12 + i * 17, bw = badgeS(1, y, D[i].line); String m = String((int)D[i].at) + "'"; text3(m, 63 - tw3(m), y + 1, GRN); text3L(D[i].dest, 60, 2, y + 8, GRY); } return; }
  if (W > 128) { depListW(D, n, kind); return; }
  text3C(title, W / 2, 2, GRY); for (int i = 0; i < n; i++) { int y = 12 + i * 13, bw = badgeB(4, y, D[i].line); String m = String((int)D[i].at) + "'" + (kind == 5 ? " +" + String(D[i].delay / 60) : String("")); text(m, W - tw(m, 1) - 4, y + 1, 1, kind == 5 ? AMB : D[i].at <= 2 ? AMB : GRN);
    String ds = D[i].dest; int room = W - bw - 8 - tw(m, 1) - 10; textL(ds, room, bw + 8, y + 1, WHT); } }
static void tNight() { depKind(T("LINIE NOCNE","NIGHT LINES"), 3); }
static void tDest() { String d = X()["depDest"] | ""; d.toUpperCase(); depKind((String(T("W KIERUNKU ","TOWARDS ")) + d).c_str(), 4); }
static void tDelay() { depKind(T("OPÓŹNIENIA","DELAYS"), 5); }
static void tTrain() { depKind(T("POCIĄGI SKM / PKM","TRAINS"), 0); }
static void tBus() { depKind(T("AUTOBUSY","BUSES"), 1); }
static void tTrolley() { depKind(T("TROLEJBUSY","TROLLEYBUSES"), 2); }
static void tLeave() {   // „wyjdź z domu za X min” (depList już odejmuje czas dojścia)
  if (W > 128) { tNextW(true); return; }
  Dep D[1]; int n = depList(D, 1); if (depEmpty(n)) return; int lv = D[0].at, walk = walkMin(); RGB col = lv <= 1 ? (blink() ? RED : BLK) : lv <= 3 ? AMB : GRN;
  if (one()) { text3C(T("WYJDŹ ZA","LEAVE IN"), 32, 2, GRY); textC(String(lv), 32, 12, 3, col); text3C("MIN", 32, 36, GRY); int bw = badgeS(14, 48, D[0].line); text3(String(lv + walk) + "'", 18 + bw, 49, WHT); return; }
  text3C(T("WYJDŹ Z DOMU ZA","LEAVE HOME IN"), 32, 3, GRY); textC(String(lv), 32, 14, 3, col); text3C("MIN", 32, 40, GRY); int c = RF(), w = rwF(), bw = badgeB(c - w / 2, 10, D[0].line);
  text3L(D[0].dest, w - bw - 4, c - w / 2 + bw + 4, 12, WHT); text3C(String(T("DOJŚCIE ","WALK ")) + String(walk) + " MIN", c, 28, GRY); text3C(String(T("ODJAZD ","AT ")) + hhmmIn(lv + walk), c, 40, WHT); }
static void tTimeline() {   // oś najbliższych 30 minut
  Dep D[8]; int n = depList(D, one() ? 4 : 8); text3C(T("NAJBLIŻSZE 30 MIN","NEXT 30 MIN"), W / 2, 2, GRY); if (depEmpty(n)) return; int y = one() ? 30 : 34, x0 = 4, w = W - 8; rect(x0, y, w, 1, DIM);
  for (int m = 0; m <= 30; m += 5) { int x = x0 + w * m / 30; rect(x, y - 2, 1, 5, GRY); if (!one() || m % 10 == 0) text3C(String(m), x, y + 5, SOFT); }
  for (int i = 0; i < n; i++) { if (D[i].at > 30) continue; int x = x0 + w * D[i].at / 30; bool up = i % 2 == 0; String lt = lineTxt(D[i].line); int bw = max(9, tw3(lt) + 3), bx = min(W - bw, max(0, x - bw / 2)), by = up ? y - 12 : y + 13;
    rect(x, up ? y - 4 : y + 2, 1, 3, lineCol(D[i].line)); rect(bx, by, bw, 7, lineCol(D[i].line)); text3(lt, bx + 1, by + 1, WHT); } }
