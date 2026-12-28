// ======================= Spotify: 7 ekranów (dane: spotify.cpp) =======================
static bool spotWait() {
  if (!spotLinked()) { eF = true; textC("SPOTIFY", W / 2, 18, 1, GRN); text3C(T("POŁĄCZ W PANELU","CONNECT IN THE PANEL"), W / 2, 34, GRY); return true; }
  if (!spot.has) { eF = true; textC("SPOTIFY", W / 2, 18, 1, GRN); text3C(spot.err.length() ? spot.err : String(T("NIC NIE GRA","NOTHING PLAYING")), W / 2, 34, GRY); return true; }
  return false; }
static int spPos() { int p = spot.pos + (spot.playing ? (millis() - spot.at) / 1000 : 0); return spot.len && p > spot.len ? spot.len : p; }
static float spF() { return spot.len ? (float)spPos() / spot.len : 0; }
static String spTm(int s) { return String(s / 60) + ":" + pad2(s % 60); }
static RGB spCol() { return GRN; }   // jeden kolor na wszystkich ekranach Spotify
static RGB artAt(float u, float v) { int x = constrain((int)(u * 64), 0, 63), y = constrain((int)(v * 64), 0, 63); if (!spot.art || !spot.artOk) { float d = hypotf(u - .5f, v - .5f); return d < .12f ? BLK : d < .33f ? GRN : RGB{30,30,34}; } uint8_t* p = spot.art + (y * 64 + x) * 3; return RGB{p[0], p[1], p[2]}; }
static void spCover(int x0, int y0, int sz) { for (int y = 0; y < sz; y++) for (int x = 0; x < sz; x++) px(x0 + x, y0 + y, artAt((x + .5f) / sz, (y + .5f) / sz)); }
// długi tekst przewija się w lewo; to, co wyjdzie na lewo od x, wołający zakrywa tłem (rysuj przed okładką)
static void mq(const String& s, int x, int y, int w, int k, RGB c, bool ctr = false, bool small = false) {
  int n = small ? tw3(s) : tw(s, k); auto dr = [&](int xx) { if (small) text3(s, xx, y, c); else text(s, xx, y, k, c); }; if (n <= w) { dr(ctr ? x + (w - n) / 2 : x); return; }
  int gap = 16 * k, L = n + gap, off = max(0, (int)(t % (uint32_t)(L * 38 / k + 1800)) - 1800) * k / 38; dr(x - off); dr(x - off + L); }
static void spBar(int x, int y, int w, int h, RGB c) { rect(x, y, w, h, DIM); rect(x, y, (int)(w * spF()), h, c); }

static void mSpot() {   // okładka, tytuł, wykonawca, postęp
  if (spotWait()) return; String a = spTm(spPos()), b = spTm(spot.len);
  if (one()) { mq(spot.title, 1, 39, 62, 1, WHT, true); mq(spot.artist, 1, 49, 62, 1, RGB{150,150,160}, true, true); spCover(15, 1, 34); spBar(4, 58, 56, 2, GRN); return; }
  int x = 68, w = W - x - 4; mq(spot.title, x, 15, w, 2, WHT); mq(spot.artist, x, 34, w, 1, RGB{165,165,175}); rect(0, 0, x, 64, BLK); spCover(6, 6, 52);
  text("SPOTIFY", x, 3, 1, GRN); if (!spot.playing) { rect(W - 10, 3, 2, 7, GRY); rect(W - 6, 3, 2, 7, GRY); }
  spBar(x, 47, w, 3, GRN); disc(x + (int)(w * spF()), 48, 2, WHT); text(a, x, 55, 1, GRY); text(b, W - 4 - tw(b, 1), 55, 1, GRY); }

static void spBig() {   // duży tytuł na całą szerokość
  if (spotWait()) return; RGB c = spCol(); int k = one() ? 2 : 3; mq(spot.title, 2, one() ? 12 : 9, W - 4, k, WHT, true); mq(spot.artist, 2, one() ? 36 : 39, W - 4, 1, c, true); spBar(0, 61, W, 3, c); }

static void spVinyl() {   // płyta z okładką obraca się, gdy gra muzyka
  if (spotWait()) return; static float an = 0; static uint32_t la = 0; if (spot.playing && t - la < 500) an += (t - la) * 0.0016f; la = t;
  int cx = 32, cy = one() ? 24 : 32, r = one() ? 22 : 30; int x = 68, w = W - x - 4;
  if (one()) mq(spot.title, 1, 52, 62, 1, WHT, true); else { mq(spot.title, x, 14, w, 2, WHT); mq(spot.artist, x, 34, w, 1, RGB{165,165,175}); rect(0, 0, x, 64, BLK); String s = spTm(spPos()) + " / " + spTm(spot.len); if (tw(s, 1) > w) s = spTm(spPos()); text(s, x, 50, 1, spCol()); }
  float ca = cosf(an), sa = sinf(an); for (int yy = -r; yy <= r; yy++) for (int xx = -r; xx <= r; xx++) { float d = sqrtf(xx * xx + yy * yy); if (d > r + .3f) continue;
    if (d > r * .72f) { float g = atan2f(yy, xx) - an; bool sh = fabsf(sinf(g)) < .22f; px(cx + xx, cy + yy, (int)d % 2 ? (sh ? RGB{70,70,76} : RGB{26,26,29}) : RGB{12,12,14}); continue; }
    if (d < 2) { px(cx + xx, cy + yy, BLK); continue; } float u = (xx * ca + yy * sa) / (r * 1.44f) + .5f, v = (-xx * sa + yy * ca) / (r * 1.44f) + .5f; px(cx + xx, cy + yy, artAt(u, v)); } }

