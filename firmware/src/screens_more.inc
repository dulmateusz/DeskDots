// ======================= port z symulatora 26.001512: tapety, zegary, data, garaż, odliczanie, sieć =======================
// (dołączane do screens.cpp przed tablicą SCREENS – korzysta z jego funkcji pomocniczych)
static const RGB LY{242,184,0}, LG{138,138,138};
static String fit3(String s, int w) { while (s.length() && tw3(s) > w) { int sp = s.lastIndexOf(' '); s = sp > 0 ? s.substring(0, sp) : s.substring(0, s.length() - 1); s.trim(); } return s; }
// wspólny układ: ikona po lewej, tytuł / duża wartość / dwie linie po prawej
typedef void (*IconFn)(int cx, int cy);
static void info(const String& title, RGB tc, IconFn icon, const String& big, RGB bc, const String& l1, RGB c1, const String& l2, RGB c2, float bar = -1) {
  // blok treści wyśrodkowany w pionie (tytuł, duża wartość, dwie linie, pasek) – jak w symulatorze
  bool o = one(); int c = o ? 32 : RF(), w = o ? 62 : rwF(), k = fitK(big, o ? 2 : (W > 128 ? 3 : 2), w); if (c2.r == DIM.r && c2.g == DIM.g && c2.b == DIM.b) c2 = SOFT;
  int h = (title.length() ? 5 + (o ? 5 : 6) : 0) + 7 * k + (l1.length() ? (o ? 6 : 7) + 5 : 0) + (l2.length() ? 4 + 5 : 0) + (bar >= 0 ? 5 + 3 : 0), y = max(1, (H - h) / 2);
  if (!o && icon) icon(32, 32);
  if (title.length()) { text3C(fit3(title, w), c, y, tc); y += 5 + (o ? 5 : 6); }
  textC(big, c, y, k, bc); y += 7 * k;
  if (l1.length()) { y += o ? 6 : 7; text3C(fit3(l1, w), c, y, c1); y += 5; }
  if (l2.length()) { y += 4; text3C(fit3(l2, w), c, y, c2); y += 5; }
  if (bar >= 0) { y += 5; rect(c - w / 2, y, w, 3, DIM); rect(c - w / 2, y, (int)(w * bar), 3, bc); } }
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
static void wGrid() { float ph = t / 1600.0f; for (int y = 0; y < 8; y++) for (int x = 0; x < W / 8; x++) { float v = 0.5f + 0.5f * sinf(ph + x * 0.35f - y * 0.5f); disc(x * 8 + 4, y * 8 + 4, v > 0.75f ? 2 : 1, mixc(BLK, (x + y) % 2 == 0 ? LY : LG, 0.25f + 0.75f * v)); } }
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
// nocne niebo: migoczące gwiazdy, księżyc sunie po niebie, co kilka sekund spadająca gwiazda
static void wNight() { for (int i = 0; i < cfg.panels * 20; i++) { float x = hh(i) * W, y = hh(i + 50) * 44, tw = max(0.0f, sinf(t / (500.0f + hh(i + 9) * 900) + i * 1.7f)); pxf(x, y, mixc(BLK, i % 9 ? RGB{210,210,225} : LY, 0.15f + 0.85f * tw * tw)); }
  float mx = fmodf(t / 400.0f, W + 40) - 20, my = 10 + sinf(t / 6000.0f) * 3; disc(lroundf(mx), lroundf(my), 4, RGB{200,190,140}); disc(lroundf(mx) + 2, lroundf(my) - 1, 4, BLK);
  uint32_t P = 7000; float ph = (t % P) / (float)P; if (ph < 0.14f) { float q = ph / 0.14f; int n = t / P; float sx = hh(n) * W * 0.7f + W * 0.2f, sy = 2 + hh(n + 3) * 10, x = sx - q * 40, y = sy + q * 18;
    for (int k = 0; k < 8; k++) pxf(x + k * 2, y - k * 0.9f, mixc(BLK, RGB{255,240,200}, (1 - k / 8.0f) * (1 - q * 0.6f))); }
  logoDots(W - 16, 52, 2); textC(pad2(now.tm_hour) + ":" + pad2(now.tm_min), one() ? 32 : W / 2, one() ? 22 : 24, one() ? 1 : 2, RGB{150,150,160}); }
