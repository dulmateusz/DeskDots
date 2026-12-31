#pragma GCC optimize("O2")   // rysowanie i wysyłanie obrazu: szybkość ważniejsza niż rozmiar
#include "gfx.h"
#include <functional>
// czcionka 5x7 (bity od lewej), ta sama co w symulatorze
static const uint8_t F5[][7] = {
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
 {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static const uint8_t F5S[][7] = { {0,12,12,0,12,12,0},{0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{0,0,0,0,12,4,8},{0,0,0,0,0,0,0},{2,4,8,16,8,4,2},{8,4,2,1,2,4,8},{24,25,2,4,8,19,3},{1,1,2,4,8,16,16},{12,18,18,12,0,0,0},{4,4,4,4,4,0,4},{0,4,4,31,4,4,0},{0,0,0,12,12,0,0},{2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{14,17,1,2,4,0,4},{0,0,31,0,31,0,0} };
static const char F5SC[] = ":-., <>%/\x01!+\x0B()?=";   // \x01 = stopień
// polskie litery (8 wierszy – ogonek pod linią): Ą Ć Ę Ł Ń Ó Ś Ź Ż = kody 2..10
static const uint8_t FPL[9][8] = {{14,17,17,31,17,17,17,2},{2,15,16,16,16,16,15,0},{31,16,16,30,16,16,31,2},{8,8,10,12,24,8,15,0},{2,17,25,21,19,17,17,0},
  {2,14,17,17,17,17,14,0},{2,15,16,14,1,1,30,0},{2,31,2,4,8,16,31,0},{4,31,2,4,8,16,31,0}};
static const char PLBASE[] = "ACELNOSZZ";
static const uint8_t F3[][5] = { {7,5,5,5,7},{2,6,2,2,7},{6,1,2,4,7},{6,1,2,1,6},{5,5,7,1,1},{7,4,6,1,6},{3,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,6},
 {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},{5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{2,5,5,5,2},{6,5,6,4,4},{2,5,5,6,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7}};
static const uint8_t F3S[][5] = { {0,2,0,2,0},{0,0,0,0,2},{0,0,7,0,0},{5,1,2,4,5},{0,0,0,0,0},{1,1,2,4,4},{2,5,2,0,0},{0,0,0,2,4},{0,2,7,2,0},{0,0,2,0,0},{1,2,2,2,1},{4,2,2,2,4},{2,2,2,0,2},{6,1,2,0,2},{0,7,0,7,0},{2,2,0,0,0},{4,2,1,2,4},{1,2,4,2,1} };
static const char F3SC[] = ":.-% /\x01,+\x0B()!?='><";   // \x0B = kropka środkowa

void gClear() { memset(fb, 0, FB_SIZE); }
static int cl0 = 0, cl1 = 9999;   // przycinanie w poziomie (przewijane napisy)
void px(int x, int y, RGB c) { if (x < cl0 || x >= cl1) return; if (x < 0 || y < 0 || x >= W || y >= H) return; int i = (y * W + x) * 3; fb[i] = c.r; fb[i + 1] = c.g; fb[i + 2] = c.b; }
void rect(int x, int y, int w, int h, RGB c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
void disc(int cx, int cy, int r, RGB c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r) px(cx + x, cy + y, c); }
void ring(int cx, int cy, float r, RGB c) { for (int a = 0; a < 360; a += 2) { float q = a * PI / 180; px(lroundf(cx + cosf(q) * r), lroundf(cy + sinf(q) * r), c); } }
void line(float x0, float y0, float x1, float y1, RGB c, int th) {
  int n = max(max(fabsf(x1 - x0), fabsf(y1 - y0)), 1.0f) * 2;
  for (int i = 0; i <= n; i++) { float x = x0 + (x1 - x0) * i / n, y = y0 + (y1 - y0) * i / n;
    if (th > 1) rect(lroundf(x - th / 2.0f), lroundf(y - th / 2.0f), th, th, c); else px(lroundf(x), lroundf(y), c); }
}
static String normRaw(const String& s);
// °F: liczby przed znakiem stopnia przeliczane z °C (ustawienie tUnit z panelu); |v| >= 100 zostaje (kierunki wiatru itp.)
static bool degF() { static uint32_t rev = 0xFFFFFFFF; static bool f = false; if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); f = !strcmp(x["tUnit"] | "C", "F"); } return f; }
static String toF(const String& s) { String o; size_t i = 0, n = s.length();
  while (i < n) { size_t j = s.indexOf('\x01', i); if (j == (size_t)-1 || (int)j < 0) { o += s.substring(i); break; }
    size_t b = j; while (b > i && (isdigit((uint8_t)s[b - 1]) || s[b - 1] == '.' || s[b - 1] == ',')) b--; if (b > i && s[b - 1] == '-' ) b--;
    String num = s.substring(b, j); o += s.substring(i, b); num.replace(',', '.'); float v = num.toFloat();
    if (num.length() && num != "-" && fabsf(v) < 100) { float f = v * 9 / 5 + 32; o += num.indexOf('.') >= 0 ? String(f, 1) : String((int)lroundf(f)); } else o += s.substring(b, j);
    o += '\x01'; if (j + 1 < n && s[j + 1] == 'C') { o += 'F'; i = j + 2; } else i = j + 1; }
  return o; }
// zamienia UTF-8 "°" na kod 1
static String norm(const String& s0) { const String& s = s0; String o = normRaw(s); return degF() && o.indexOf('\x01') >= 0 ? toF(o) : o; }
static String normRaw(const String& s) { String o; o.reserve(s.length()); for (size_t i = 0; i < s.length(); i++) { uint8_t ch = s[i];
  if (i + 1 < s.length() && ch >= 0xC2 && ch <= 0xC5) { uint16_t cp = ((ch & 0x1F) << 6) | ((uint8_t)s[i + 1] & 0x3F); i++;
    static const uint16_t PLCP[9] = {0x104,0x106,0x118,0x141,0x143,0xD3,0x15A,0x179,0x17B};
    if (cp == 0xB0) { o += '\x01'; continue; } if (cp == 0xB7) { o += '\x0B'; continue; } static const uint16_t PLLO[9] = {0x105,0x107,0x119,0x142,0x144,0xF3,0x15B,0x17A,0x17C};   // toUpperCase() nie zna UTF-8 – małe polskie litery też jako wielkie
    static const char L1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY";                 // Ä É Ü … → litera bez znaku
    static const char LX[] = "AAAAAACCCCCCCCDDDDEEEEEEEEEEGGGGGGGGHHHHIIIIIIIIIIIIJJKKKLLLLLLLLLLNNNNNNNNNOOOOOOOORRRRRRSSSSSSSSTTTTTTUUUUUUUUUUUUWWYYYZZZZZZS";
    char c = cp >= 0xC0 && cp < 0x100 ? L1[cp - 0xC0] : cp >= 0x100 && cp < 0x180 ? LX[cp - 0x100] : ' '; for (int k = 0; k < 9; k++) if (PLCP[k] == cp || PLLO[k] == cp) c = (char)(2 + k); o += c; }
  else if (ch == 0xE2 && i + 2 < s.length()) { uint16_t cp = ((ch & 0x0F) << 12) | (((uint8_t)s[i + 1] & 0x3F) << 6) | ((uint8_t)s[i + 2] & 0x3F); i += 2;   // strzałki i serce – najbliższy znak
    o += cp == 0x2191 || cp == 0x2197 ? '+' : cp == 0x2193 || cp == 0x2198 ? '-' : cp == 0x2013 || cp == 0x2014 || cp == 0x2212 ? '-' : cp == 0x2018 || cp == 0x2019 ? '\'' : cp == 0x2192 ? '>' : cp == 0x2190 ? '<' : ' '; }
  else o += (char)ch; } return o; }
static const uint8_t* glyph5(char ch) {
  if (ch >= '0' && ch <= '9') return F5[ch - '0']; if (ch >= 'A' && ch <= 'Z') return F5[10 + ch - 'A'];
  if (ch >= 'a' && ch <= 'z') return F5[10 + ch - 'a'];
  const char* p = strchr(F5SC, ch); return p && ch ? F5S[p - F5SC] : F5S[4]; }
static const uint8_t* glyph3(char ch) {
  if (ch >= '0' && ch <= '9') return F3[ch - '0']; if (ch >= 'A' && ch <= 'Z') return F3[10 + ch - 'A']; if (ch >= 'a' && ch <= 'z') return F3[10 + ch - 'a'];
  const char* p = strchr(F3SC, ch); return p && ch ? F3S[p - F3SC] : F3S[4]; }
int tw(const String& s0, int k) { String s = norm(s0); return s.length() * 6 * k - k; }
#ifdef HLOG
#include <stdio.h>
#define HL(s) fprintf(stderr, "L|%s|%s\n", currentId.c_str(), s.c_str())
#else
#define HL(s)
#endif
void text(const String& s0, int x, int y, int k, RGB c) { HL(s0);
  String s = norm(s0);
  for (size_t n = 0; n < s.length(); n++) { uint8_t ch = s[n]; bool pl = ch >= 2 && ch <= 10; const uint8_t* g = pl ? FPL[ch - 2] : glyph5(s[n]);
    for (int j = 0; j < (pl ? 8 : 7); j++) for (int i = 0; i < 5; i++) if (g[j] & (16 >> i)) rect(x + n * 6 * k + i * k, y + j * k, k, k, c); }
}
// napis wyśrodkowany w cx: gdy się nie mieści, mniejsza czcionka, potem 3×5, a na końcu przewijanie
static int avail(int cx) { return 2 * min(cx, W - cx); }
static void roll(int n, int cx, int w, const std::function<void(int)>& dr) { int a = cl0, b = cl1, x0 = cx - w / 2, L = n + 16, off = max(0, (int)(millis() % (uint32_t)(L * 45 + 1500)) - 1500) / 45; cl0 = x0; cl1 = x0 + w; dr(x0 - off); dr(x0 - off + L); cl0 = a; cl1 = b; }
#include "font_gruba.h"
static const GlB* glyphB(uint8_t ch) { if (ch == 5) return &FBL; char c = ch >= 2 && ch <= 10 ? PLBASE[ch - 2] : (char)toupper(ch); const GlB* sp = nullptr; for (const GlB& q : FB) { if (q.c == c) return &q; if (q.c == ' ') sp = &q; } return sp; }
int twM(const String& s0) { String s = norm(s0); int w = 0; for (size_t i = 0; i < s.length(); i++) w += glyphB(s[i])->w + 2; return max(0, w - 2); }
void textM(const String& s0, int x, int y, RGB c) { HL(s0);   // krój pogrubiony; znaki 2–10: Ą Ć Ę Ł Ń Ó Ś Ź Ż
  String s = norm(s0); for (size_t n = 0; n < s.length(); n++) { uint8_t ch = s[n]; const GlB* q = glyphB(ch); for (int j = 0; j < 10; j++) for (int i = 0; i < q->w; i++) if (q->r[j] & (128 >> i)) px(x + i, y + j, c);
    int m = x + q->w / 2; if (ch == 2 || ch == 4) { rect(x + q->w - 3, y + 10, 2, 1, c); rect(x + q->w - 2, y + 11, 2, 1, c); } else if (ch == 10) rect(m - 1, y - 3, 2, 2, c); else if (ch >= 3 && ch <= 9 && ch != 5) { rect(m, y - 3, 2, 1, c); rect(m - 1, y - 2, 2, 1, c); }
    x += q->w + 2; } }
void textC(const String& s, int cx, int y, int k, RGB c) {
  int av = avail(cx); if (tw(s, k) <= av || av < 40) { text(s, cx - tw(s, k) / 2, y, k, c); return; }
  for (int q = k - 1; q >= 1; q--) if (tw(s, q) <= av) { text(s, cx - tw(s, q) / 2, y + (7 * k - 7 * q) / 2, q, c); return; }
  int y2 = y + (7 * k - 7) / 2; if (tw3(s) <= av) { text3(s, cx - tw3(s) / 2, y2 + 1, c); return; }
  roll(tw(s, 1), cx, av - 2, [&](int x) { text(s, x, y2, 1, c); }); }
int fitK(const String& s, int maxk, int w) { for (int k = maxk; k > 1; k--) if (tw(s, k) <= w) return k; return 1; }
int tw3(const String& s0) { String s = norm(s0); return s.length() * 4 - 1; }
void text3(const String& s0, int x, int y, RGB c) { HL(s0); String s = norm(s0);
  for (size_t n = 0; n < s.length(); n++) { uint8_t ch = s[n]; const uint8_t* g = glyph3(ch >= 2 && ch <= 10 ? PLBASE[ch - 2] : s[n]); for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (g[j] & (4 >> i)) px(x + n * 4 + i, y + j, c); } }
void text3C(const String& s, int cx, int y, RGB c) { int av = avail(cx), n = tw3(s); if (n <= av || av < 40) { text3(s, cx - n / 2, y, c); return; } roll(n, cx, av - 2, [&](int x) { text3(s, x, y, c); }); }
// napis w polu o szerokości w: mieści się – stoi, za długi – przewija się wewnątrz pola
void textCW(const String& s, int w, int cx, int y, RGB c) { int n = tw(s, 1); if (n <= w) text(s, cx - n / 2, y, 1, c); else if (w > 8) roll(n, cx, w, [&](int x) { text(s, x, y, 1, c); }); }
void textL(const String& s, int w, int x0, int y, RGB c) { int n = tw(s, 1); if (n <= w) text(s, x0, y, 1, c); else if (w > 8) roll(n, x0 + w / 2, w, [&](int x) { text(s, x, y, 1, c); }); }
void text3CW(const String& s, int w, int cx, int y, RGB c) { int n = tw3(s); if (n <= w) text3(s, cx - n / 2, y, c); else if (w > 8) roll(n, cx, w, [&](int x) { text3(s, x, y, c); }); }
void text3L(const String& s, int w, int x0, int y, RGB c) { int n = tw3(s); if (n <= w) text3(s, x0, y, c); else if (w > 8) roll(n, x0 + w / 2, w, [&](int x) { text3(s, x, y, c); }); }
void textM(const String* s, const RGB* c, int n, int w, int x0, int y) {   // duże, a gdy się nie mieszczą – małe, w ostateczności przewijane
  int a = 0, b = 0; for (int i = 0; i < n; i++) { a += tw(s[i], 1) + (i ? 9 : 0); b += tw3(s[i]) + (i ? 7 : 0); }
  if (a <= w) { for (int i = 0; i < n; i++) { if (i) { text3("+", x0 - 6, y + 1, GRY); } text(s[i], x0, y, 1, c[i]); x0 += tw(s[i], 1) + 9; } return; }
  auto draw = [&](int x) { for (int i = 0; i < n; i++) { if (i) text3("+", x - 5, y + 1, GRY); text3(s[i], x, y + 1, c[i]); x += tw3(s[i]) + 7; } }; if (b <= w) draw(x0); else if (w > 8) roll(b, x0 + w / 2, w, draw); }
void arrow(int x, int y, bool up, int n, RGB c) { for (int j = 0; j < n; j++) { int w = up ? j : n - 1 - j; rect(x - w, y + j, 2 * w + 1, 1, c); } }
String pad2(int v) { return v < 10 ? "0" + String(v) : String(v); }
