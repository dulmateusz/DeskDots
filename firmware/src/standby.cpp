// DeskDots – czuwanie (ekrany czuwania), szybkie akcje z panelu i historia czujników (doba / tydzień)
#include "app.h"
#include "font_mala.h"
#include "gfx.h"

bool sleepNow = false;                 // „Uśpij teraz” z panelu (do „Obudź” albo następnego ekranu)
static struct { String mode = "on", scr = "pixel"; int from = 1380, to = 360; bool dark = false; uint32_t rev = 0xFFFFFFFF; int bri = 15, off = 600, hold = 0; } sb;
static int hmin(JsonVariantConst v, int d) {   // „23:30” albo dawna pełna godzina (23) → minuty od północy
  if (v.is<int>()) return constrain(v.as<int>(), 0, 23) * 60; const char* s = v | ""; if (!isdigit((uint8_t)*s)) return d; const char* c = strchr(s, ':'); return constrain(atoi(s), 0, 23) * 60 + (c ? constrain(atoi(c + 1), 0, 59) : 0); }
static void sbCfg() {
  if (sb.rev == cfgRev) return; sb.rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra);
  sb.mode = x["sleepMode"] | (cfg.offAfter ? "presence" : "on"); sb.scr = x["sleepScr"] | "pixel"; if (sb.scr == "moon" || sb.scr == "candle") sb.scr = "logo";   // usunięte wyglądy
  sb.bri = constrain((int)(x["sleepBri"] | max(3, min((int)cfg.nightBri, 20))), 1, 100);
  sb.dark = x["offDark"] | false;
  sb.off = offSecs(); sb.hold = cfg.motion == "ld2410u" ? ldHoldS() : 0;
  sb.from = hmin(x["sleepFrom"], 1380); sb.to = hmin(x["sleepTo"], 360);
}
// ciemno w pokoju według wybranego czujnika: 1 ciemno, 0 jasno, -1 brak odczytu; wspólny próg dla wygaszania i trybu nocnego
int roomDark(int was) { static uint32_t rev = 0xFFFFFFFF; static float th = 5; static int lo = 5; static bool ld = false; if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); th = x["tslDark"] | 5.0f; lo = x["rlLo"] | 5; ld = !strcmp(x["lightSrc"] | "", "ld"); }
  if (ld) return sens.rl < 0 ? -1 : sens.rl <= lo + (was == 1 ? 6 : 0); return isnan(sens.lux) ? -1 : sens.lux < th * (was == 1 ? 2 : 1); }
static bool darkRoom() { static bool on = false; static uint32_t t0 = 0; int d = sb.dark ? roomDark(on) : -1; if (d < 0) { on = false; t0 = 0; return false; } if (on) { if (!d) { on = false; t0 = 0; } } else if (d) { if (!t0) t0 = millis() | 1; else if (millis() - t0 > 20000UL) on = true; } else t0 = 0; return on; }   // gaśnie po 20 s ciemności, wraca od razu
bool standbyActive() {
  sbCfg(); if (luxTest()) return false;   // „Sprawdź działanie” budzi wyświetlacz na czas testu
  if (sleepNow || darkRoom()) return true;
  bool pres = (sb.mode == "presence" || sb.mode == "both") && sens.mot && (cfg.motion != "ld2410u" || sens.ldOk) && millis() - sens.lastMove > max(1, sb.off - sb.hold) * 1000UL;   // czas liczony razem z tym, który odczekuje sam radar
  bool hrs = false; struct tm t;
  if ((sb.mode == "hours" || sb.mode == "both") && ts.synced && nowTm(&t)) { int h = t.tm_hour * 60 + t.tm_min; hrs = sb.from > sb.to ? (h >= sb.from || h < sb.to) : (h >= sb.from && h < sb.to); }
  return pres || hrs;
}
int standbyBri() { sbCfg(); return sb.bri; }   // własna jasność czuwania
bool standbyDark() { sbCfg(); return sb.scr == "off" || (!sleepNow && darkRoom()); }