static void wPlasma() { for (int y = 0; y < H; y++) for (int x = (y & 1); x < W; x += 2) { float v = sinf(x / 9.0f + t / 900.0f) + sinf(y / 7.0f - t / 1300.0f) + sinf((x + y) / 13.0f + t / 700.0f), q = (v + 3) / 6; px(x, y, mixc(RGB{10,0,40}, RGB{230,110,0}, q * q)); } logoSmall(); }
// deszcz kropek w kolorze pomarańczowym: jasna głowa, gasnący ogon
static void wCode() { for (int k = 0; k < W / 3; k++) { int x = k * 3 + 1, L = 8 + (int)(hh(k + 4) * 10); float sp = 0.5f + hh(k) * 1.1f, y0 = fmodf(t / 70.0f * sp + hh(k + 2) * 200, H + L * 2) - L;
    for (int j = 0; j < L; j++) { int y = lroundf(y0) - j * 2; if (y < 0 || y >= H) continue; px(x, y, j == 0 ? RGB{255,215,140} : mixc(BLK, OR, powf(1 - (float)j / L, 1.6f))); } } }
// żar: tlące się węgielki u dołu, iskry unoszą się i gasną
static void wFire() { for (int x = 0; x < W; x += 2) { float b = 0.45f + 0.55f * sinf(x * 0.9f + t / 420.0f + sinf(x * 0.37f) * 3);
    for (int j = 0; j < 6; j++) { RGB c = mixc(BLK, j < 2 ? LY : j < 4 ? OR : OR2, max(0.0f, b - j * 0.15f) * (1 - j / 7.0f)); px(x, H - 1 - j, c); px(x + 1, H - 1 - j, mixc(BLK, c, 0.6f)); } }
  for (int i = 0; i < cfg.panels * 42; i++) { float P = 3500 + hh(i) * 3500, ph = fmodf(t + hh(i + 7) * P, P) / P, x0 = hh(i + 3) * W, x = x0 + sinf(ph * 6 + i) * 4 * ph, y = H - 4 - ph * H * 0.85f;
    RGB c = ph < 0.25f ? mixc(LY, RGB{255,230,140}, 1 - ph * 4) : ph < 0.6f ? mixc(OR, LY, (0.6f - ph) / 0.35f) : mixc(BLK, OR2, (1 - ph) / 0.4f);
    pxf(x, y, c); if (ph < 0.6f) pxf(x, y + 1, mixc(BLK, c, 0.35f)); } }
static void wSnowfall() { for (int k = 0; k < cfg.panels * 30; k++) { int x = (k * 53 + (int)roundf(4 * sinf(t / 900.0f + k)) + W) % W, y = (int)fmodf(t / (70.0f + (k % 5) * 20) + k * 7, H); px(x, y, k % 3 ? RGB{200,215,255} : WHT); }
  for (int x = 0; x < W; x++) rect(x, H - 2 - (int)roundf(1.5f + sinf(x / 6.0f)), 1, 3, RGB{230,240,255}); logoSmall(); }
// lot przez gwiazdy: smugi z głębi, jaśniejsze bliżej
static void wWarp() { float cx = W / 2.0f + sinf(t / 5000.0f) * W * 0.08f, cy = H / 2.0f + sinf(t / 7000.0f) * 6;
  for (int k = 0; k < cfg.panels * 45; k++) { float a = hh(k) * 6.283f, sp = 0.6f + hh(k + 5) * 0.8f, z = fmodf(t / 2600.0f * sp + hh(k + 9), 1), r = z * z * W * 0.75f, r0 = max(0.0f, r - 2 - z * 10); RGB c = k % 7 ? WHT : LY;
    for (int q = 0; q <= 4; q++) { float rr = r0 + (r - r0) * q / 4; pxf(cx + cosf(a) * rr, cy + sinf(a) * rr * 0.9f, mixc(BLK, c, z * (0.3f + 0.7f * q / 4))); } } }