static void spEq() {   // korektor w kolorach okładki (animacja, nie analiza dźwięku)
  if (spotWait()) return; RGB c = spCol(); static float hs[48]; int n = W / 4; for (int i = 0; i < n && i < 48; i++) { float q = t / 1000.0f, v = spot.playing ? fabsf(sinf(q * (2.1f + (i * 7 % 5) * .6f) + i * 1.3f) * .55f + sinf(q * 5.3f + i * .7f) * .3f + sinf(q * .9f + i * .25f) * .35f) : .03f; hs[i] += (min(1.0f, v) - hs[i]) * .35f;
    int h = max(1, (int)(hs[i] * 36)); for (int j = 0; j < h; j++) rect(i * 4, 63 - j, 3, 1, mixc(mixc(c, BLK, .45f), mixc(c, WHT, .35f), j / 36.0f)); }
  mq(spot.title, 2, 3, W - 4, 1, WHT, true); mq(spot.artist, 2, 14, W - 4, 1, GRY, true, true); }

static void spBack() {   // okładka rozciągnięta jako tło
  if (spotWait()) return; float z = 1.0f / W; for (int y = 0; y < 64; y++) for (int x = 0; x < W; x++) { float u = (x + .5f) * z, v = .5f + (y - 32) * z; px(x, y, mixc(BLK, artAt(u, v), .22f + .1f * fabsf(y - 32) / 32)); }
  int k = one() ? 1 : 2; mq(spot.title, 2, one() ? 20 : 15, W - 4, k, WHT, true); mq(spot.artist, 2, 36, W - 4, 1, RGB{205,205,215}, true); spBar(8, 53, W - 16, 2, spCol()); }

static void spNext() {   // teraz i następny utwór z kolejki
  if (spotWait()) return; int x = one() ? 2 : 68, w = W - x - (one() ? 2 : 4); String n1 = spot.next.length() ? spot.next : String(T("KOLEJKA PUSTA","QUEUE EMPTY"));
  mq(spot.title, x, 12, w, 1, WHT); mq(spot.artist, x, 22, w, 1, GRY, false, true); mq(n1, x, 42, w, 1, spot.next.length() ? WHT : GRY); mq(spot.nextA, x, 53, w, 1, GRY, false, true);
  if (!one()) { rect(0, 0, x, 64, BLK); spCover(6, 6, 52); } text3(T("TERAZ","NOW"), x, 4, GRN); text3(T("NASTĘPNIE","NEXT"), x, 34, AMB); for (int q = x; q < W - 4; q += 3) px(q, 30, DIM); }

static void spDev() {   // na czym gra: urządzenie, głośność, tryby
  if (spotWait()) return; RGB c = spCol(); int cx = 32, cy = one() ? 14 : 32, z = one() ? 1 : 2; if (!one()) { mq(spot.dev.length() ? spot.dev : String("SPOTIFY"), 68, 4, W - 72, 1, WHT); rect(0, 0, 68, 64, BLK); } rect(cx - 8 * z, cy - 3 * z, 5 * z, 6 * z, WHT); for (int i = 0; i < 6 * z; i++) rect(cx - 3 * z + i, cy - 3 * z - i, 1, 6 * z + 2 * i, WHT);
  if (spot.vol > 0) for (int r = 1; r <= (spot.vol > 66 ? 3 : spot.vol > 33 ? 2 : 1); r++) for (float a = -.8f; a <= .8f; a += .05f) px(cx + 4 * z + lroundf(cosf(a) * r * 3 * z), cy + lroundf(sinf(a) * r * 3 * z), c);
  String v = spot.vol >= 0 ? String(spot.vol) + "%" : String("--"), d = spot.dev.length() ? spot.dev : String("SPOTIFY");
  if (one()) { textC(v, 32, 28, 1, c); mq(d, 1, 42, 62, 1, WHT, true); text3C(spot.shuffle ? T("LOSOWO","SHUFFLE") : spot.repeat ? T("POWTARZANIE","REPEAT") : "", 32, 55, GRY); return; }
  int x = 68, w = W - x - 4; text(v, x, 18, 2, c); rect(x, 37, w, 3, DIM); if (spot.vol > 0) rect(x, 37, w * spot.vol / 100, 3, c);
  text3(T("LOSOWO","SHUFFLE"), x, 48, spot.shuffle ? GRN : DIM); if (W > 128) text3(T("POWTARZANIE","REPEAT"), x + 40, 48, spot.repeat ? GRN : DIM); else text3(T("POWTARZ.","REPEAT"), x, 56, spot.repeat ? GRN : DIM); }