static inline void pa(int x, int y, RGB c, float a) { a = constrain(a, 0.0f, 1.0f); px(x, y, RGB{uint8_t(c.r * a), uint8_t(c.g * a), uint8_t(c.b * a)}); }
static inline void pm(int x, int y, RGB c, float a) { if (x < 0 || y < 0 || x >= W || y >= H) return; a = constrain(a, 0.0f, 1.0f); uint8_t* p = fb + (y * W + x) * 3; p[0] = max(p[0], (uint8_t)(c.r * a)); p[1] = max(p[1], (uint8_t)(c.g * a)); p[2] = max(p[2], (uint8_t)(c.b * a)); }
static void aa(float X, float Y, float r, RGB c, float a) { for (int y = (int)floorf(Y - r - 1); y <= Y + r + 1; y++) for (int x = (int)floorf(X - r - 1); x <= X + r + 1; x++) { float e = min(1.0f, r + .5f - hypotf(x - X, y - Y)); if (e > 0) pm(x, y, c, a * e); } }   // miękka kropka: porusza się płynnie, bez skoków o cały piksel
static RGB LG_(int i) { return i % 2 ? RGB{130,130,136} : RGB{242,184,0}; }
// napisy małymi literami (font_mala.h); y = góra liter wysokich
static const LowG* lowG(uint16_t cp) { for (auto& g : LOWF) if (g.cp == cp) return &g; return nullptr; }
static int lowT(const char* s, int x, int y, RGB c, bool draw = true) { int x0 = x; for (const uint8_t* p = (const uint8_t*)s; *p; ) { uint16_t cp = *p++; if (cp >= 0xC0 && *p) cp = (cp & 31) << 6 | (*p++ & 63); const LowG* g = lowG(cp); if (!g) continue;
    if (draw) for (int j = 0; j < 10; j++) for (int i = 0; i < g->w; i++) if (g->r[j] >> (g->w - 1 - i) & 1) px(x + i, y - 1 + j, c); x += g->w + 1; } return max(0, x - x0 - 1); }
static void lowC(const String& s, int cx, int y, RGB c) { int w = lowT(s.c_str(), 0, 0, c, false); lowT(s.c_str(), cx - w / 2, y, c); }
// kilka części jedna pod drugą na środku; na wąskim wyświetlaczu dzielone na słowa
static void lowRows(const String* P, int n, int cy, const RGB* C) { String L[6]; RGB K[6]; int m = 0; for (int i = 0; i < n && m < 6; i++) { String q = P[i]; if (!q.length()) continue; L[m] = ""; K[m] = C[i];
    while (q.length()) { int p = q.indexOf(' '); String w = p < 0 ? q : q.substring(0, p); q = p < 0 ? String("") : q.substring(p + 1); String t = L[m].length() ? L[m] + " " + w : w; if (L[m].length() && lowT(t.c_str(), 0, 0, K[m], false) > W - 6 && m < 5) { m++; L[m] = w; K[m] = C[i]; } else L[m] = t; } m++; }
  int st = m > 4 ? 11 : 13, y = cy - (m * st - (st - 7)) / 2; for (int i = 0; i < m; i++) lowC(L[i], W / 2, y + i * st, K[i]); }
static String num60(int n, bool fem) { static const char* U[] = {"zero","jeden","dwa","trzy","cztery","pięć","sześć","siedem","osiem","dziewięć","dziesięć","jedenaście","dwanaście","trzynaście","czternaście","piętnaście","szesnaście","siedemnaście","osiemnaście","dziewiętnaście"}; static const char* T[] = {"","","dwadzieścia","trzydzieści","czterdzieści","pięćdziesiąt"};
  static const char* UE[] = {"zero","one","two","three","four","five","six","seven","eight","nine","ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen"}; static const char* TE[] = {"","","twenty","thirty","forty","fifty"}; bool en = cfg.lang == "en";
  if (n < 20) return !en && fem && n == 1 ? "jedna" : !en && fem && n == 2 ? "dwie" : en ? UE[n] : U[n]; String s = en ? TE[n / 10] : T[n / 10]; if (n % 10) s += " " + String(!en && fem && n % 10 == 2 ? "dwie" : en ? UE[n % 10] : U[n % 10]); return s; }