// zorza w barwach DeskDots: bursztynowe kurtyny falują nad horyzontem
static void wAurora() { for (int i = 0; i < cfg.panels * 10; i++) pxf(hh(i) * W, hh(i + 30) * 14, mixc(BLK, RGB{200,200,215}, 0.25f + 0.25f * sinf(t / 800.0f + i)));
  for (int x = 0; x < W; x++) { float y0 = 16 + 7 * sinf(x / 17.0f + t / 1700.0f) + 3 * sinf(x / 6.0f - t / 1100.0f), I = 0.35f + 0.65f * max(0.0f, sinf(x / 9.0f + t / 900.0f) * sinf(x / 23.0f - t / 1600.0f) + 0.4f), L = 18 + 6 * sinf(x / 11.0f + t / 1300.0f);
    for (int j = 0; j < (int)L; j++) { if ((x + j) & 1) continue; float q = j / L; RGB c = q < 0.25f ? mixc(LY, RGB{255,230,150}, 1 - q * 4) : mixc(OR, LY, 1 - q); pxf(x, y0 + j, mixc(BLK, c, min(1.0f, I * (1 - q) * (1 - q * 0.3f)))); } }
  for (int x = 0; x < W; x += 2) px(x, H - 1, RGB{30,30,34}); }
// gra w życie na siatce kropek: nowe komórki żółte, stare szare, gasnące przygasają
static uint8_t* LIFE = nullptr; static uint32_t lifeT = 0, lifeF = 0;
static void wLife() { const int cw = W / 3, ch = H / 3, n = cw * ch; if (!LIFE) LIFE = (uint8_t*)ps_malloc(64 * 21 * 3); if (!LIFE) return; uint8_t *A = LIFE, *Pv = LIFE + n, *N = LIFE + 2 * n;
  auto seed = [&]() { for (int i = 0; i < n; i++) { A[i] = (esp_random() % 5) == 0; Pv[i] = 0; } static const int8_t G[5][2] = {{1,0},{2,1},{0,2},{1,2},{2,2}};
    for (int g = 0; g < cfg.panels * 3; g++) { int ox = esp_random() % (cw - 4), oy = esp_random() % (ch - 4); for (auto& p : G) A[(oy + p[1]) * cw + ox + p[0]] = 1; } lifeT = t; };
  static int lastN = 0; if (!lifeT || lastN != n || t - lifeT > 45000) { lastN = n; seed(); }
  if (t / 260 != lifeF) { lifeF = t / 260; int pop = 0; for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) { int c = 0;
      for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) c += A[((y + dy + ch) % ch) * cw + (x + dx + cw) % cw] ? 1 : 0;
      uint8_t a = A[y * cw + x], v = (a && (c == 2 || c == 3)) ? (uint8_t)min(250, a + 1) : (!a && c == 3) ? 1 : 0; N[y * cw + x] = v; if (v) pop++; }
    memcpy(Pv, A, n); memcpy(A, N, n); if (pop < n * 3 / 100) seed(); }
  for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) { uint8_t a = A[y * cw + x], p = Pv[y * cw + x]; if (!a && !p) continue;
    RGB c = a ? (a < 3 ? LY : a < 8 ? mixc(LG, LY, (8 - a) / 6.0f) : LG) : RGB{45,45,48}; rect(x * 3, y * 3, 2, 2, c); } }
// sześć kropek logo odbija się od krawędzi; przy każdym odbiciu kolory się zamieniają, za logo krótka smuga
static void wBounce() { int r = one() ? 2 : 3, g = r * 2 + 2, bw = 3 * g, bh = 2 * g, sx = W - bw, sy = H - bh;
  for (int k = 4; k >= 0; k--) { float tt = (float)t - k * 70, a = tt / 28, b = tt / 38, x = fabsf(fmodf(a, 2 * sx) - sx), y = fabsf(fmodf(b, 2 * sy) - sy); int sw = ((int)(a / sx) + (int)(b / sy)) % 2; float fade = k ? 0.25f * (1 - k / 5.0f) : 1;
    for (int i = 0; i < 6; i++) { RGB c = ((i % 3 + i / 3) % 2 == sw) ? LY : LG; disc(lroundf(x + r + (i % 3) * g), lroundf(y + r + (i / 3) * g), r, mixc(BLK, c, fade)); } } }
// korektor z kropek: płynne słupki szary→żółty, pomarańczowa kropka szczytu opada powoli
static float EQP[48];
static void wEqualizer() { int n = min(48, W / 4), rows = (H - 4) / 3; for (int i = 0; i < n; i++) {
    float v = fabsf(sinf(i * 0.55f + t / 430.0f) * cosf(i * 0.21f - t / 910.0f)) * 0.75f + 0.25f * fabsf(sinf(t / 260.0f + i * 1.3f)); int h = lroundf(v * rows); EQP[i] = max((float)h, EQP[i] - 0.08f);
    for (int j = 0; j < h; j++) rect(i * 4 + 1, H - 3 - j * 3, 2, 2, mixc(LG, LY, (float)j / rows)); rect(i * 4 + 1, H - 3 - lroundf(EQP[i]) * 3, 2, 1, OR); } }

// ---------- zegary (+6) ----------
static void cWord() { static const char* NOM[] = {"DWUNASTA","PIERWSZA","DRUGA","TRZECIA","CZWARTA","PIĄTA","SZÓSTA","SIÓDMA","ÓSMA","DZIEWIĄTA","DZIESIĄTA","JEDENASTA"};
  static const char* GEN[] = {"DWUNASTEJ","PIERWSZEJ","DRUGIEJ","TRZECIEJ","CZWARTEJ","PIĄTEJ","SZÓSTEJ","SIÓDMEJ","ÓSMEJ","DZIEWIĄTEJ","DZIESIĄTEJ","JEDENASTEJ"};
  int h = now.tm_hour % 12, R = (int)roundf(now.tm_min / 5.0f) * 5, nx = (h + 1) % 12; String l1, l2;
  if (cfg.lang == "en") { static const char* EN[] = {"TWELVE","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT","NINE","TEN","ELEVEN"}; auto nm = [](int r) -> String { switch (r) { case 5: return "FIVE"; case 10: return "TEN"; case 15: return "QUARTER"; case 20: return "TWENTY"; case 25: return "TWENTY FIVE"; default: return "HALF"; } };
    if (R == 0 || R == 60) { l2 = EN[R == 60 ? nx : h]; } else if (R <= 30) { l1 = nm(R) + " PAST"; l2 = EN[h]; } else { l1 = nm(60 - R) + " TO"; l2 = EN[nx]; }
    if (!l1.length()) { textC(l2, W / 2, 22, fitK(l2, 2, W - 4), WHT); return; } textC(l1, W / 2, 10, fitK(l1, 2, W - 4), GRY); textC(l2, W / 2, 34, fitK(l2, 2, W - 4), WHT); return; }
  if (R == 0 || R == 60) l2 = NOM[R == 60 ? nx : h]; else if (R < 30) { l1 = (R == 15 ? String("KWADRANS") : String(R)) + " PO"; l2 = GEN[h]; }
  else if (R == 30) { l1 = "WPÓŁ DO"; l2 = GEN[nx]; } else { l1 = "ZA " + (R == 45 ? String("KWADRANS") : String(60 - R)); l2 = NOM[nx]; }
  if (!l1.length()) { textC(l2, W / 2, 22, fitK(l2, 2, W - 4), WHT); return; } textC(l1, W / 2, 10, fitK(l1, 2, W - 4), GRY); textC(l2, W / 2, 34, fitK(l2, 2, W - 4), WHT); }
static void cFlip() { String d = pad2(now.tm_hour) + pad2(now.tm_min); int cw = one() ? 13 : W > 128 ? 32 : 24, gap = one() ? 2 : W > 128 ? 6 : 4, mid = one() ? 4 : 10, tot = 4 * cw + 3 * gap + mid, x0 = W / 2 - tot / 2;
  for (int i = 0; i < 4; i++) { int x = x0 + i * (cw + gap) + (i > 1 ? mid : 0); rect(x, 14, cw, 32, RGB{38,38,44}); rect(x, 29, cw, 1, BLK); textC(String(d[i]), x + cw / 2, one() ? 25 : 20, one() ? 1 : 3, WHT); }
  if (!one()) text3C(DN(now.tm_wday), W / 2, 52, GRY); }