static void sayTime(int h, int m, String& a, String& b) { b = ""; if (cfg.lang == "en") { a = num60(h % 12 ? h % 12 : 12, false); b = m ? (m < 10 ? "oh " + num60(m, false) : num60(m, false)) : String("o'clock"); if (!m && !h) { a = "midnight"; b = ""; } return; }
  static const char* H[] = {"północ","pierwsza","druga","trzecia","czwarta","piąta","szósta","siódma","ósma","dziewiąta","dziesiąta","jedenasta","dwunasta","trzynasta","czternasta","piętnasta","szesnasta","siedemnasta","osiemnasta","dziewiętnasta","dwudziesta","dwudziesta pierwsza","dwudziesta druga","dwudziesta trzecia"};
  if (!h && m) { int u = m % 10; a = num60(m, true) + (m == 1 ? " minuta" : u > 1 && u < 5 && (m < 10 || m > 20) ? " minuty" : " minut"); b = "po północy"; return; } a = H[h]; if (m) b = (m < 10 ? "zero " : "") + num60(m, false); }
static bool outT(String& s) { Weather& w = WX[0]; if (!w.ok) return false; static uint32_t rv = 0xFFFFFFFF; static bool f = false; if (rv != cfgRev && (rv = cfgRev, true)) { JsonDocument x; deserializeJson(x, cfg.extra); f = !strcmp(x["tUnit"] | "C", "F"); } s = String((int)lroundf(f ? w.t * 9 / 5 + 32 : w.t)) + "°"; return true; }
// zegar z kreskami dookoła: data, pod nią wysokie, wąskie cyfry, a sekundy wydłużają kolejne kreski na obwodzie; ostre krawędzie, bez półcieni
struct Pt { float x, y; };
static int hiPath(int d, float w, float h, Pt* P, int* brk) {   // tor cyfry w polu w × h; *brk = początek drugiej linii (8)
  int n = 0; float r = w / 2, m = h * .47f; *brk = -1; auto a = [&](float x, float y) { P[n++] = {x, y}; }; auto arc = [&](float cx, float cy, float q0, float q1) { for (int i = 0; i <= 6; i++) { float q = (q0 + (q1 - q0) * i / 6) * PI / 180; a(cx + r * cosf(q), cy + r * sinf(q)); } };
  switch (d) {
    case 0: arc(r, r, 180, 360); arc(r, h - r, 0, 180); a(0, r); break;
    case 1: a(w * .1f, r * .8f); a(w * .62f, 0); a(w * .62f, h); break;
    case 2: arc(r, r, 190, 370); a(w * .94f, h * .36f); a(0, h); a(w, h); break;
    case 3: arc(r, r, 190, 360); a(w, m - r); arc(r, m - r, 0, 90); a(w * .35f, m); a(r, m); arc(r, m + r, 270, 360); arc(r, h - r, 0, 170); break;
    case 4: a(w * .72f, h); a(w * .72f, 0); a(0, h * .7f); a(w, h * .7f); break;
    case 5: a(w * .95f, 0); a(0, 0); a(0, m - r * .2f); arc(r, m + r * .55f, 205, 360); arc(r, h - r, 0, 170); break;
    case 6: arc(r, r, 350, 180); arc(r, h - r, 180, 0); a(w, m + r); arc(r, m + r, 360, 180); break;
    case 7: a(0, 0); a(w, 0); a(w * .3f, h); break;
    case 8: arc(r, r, 180, 360); arc(r, m - r, 0, 180); a(0, r); *brk = n; arc(r, m + r, 180, 360); arc(r, h - r, 0, 180); a(0, m + r); break;
    default: arc(r, h - r, 170, 0); arc(r, r, 0, -180); a(0, m - r + 2); arc(r, m - r + 2, 180, 0); }
  return n; }
static void hiDig(int d, int x0, int y0, int w, int h, float th, RGB c) { Pt P[40]; int b, n = hiPath(d, w - 1, h - 1, P, &b); float t2 = th * th;   // każdy odcinek to pogrubiona linia, piksel jest zapalony albo nie
  for (int i = 0; i + 1 < n; i++) { if (i + 1 == b) continue; float ax = P[i].x, ay = P[i].y, dx = P[i + 1].x - ax, dy = P[i + 1].y - ay, L = dx * dx + dy * dy;
    for (int y = (int)floorf(min(ay, ay + dy) - th); y <= max(ay, ay + dy) + th; y++) for (int x = (int)floorf(min(ax, ax + dx) - th); x <= max(ax, ax + dx) + th; x++) { float u = L > 0 ? constrain(((x - ax) * dx + (y - ay) * dy) / L, 0.0f, 1.0f) : 0, ex = x - ax - u * dx, ey = y - ay - u * dy; if (ex * ex + ey * ey <= t2) px(x0 + x, y0 + y, c); } } }
struct Tk { int16_t x, y; int8_t dx, dy; };   // kreska: początek na krawędzi i kierunek do środka (setne części piksela)
static int tkList(Tk* K) { int n = 0; const int c0 = 8; auto add = [&](int x, int y, float dx, float dy) { K[n++] = {(int16_t)x, (int16_t)y, (int8_t)lroundf(dx * 100), (int8_t)lroundf(dy * 100)}; }; const int R = W - 1, B = H - 1, tn = (W / 2 - 2 - c0) / 4, sn = (H / 2 - 2 - c0) / 4;   // co 4 piksele, symetrycznie od środka każdego boku
  auto corner = [&](int x, int y, int sx, int sy) { add(x, y, sx * .72f, sy * .72f); };   // w rogu jedna kreska na skos
  for (int i = 0; i <= tn; i++) add(W / 2 + 2 + 4 * i, 0, 0, 1); corner(R - 1, 1, -1, 1); for (int i = sn; i >= 0; i--) add(R, H / 2 - 3 - 4 * i, -1, 0); for (int i = 0; i <= sn; i++) add(R, H / 2 + 2 + 4 * i, -1, 0); corner(R - 1, B - 1, -1, -1);
  for (int i = tn; i >= 0; i--) add(W / 2 + 2 + 4 * i, B, 0, -1); for (int i = 0; i <= tn; i++) add(W / 2 - 3 - 4 * i, B, 0, -1); corner(1, B - 1, 1, -1); for (int i = sn; i >= 0; i--) add(0, H / 2 + 2 + 4 * i, 1, 0); for (int i = 0; i <= sn; i++) add(0, H / 2 - 3 - 4 * i, 1, 0); corner(1, 1, 1, 1); for (int i = tn; i >= 0; i--) add(W / 2 - 3 - 4 * i, 0, 0, 1); return n; }