static void cDayBar() { int mins = now.tm_hour * 60 + now.tm_min; float p = mins / 1440.0f; textC(pad2(now.tm_hour) + ":" + pad2(now.tm_min), W / 2, 6, one() ? 1 : 2, WHT); int y = one() ? 26 : 34, w = W - 8;
  for (int h = 0; h < 24; h++) { int x = 4 + w * h / 24; RGB c = h < 6 || h >= 22 ? RGB{40,40,80} : h < 9 ? RGB{200,120,40} : h < 17 ? RGB{220,180,40} : RGB{200,90,40}; rect(x, y, (w + 23) / 24 - 1, 6, mixc(c, BLK, h * 60 > mins ? 0.7f : 0)); }
  rect(4 + (int)(w * p), y - 3, 1, 12, WHT); text3C(String((int)roundf(p * 100)) + T("% DNIA","% OF DAY"), W / 2, y + 12, GRY); }
static void cDots() { for (int i = 0; i < 24; i++) { int x = (i % 12) * (W / 12) + W / 24, y = i < 12 ? 14 : 24; disc(x, y, one() ? 1 : 2, i < now.tm_hour ? AMB : RGB{40,40,46}); }
  for (int i = 0; i < 60; i++) { int x = (i % 20) * (W / 20) + W / 40, y = 38 + (i / 20) * 7; disc(x, y, 1, i < now.tm_min ? CY : RGB{40,40,46}); } text3C(pad2(now.tm_hour) + ":" + pad2(now.tm_min), W / 2, 2, GRY); }

// ---------- data (+6) ----------
static void dTwoWeeks() { int dn = (now.tm_wday + 6) % 7, cw = W / 7; time_t base = time(nullptr) - dn * 86400L; static const char* D[] = {"PN","WT","ŚR","CZ","PT","SO","ND"};
  for (int i = 0; i < 7; i++) text3C(D[i], i * cw + cw / 2, 1, i > 4 ? RED : GRY);
  for (int w = 0; w < 2; w++) for (int i = 0; i < 7; i++) { time_t x = base + (w * 7 + i) * 86400L; struct tm a; localtime_r(&x, &a); bool td = w == 0 && i == dn; int cx = i * cw + cw / 2, y = 12 + w * 26;
    if (td) rect(cx - (one() ? 5 : 9), y - 2, one() ? 10 : 18, one() ? 10 : 18, AMB); if (one()) text3C(String(a.tm_mday), cx, y, td ? BLK : i > 4 ? RED : WHT); else textC(String(a.tm_mday), cx, y + 2, 1, td ? BLK : i > 4 ? RED : WHT); } }
static void dQuote() { static const char* Q[] = {"PROSTOTA JEST SZCZYTEM WYRAFINOWANIA","NIE LICZ DNI, SPRAW BY DNI SIĘ LICZYŁY","MAŁE KROKI TEŻ PROWADZĄ DO CELU","DOBRY DZIEŃ ZACZYNA SIĘ OD KAWY"};
  String q = Q[now.tm_mday % 4] + String(" "); text3C(T("MYŚL DNIA","THOUGHT OF THE DAY"), W / 2, 2, AMB); String L[6]; int n = 0; String cur;
  while (q.length() && n < 6) { int sp = q.indexOf(' '); String w = q.substring(0, sp); q = q.substring(sp + 1); String c2 = cur.length() ? cur + " " + w : w; if (tw(c2, 1) > W - 6 && cur.length()) { L[n++] = cur; cur = w; } else cur = c2; }
  if (cur.length() && n < 6) L[n++] = cur; int y0 = (H + 8) / 2 - n * 5; for (int i = 0; i < n && i < 5; i++) textC(L[i], W / 2, y0 + i * 10, 1, WHT); }