static void watchDraw() { struct tm t; if (!nowTm(&t)) return; struct timeval tv; gettimeofday(&tv, nullptr); const RGB O{242,184,0}, C{236,236,240}, D{54,54,58}; bool en = cfg.lang == "en", nr = W <= 64; static Tk K[140]; static int kn = 0, kw = 0; if (kw != W) { kw = W; kn = tkList(K); }
  const int l0 = nr ? 2 : 3, l1 = nr ? 5 : 7; float p = (t.tm_sec + tv.tv_usec / 1e6f) / 60 * kn; int cur = (int)p; for (int i = 0; i < kn; i++) { int len = i < cur ? l1 : i == cur ? l0 + lroundf((l1 - l0) * (p - i)) : l0; RGB c = i < cur ? C : i == cur ? O : D; for (int j = 0; j < len; j++) px(K[i].x + lroundf(K[i].dx * j / 100.0f), K[i].y + lroundf(K[i].dy * j / 100.0f), c); }
  static const char* DP[] = {"niedziela","poniedziałek","wtorek","środa","czwartek","piątek","sobota"}; static const char* DE[] = {"sunday","monday","tuesday","wednesday","thursday","friday","saturday"}; static const char* D3[] = {"nd","pn","wt","śr","cz","pt","sb"};
  static const char* MP[] = {"stycznia","lutego","marca","kwietnia","maja","czerwca","lipca","sierpnia","września","października","listopada","grudnia"}; static const char* ME[] = {"january","february","march","april","may","june","july","august","september","october","november","december"};
  String dn = en ? DE[t.tm_wday] : DP[t.tm_wday], md = en ? String(ME[t.tm_mon]) + " " + t.tm_mday : String(t.tm_mday) + " " + MP[t.tm_mon], sh = en ? dn.substring(0, 3) : String(D3[t.tm_wday]), ds = dn + ", " + md; auto lw = [&](const String& z) { return lowT(z.c_str(), 0, 0, C, false); };
  if (nr) ds = sh + ", " + t.tm_mday + "." + pad2(t.tm_mon + 1); else if (lw(ds) > W - 24) ds = sh + ", " + md; lowC(ds, W / 2, nr ? 9 : 11, RGB{150,150,156});
  const int w = nr ? 8 : 12, h = nr ? 25 : 30, g = nr ? 3 : 6, cg = nr ? 9 : 14, y0 = nr ? 26 : 23; const float th = nr ? 1.05f : 1.45f; int x = (W - (4 * w + 2 * g + cg)) / 2; int q[4] = {t.tm_hour / 10, t.tm_hour % 10, t.tm_min / 10, t.tm_min % 10};
  for (int i = 0; i < 4; i++) { hiDig(q[i], x, y0, w, h, th, C); x += w + (i == 1 ? cg : g); } int k = nr ? 2 : 4, X = W / 2 - k / 2; for (int i = 0; i < 2; i++) for (int a = 0; a < k; a++) for (int b = 0; b < k; b++) px(X + a, y0 + (i ? h * 7 / 10 : h * 3 / 10) - k / 2 + b, tv.tv_usec < 500000 ? C : RGB{110,110,116}); }