static void dMprog() { int dim = (now.tm_mon == 1) ? 28 + isLeap(now.tm_year + 1900) : (now.tm_mon == 3 || now.tm_mon == 5 || now.tm_mon == 8 || now.tm_mon == 10) ? 30 : 31; float p = (now.tm_mday - 1 + now.tm_hour / 24.0f) / dim;
  info(T("POSTĘP MIESIĄCA","MONTH PROGRESS"), GRY, icCal, String((int)roundf(p * 100)) + "%", AMB, String(dim - now.tm_mday) + T(" DNI DO KOŃCA"," DAYS LEFT"), WHT, "", DIM, p); }
static void dWeek() { int wk = isoWeek(); info(T("TYDZIEŃ","WEEK"), GRY, icCal, String(wk), WHT, T("Z 52","OF 52"), GRY, DN(now.tm_wday), DIM, wk / 52.0f); }
static void dWeekend() { int wd = now.tm_wday, left = (wd == 0 || wd == 6) ? 0 : (5 - wd) * 24 + 24 - now.tm_hour; String s = left ? String(left / 24) + T(" DNI "," D ") + String(left % 24) + "H" : String(T("WEEKEND!","WEEKEND!"));
  text3C(T("DO WEEKENDU","TO THE WEEKEND"), W / 2, 4, GRY); int k = fitK(s, 3, W - 4); textC(s, W / 2, (int)roundf(29.5f - 3.5f * k), k, left ? AMB : GRN);
  static const char* D[] = {"PN","WT","ŚR","CZ","PT"}; int cw = (W - 8) / 5; for (int i = 0; i < 5; i++) { rect(4 + i * cw + 1, 48, cw - 2, 4, i < wd - 1 ? GRN : i == wd - 1 ? AMB : DIM); text3C(D[i], 4 + i * cw + cw / 2, 55, GRY); } }
static void dSeason() { int m = now.tm_mon; String s = m == 11 || m < 2 ? T("ZIMA","WINTER") : m < 5 ? T("WIOSNA","SPRING") : m < 8 ? T("LATO","SUMMER") : T("JESIEŃ","AUTUMN"); RGB c = m == 11 || m < 2 ? BLU : m < 5 ? GRN : m < 8 ? YEL : AMB;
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
static void oSummer() { int n = daysTo(6, 21); info(T("DO LATA","TO SUMMER"), GRY, icSun, String(n) + T(" DNI"," DAYS"), YEL, "21.06", WHT, T("NAJDŁUŻSZY DZIEŃ","LONGEST DAY"), DIM); }
static void oFriday() { int wd = now.tm_wday, left = wd == 5 ? max(0, 15 - now.tm_hour) : ((5 - wd + 7) % 7) * 24 + 15 - now.tm_hour; if (wd == 6 || wd == 0) left = ((5 - wd + 7) % 7) * 24 + 15 - now.tm_hour;
  info(T("DO PIĄTKU 15:00","TO FRIDAY 15:00"), GRY, icCal, String(left) + " H", AMB, wd == 5 && left > 0 ? T("JUŻ DZIŚ!","TODAY!") : "", WHT, "", DIM, max(0.0f, 1 - left / 120.0f)); }
static void oCustom(const char* key, const char* title, const char* defDate, IconFn ic) { String d = X()[key] | defDate; int m = d.substring(5, 7).toInt(), dd = d.substring(8, 10).toInt(); if (!m) { m = d.substring(3, 5).toInt(); dd = d.substring(0, 2).toInt(); }
  int n = (m && dd) ? daysTo(m, dd) : -1; info(title, GRY, ic, n >= 0 ? String(n) + T(" DNI"," DAYS") : String("--"), AMB, n >= 0 ? pad2(dd) + "." + pad2(m) : String(T("USTAW W PANELU","SET IN PANEL")), WHT, "", DIM); }
static void oVac() { oCustom("dVac", T("DO URLOPU","TO HOLIDAYS"), "2027-01-24", icSun); }
static void oPay() { oCustom("dPay", T("DO WYPŁATY","TO PAYDAY"), "2026-12-28", icCal); }
static void oAnniv() { oCustom("dAnniv", T("ROCZNICA","ANNIVERSARY"), "2026-12-27", icCal); }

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
  if (one()) { text3C(fit3(title, 62), 32, 2, GRY); for (int i = 0; i < n && i < 3; i++) { int y = 12 + i * 17, bw = badgeS(1, y, D[i].line); String m = String((int)D[i].at) + "'"; text3(m, 63 - tw3(m), y + 1, GRN); text3(fitTo(D[i].dest, 60, false), 2, y + 8, GRY); } return; }
  text3C(title, W / 2, 2, GRY); for (int i = 0; i < n; i++) { int y = 12 + i * 13, bw = badgeB(4, y, D[i].line); String m = String((int)D[i].at) + "'" + (kind == 5 ? " +" + String(D[i].delay / 60) : String("")); text(m, W - tw(m, 1) - 4, y + 1, 1, kind == 5 ? AMB : D[i].at <= 2 ? AMB : GRN);
    String ds = D[i].dest; int room = W - bw - 8 - tw(m, 1) - 10; if (tw(ds, 1) <= room) text(ds, bw + 8, y + 1, 1, WHT); else text3(fitTo(ds, room, false), bw + 8, y + 2, WHT); } }