// to samo co sbFrame() w panelu: 18 ekranów czuwania, bardzo przygaszonych
void standbyDraw(const String& force) {
  sbCfg(); gClear(); const RGB O{242,184,0}; float s = millis() / 1000.0f; int cx = W / 2; const String k = force.length() ? force : !sleepNow && darkRoom() ? String("off") : sb.scr;
  if (k == "pixel") { float a = powf((sinf(s * PI * 0.8f) + 1) / 2, 1.6f); int X = W - 6, Y = 58;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { float e = constrain(1.6f + 0.5f - sqrtf(x * x + y * y), 0.0f, 1.0f); if (e > 0) pa(X + x, Y + y, O, (0.12f + 0.88f * a) * e); } }
  else if (k == "breath") { float a = (sinf(s * 1.6f) + 1) / 2; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) pa(cx + dx, 32 + dy, O, (dx || dy ? 0.35f : 1) * (0.12f + 0.88f * a)); }
  else if (k == "walk") { float p = fmodf(s * 8, W * 2); int X = p < W ? (int)p : 2 * W - 1 - (int)p, Y = 32 + (int)lroundf(12 * sinf(s * 0.6f));
    pa(X, Y, O, 1); for (int i = 1; i < 4; i++) pa(X - (p < W ? i : -i), Y, O, 0.35f / i); }
  else if (k == "clock") { struct tm t; if (ts.synced && nowTm(&t)) { char b[6]; snprintf(b, 6, "%02d:%02d", t.tm_hour, t.tm_min); textC(b, cx, 27, 1, RGB{60,60,64}); } }
  else if (k == "logo") { const RGB C[2] = {RGB{242,184,0}, RGB{130,130,136}}; for (int i = 0; i < 6; i++) { float a = (sinf(s * 1.4f - i * 0.6f) + 1) / 2; int ox = cx - 6 + (i % 3) * 5, oy = 29 + (i / 3) * 5; RGB c = C[(i % 3 + i / 3) % 2];
      for (int q = 0; q < 4; q++) pa(ox + (q & 1), oy + (q >> 1), c, 0.2f + 0.8f * a); } }
  else if (k == "stars") { for (int i = 0; i < 14; i++) { float h = sinf(i * 91.7f) * 43758.5f; int X = (int)fabsf(fmodf(h * 13, W)), Y = (int)fabsf(fmodf(h * 7, 64)); float a = max(0.0f, sinf(s * (0.6f + (i % 5) * 0.17f) + i * 1.3f));
      pa(X, Y, i % 4 ? RGB{200,200,210} : RGB{242,184,0}, 0.85f * a * a); } }
  else if (k == "minute") { struct timeval tv; gettimeofday(&tv, nullptr); float f = ((tv.tv_sec % 60) + tv.tv_usec / 1e6f) / 60; int n = lroundf(f * (W - 24)); for (int x = 0; x < n; x++) pa(12 + x, 58, O, 0.35f); pa(12 + n, 58, O, 1); }
  else if (k == "wave") { for (int i = 0; 4 + i * 8 < W; i++) { float x = 4 + i * 8; aa(x, 32 + 10 * sinf(x / W * 9.4f + s * .6f), 1.2f, LG_(i), .2f + .8f * (sinf(x * .05f - s * 1.1f) + 1) / 2); } }   // fala kropek
  else if (k == "orbit") { for (int i = 0; i < 6; i++) { float q = s * .35f + i * PI / 3, d = (sinf(q) + 1) / 2; aa(cx + 34 * min(1.0f, W / 90.0f) * cosf(q), 32 + 15 * sinf(q), .9f + 1.3f * d, LG_(i), .2f + .8f * d); } }   // kropki logo krążą po orbicie
  else if (k == "rings") { float T = fmodf(s, 7); int n = (int)(s / 7), X = 24 + (n * 71 + 40) % (W - 48); if (T < 1) aa(X, 4 + 36 * T * T, 1.1f, O, .9f); else for (int r = 0; r < 3; r++) { float R = (T - 1 - r * .8f) * 8; if (R <= 0) continue; float f = max(0.0f, 1 - (T - 1) / 6); for (int a = 0; a < 96; a++) { float q = a * PI / 48; pm(lroundf(X + R * cosf(q)), lroundf(42 + R * .36f * sinf(q)), O, .8f * f * f * (1 - r * .25f)); } } }   // kropla i kręgi na wodzie
  else if (k == "hours") { struct tm t; if (nowTm(&t)) { int h = t.tm_hour % 12; float g = W / 12.0f; for (int i = 0; i < 12; i++) aa(g * i + g / 2, 32, W > 64 ? 1.9f : 1.3f, i <= h ? O : RGB{130,130,136}, i < h ? .75f : i == h ? .2f + .6f * t.tm_min / 59 + .15f * (sinf(s * 1.4f) + 1) / 2 : .16f); } }   // 12 kropek: ile godzin minęło, bieżąca jaśnieje z minutami
  else if (k == "snake") { for (int j = 15; j >= 0; j--) { float q = s * .4f - j * .055f; aa(cx + (W / 2 - 10) * sinf(q), 32 + 22 * sinf(q * 2.3f + 1), 1.7f - j * .07f, j % 2 ? RGB{130,130,136} : O, powf(1 - j / 16.0f, 1.3f)); } }   // łańcuszek kropek płynie po ekranie
  else if (k == "line") { float b = (sinf(s * .9f) + 1) / 2, w = (W / 2 - 14) * (.22f + .78f * b); for (int x = -(int)w; x <= (int)w; x++) if (!(x & 1)) pm(cx + x, 32, O, powf(1 - fabsf(x) / w, 1.4f) * (.35f + .6f * b)); }   // oddychająca linia z kropek
  else if (k == "fire") { for (int i = 0; i < 9; i++) { float a = max(0.0f, sinf(s * (.5f + i * .07f) + i)); aa(cx + (W / 2 - 8) * sinf(s * (.07f + i * .013f) + i * 2.1f), 32 + 24 * sinf(s * (.09f + i * .017f) + i * 1.3f), 1.2f, i % 3 ? O : RGB{200,200,206}, a * a); } }   // świetliki
  else if (k == "words") { struct tm t; if (nowTm(&t)) { String P[2]; sayTime(t.tm_hour, t.tm_min, P[0], P[1]); const RGB C[2] = {RGB{150,150,156}, RGB{92,92,98}}; lowRows(P, 2, W > 64 ? 27 : 28, C);   // godzina słownie małymi literami, pod nią krótka oddychająca linia
      float b = (sinf(s * .9f) + 1) / 2, w = 5 + 11 * b; for (int x = -(int)w; x <= (int)w; x++) if (!(x & 1)) pm(cx + x, W > 64 ? 52 : 61, O, powf(1 - fabsf(x) / (w + 1), 1.2f) * (.3f + .6f * b)); } }
  else if (k == "date") { struct tm t; if (nowTm(&t)) { static const char* D[] = {"niedziela","poniedziałek","wtorek","środa","czwartek","piątek","sobota"}; static const char* DE[] = {"sunday","monday","tuesday","wednesday","thursday","friday","saturday"};
      static const char* M[] = {"stycznia","lutego","marca","kwietnia","maja","czerwca","lipca","sierpnia","września","października","listopada","grudnia"}; static const char* ME[] = {"january","february","march","april","may","june","july","august","september","october","november","december"}; bool en = cfg.lang == "en";
      String T, P[3]; P[0] = String(en ? DE[t.tm_wday] : D[t.tm_wday]); String d = en ? String(ME[t.tm_mon]) + " " + t.tm_mday : String(t.tm_mday) + " " + M[t.tm_mon]; if (W > 128) { P[0] += ", " + d; if (outT(T)) P[1] = (en ? "outside " : "na zewnątrz ") + T; } else { P[1] = d; if (outT(T)) P[2] = T; }
      const RGB C[3] = {RGB{150,150,156}, W > 128 ? RGB{92,92,98} : RGB{150,150,156}, RGB{92,92,98}}; lowRows(P, 3, 25, C);   // data i temperatura, na dole linia minuty
      struct timeval tv; gettimeofday(&tv, nullptr); int n = lroundf(((tv.tv_sec % 60) + tv.tv_usec / 1e6f) / 60 * (W - 24)); for (int x = 0; x < n; x++) pa(12 + x, 58, O, .3f); pa(12 + n, 58, O, 1); } }
  else if (k == "day") { struct tm t; if (nowTm(&t)) { const int x0 = 10, x1 = W - 10; float p = (t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.0f) / 1440, X = x0 + (x1 - x0) * p, b = (sinf(s * 1.2f) + 1) / 2;   // linia doby: kropka idzie od północy do północy, a z nią godzina i temperatura
      for (int x = x0; x <= x1; x += 3) { if (x <= X) pa(x, 33, O, .34f); else pa(x, 33, RGB{130,130,136}, .3f); } aa(X, 33, 1.7f, O, .55f + .45f * b);
      auto at = [&](const String& z, int y, RGB c) { int w = lowT(z.c_str(), 0, 0, c, false); lowT(z.c_str(), constrain((int)lroundf(X) - w / 2, 3, W - 3 - w), y, c); }; char c5[6]; snprintf(c5, 6, "%d:%02d", t.tm_hour, t.tm_min); at(c5, 18, RGB{150,150,156}); String T; if (outT(T)) at(T, 42, RGB{92,92,98}); } }
  else if (k == "watch") watchDraw();
  // "off" – całkiem wygaszony (jasność 0)
}