static void tNight() { depKind(T("LINIE NOCNE","NIGHT LINES"), 3); }
static void tDest() { String d = X()["depDest"] | ""; d.toUpperCase(); depKind((String(T("W KIERUNKU ","TOWARDS ")) + d).c_str(), 4); }
static void tDelay() { depKind(T("OPÓŹNIENIA","DELAYS"), 5); }
static void tTrain() { depKind(T("POCIĄGI SKM / PKM","TRAINS"), 0); }
static void tBus() { depKind(T("AUTOBUSY","BUSES"), 1); }
static void tTrolley() { depKind(T("TROLEJBUSY","TROLLEYBUSES"), 2); }
static void tLeave() {   // „wyjdź z domu za X min” (depList już odejmuje czas dojścia)
  Dep D[1]; int n = depList(D, 1); if (depEmpty(n)) return; int lv = D[0].at, walk = walkMin(); RGB col = lv <= 1 ? (blink() ? RED : BLK) : lv <= 3 ? AMB : GRN;
  if (one()) { text3C(T("WYJDŹ ZA","LEAVE IN"), 32, 2, GRY); textC(String(lv), 32, 12, 3, col); text3C("MIN", 32, 36, GRY); int bw = badgeS(14, 48, D[0].line); text3(String(lv + walk) + "'", 18 + bw, 49, WHT); return; }
  text3C(T("WYJDŹ Z DOMU ZA","LEAVE HOME IN"), 32, 3, GRY); textC(String(lv), 32, 14, 3, col); text3C("MIN", 32, 40, GRY); int c = RF(), w = rwF(), bw = badgeB(c - w / 2, 10, D[0].line);
  text3(fitTo(D[0].dest, w - bw - 4, false), c - w / 2 + bw + 4, 12, WHT); text3C(String(T("DOJŚCIE ","WALK ")) + String(walk) + " MIN", c, 28, GRY); text3C(String(T("ODJAZD ","AT ")) + hhmmIn(lv + walk), c, 40, WHT); }
static void tTimeline() {   // oś najbliższych 30 minut
  Dep D[8]; int n = depList(D, one() ? 4 : 8); text3C(T("NAJBLIŻSZE 30 MIN","NEXT 30 MIN"), W / 2, 2, GRY); if (depEmpty(n)) return; int y = one() ? 30 : 34, x0 = 4, w = W - 8; rect(x0, y, w, 1, DIM);
  for (int m = 0; m <= 30; m += 5) { int x = x0 + w * m / 30; rect(x, y - 2, 1, 5, GRY); if (!one() || m % 10 == 0) text3C(String(m), x, y + 5, SOFT); }
  for (int i = 0; i < n; i++) { if (D[i].at > 30) continue; int x = x0 + w * D[i].at / 30; bool up = i % 2 == 0; String lt = lineTxt(D[i].line); int bw = max(9, tw3(lt) + 3), bx = min(W - bw, max(0, x - bw / 2)), by = up ? y - 12 : y + 13;
    rect(x, up ? y - 4 : y + 2, 1, 3, lineCol(D[i].line)); rect(bx, by, bw, 7, lineCol(D[i].line)); text3(lt, bx + 1, by + 1, WHT); } }
