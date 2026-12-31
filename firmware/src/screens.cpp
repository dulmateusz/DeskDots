// DeskDots – ekrany (port z symulatora)
#include "gfx.h"
#include <time.h>
#include <qrcode.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>

static uint32_t t = 0;                 // millis() bieżącej klatki
String previewId; uint32_t previewUntil = 0; String currentId;
static bool one() { return cfg.panels == 1; }
static const int SPL = 64;
static int R2() { return (SPL + min(W, 128)) / 2; }
static int RF() { return (SPL + W) / 2; }
static int rwF() { return W - SPL - 4; }
static const int rw2 = 60;
typedef void (*IconFn)(int cx, int cy); static void infoW(const String& title, RGB tc, IconFn icon, const String& big, RGB bc, const String& l1, RGB c1, const String& l2, RGB c2, float bar = -1); static void icThermo(int cx, int cy); static void icDropI(int cx, int cy); static void icAirI(int cx, int cy); static void icManI(int cx, int cy);
static void glow(int x0, int x1, RGB c, float f = .17f);
static String MNN(int i); static const char* holOn(long dn); static int co2W(); static int co2A(); static int humLo(); static int humHi(); static void cBarW(); static void cSecW(); static void cAnaW(); static void cAmPmW(); static void cKidW(); static void cDayW(); static void dMoonW();  static void wNowW(); static void wHourW(); static void wAllW(); static void w24W(); static void wRainW(); static void wWindW(); static void wHumW(); static void wAirW(); static void wSunW(); static void wFeelW(); static void wWeekW(); static void wTmrwW(); static void wPressW(); static void cityL(int x, int y, int w, RGB c); static void hTempW(); static void hHumW(); static void hCo2W(); static void hLightW(); static void hPressW(); static void hVocW(); static void hDeskW(); static void hRadarW(); static void hAllW(); static void hComfW(); static void hMoldW(); static void hInOutW(); static void hLevelW(float ro, float pi_); static void fFxW(); static void fConvW(); static void fCryptoW(); static void fMetW(); static void fWorldW(); static void hTrashW(); static void hTrash2W(); static void hTrash3W(); static void hTrash4W(); static void hCommuteW(const int* idx, int n); static void mGoalW(long goal); static void mYtVW(); static void icPlay(int x, int y); static void icLive(int x, int y); static void tBikeW(); static void depListW(Dep* D, int n, int kind); static void tNextW(bool leave); static void tAlertW();
static bool blinkOn = true;   // „Miganie” w ustawieniach powiadomień; wyłączone = wszystko świeci stale
static bool blink() { return !blinkOn || (t / 280) % 2 == 0; }
static bool bl5() { return !blinkOn || (t / 500) % 2 == 0; }
static String curKey;   // rysowany ekran z numerem wystąpienia, np. „w_24~2” (ten sam ekran dodany drugi raz)

static const char* DN_PL[] = {"NIEDZIELA","PONIEDZIAŁEK","WTOREK","ŚRODA","CZWARTEK","PIĄTEK","SOBOTA"};
static const char* DN_EN[] = {"SUNDAY","MONDAY","TUESDAY","WEDNESDAY","THURSDAY","FRIDAY","SATURDAY"};
static const char* DS_PL[] = {"ND","PN","WT","ŚR","CZ","PT","SB"};
static const char* DS_EN[] = {"SU","MO","TU","WE","TH","FR","SA"};
static const char* MN_PL[] = {"STYCZNIA","LUTEGO","MARCA","KWIETNIA","MAJA","CZERWCA","LIPCA","SIERPNIA","WRZEŚNIA","PAŹDZIERNIKA","LISTOPADA","GRUDNIA"};
static const char* MN_EN[] = {"JANUARY","FEBRUARY","MARCH","APRIL","MAY","JUNE","JULY","AUGUST","SEPTEMBER","OCTOBER","NOVEMBER","DECEMBER"};
static const char* MS_PL[] = {"STY","LUT","MAR","KWI","MAJ","CZE","LIP","SIĘ","WRZ","PAŹ","LIS","GRU"};
static const char* MS_EN[] = {"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
static bool en() { return cfg.lang == "en"; }
static void mYt(); static void mYtV(); static void mGoal(); static void sUpd2(); static void sUpd3(); static void sUpd4(); static void sUpd5(); static void sUpd6(); static void sUpd7(); static void sUpd8();
static void binS(int x, int y, int w, int h, RGB c); static RGB trTc(const char* id); static void trNames(const char* const* f, int n, int w, int x, int y); struct XCache { JsonVariantConst operator[](const char* k) const; JsonVariantConst operator[](const String& k) const { return (*this)[k.c_str()]; } }; static XCache& X(); static long dayNum(int y, int m, int d); static bool isHandl(long dn); static void binI(int x, int y, int w, int h, RGB c);
static String DN(int i) { return en() ? DN_EN[i] : DN_PL[i]; }
static String DS(int i) { return en() ? DS_EN[i] : DS_PL[i]; }
static String MN(int i) { return en() ? MN_EN[i] : MN_PL[i]; }
static String MS(int i) { return en() ? MS_EN[i] : MS_PL[i]; }

static struct tm now; static bool timeOk = false; static int msec = 0;
static bool xmasOn = false;   // motyw świąteczny teraz (ustawiane w screensLoop)
static RGB clkCol() { return WARM; }
static RGB tcol(float v) { return v <= 0 ? RGB{170,215,255} : RGB{255,200,120}; }
static String nf(float v, int dec);   // liczba z kropką i spacjami tysięcy
static String deg(float v) { return String((int)lroundf(v)) + "\xC2\xB0"; }
static String dateShort() { return DS(now.tm_wday) + " " + pad2(now.tm_mday) + "." + pad2(now.tm_mon + 1); }
static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int isoWeek() { char b[4]; strftime(b, 4, "%V", &now); return atoi(b); }
static bool cityOwn = false;   // ekran sam pokazał nazwę miejsca
static String cityShort() {   // skrót miejsca wpisany w panelu (wxSh: „Nazwa=SKRÓT|…”), a bez niego np. „S. FRANCISCO”
  String m = X()["wxSh"] | "", n = LOCS[wxi].name; for (int a = 0; a < (int)m.length(); ) { int b = m.indexOf('|', a); if (b < 0) b = m.length(); String q = m.substring(a, b); a = b + 1; int e = q.indexOf('='); if (e > 0 && q.substring(0, e) == n && e + 1 < (int)q.length()) { q = q.substring(e + 1); q.toUpperCase(); return q; } }
  int sp = n.indexOf(' '); n.toUpperCase(); if (sp > 1) { int l = (uint8_t)n[0] >= 0xC0 ? 2 : 1; n = n.substring(0, l) + ". " + n.substring(sp + 1); } return n; }
static void cityFit(int w, int cx, int y, RGB c, bool big) {   // cała nazwa → mniejsza czcionka → skrót → przewijanie
  cityOwn = true; String n = LOCS[wxi].name, s = cityShort(); n.toUpperCase();
  if (big && tw(n, 1) <= w) textCW(n, w, cx, y, c); else if (tw3(n) <= w) text3CW(n, w, cx, y + big, c); else if (big && tw(s, 1) <= w) textCW(s, w, cx, y, c); else text3CW(s, w, cx, y + big, c); }
static String cityU() { cityOwn = true; String c = LOCS[wxi].name; c.toUpperCase(); return c; }
static bool wxCyc(const char* id) { return (id[0] == 'w' && id[1] == '_') || !strcmp(id, "x_wx"); }
// miejsca pogody wybrane dla ekranu: wxSel = "w_24:Gdańsk;Dubaj|w_hour:Dubaj"; brak wpisu = wszystkie (gdy przełączanie jest włączone) albo główne
static bool wxOwn = false;   // rysowany ekran ma własny wybór – wtedy zawsze podpisujemy miejsce
static int wxPlaces(const char* id, uint8_t* o) { wxOwn = false; const char* s = X()["wxSel"] | ""; size_t l = strlen(id); int n = 0; while (*s) { const char* e = strchr(s, '|'); size_t z = e ? e - s : strlen(s); if (z > l && !strncmp(s, id, l) && s[l] == ':') { String v = ";"; for (size_t i = l + 1; i < z; i++) v += s[i]; v += ";"; v.toUpperCase(); for (int i = 0; i < locN; i++) { String q = ";" + LOCS[i].name + ";"; q.toUpperCase(); if (v.indexOf(q) >= 0) o[n++] = i; } break; } if (!e) break; s = e + 1; }
  if (n) { wxOwn = true; return n; } if (!cfg.wxCycle || locN < 2) { o[0] = 0; return 1; } for (int i = 0; i < locN; i++) o[i] = i; return locN; }
static bool cityOn() { return locN > 1 && (cfg.wxCycle || wxOwn); }
static int cityHd(int cx = -1, int w = 0) { if (!cityOn()) return 0; cityFit(w ? w : W - 4, cx < 0 ? W / 2 : cx, 1, AMB, false); return 6; }
static bool eF = false;   // ekran nie ma nic do pokazania – pętla go pomija
static void noData() { eF = true; textC(T("BRAK DANYCH","NO DATA"), W / 2, 22, 1, GRY); cityFit(W - 4, W / 2, 36, SOFT, true); }

// ---------- ikony ----------
static void sunI(int cx, int cy, int r) { disc(cx, cy, r, YEL); for (int a = 0; a < 8; a++) { float s = sinf(a * PI / 4), c = cosf(a * PI / 4); for (int d = r + 2; d <= r + 3 + r / 4; d++) px(lroundf(cx + c * d), lroundf(cy + s * d), YEL); } }
static void cloud(int cx, int cy, int s) { RGB c{200,205,215}; disc(cx - 4 * s, cy + s, 3 * s, c); disc(cx + 4 * s, cy + s, 3 * s, c); disc(cx, cy - s, 4 * s, c); rect(cx - 7 * s, cy + s, 14 * s + 1, 3 * s, c); }
static void fall(int cx, int top, int s, RGB c, int len) { for (int i = 0; i < 6; i++) { int x = cx - 6 * s + i * lroundf(2.5f * s); int y = top + (int)(t / 120.0f * (1 + i % 2) + i * 7) % len; px(x, y, c); if (s > 1) { px(x + 1, y, c); } } }
static const char* wxKind(int code, bool day) {
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "snow";
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82) || code >= 95) return "rain";
  if (code <= 1) return day ? "sun" : "cloud"; if (code == 2) return "pc"; return "cloud"; }
static void wxIcon(const char* k, int cx, int cy, int s) {
  if (!strcmp(k, "sun")) { sunI(cx, cy, 3 + s * 2); return; }
  if (!strcmp(k, "pc")) sunI(cx + 3 * s, cy - 3 * s, 2 + s * 2);
  cloud(cx, cy, s);
  if (!strcmp(k, "snow")) fall(cx, cy + 4 * s + 2, s, WHT, 8 * s);
  if (!strcmp(k, "rain")) fall(cx, cy + 4 * s + 2, s, BLU, 8 * s);
}
static void tree(int cx, int b, int h) {
  int third = (h + 2) / 3;
  for (int j = 0; j < h; j++) { int w = lroundf((j % third) * 0.8f + j * 0.28f); rect(cx - w, b - h + j, 2 * w + 1, 1, RGB{20,150,50}); }
  rect(cx - 1, b, 3, max(2, h / 8), RGB{120,70,30}); px(cx, b - h - 1, YEL);
  for (int i = 0; i < h / 3; i++) { int j = 3 + (i * 7) % (h - 4), w = lroundf((j % third) * 0.8f + j * 0.28f), x = cx - w + (i * 5) % (2 * w + 1);
    int k = (t / 400 + i) % 3; px(x, b - h + j, k == 0 ? RED : (i % 2 ? YEL : CY)); }
}
static int qrSize(const String& txt) { for (uint8_t v = 2; v <= 4; v++) { QRCode q; uint8_t buf[200]; if (qrcode_initText(&q, buf, v, ECC_LOW, txt.c_str()) == 0) return q.size; } return 33; }   // bok kodu w modułach – do wyśrodkowania
static void qrDraw(const String& txt, int x, int y, int sc) {
  for (uint8_t v = 2; v <= 4; v++) {
    QRCode q; uint8_t buf[200];
    if (qrcode_initText(&q, buf, v, ECC_LOW, txt.c_str()) == 0) {
      rect(x - 2, y - 2, q.size * sc + 4, q.size * sc + 4, WHT);
      for (int r = 0; r < q.size; r++) for (int c = 0; c < q.size; c++) if (qrcode_getModule(&q, c, r)) rect(x + c * sc, y + r * sc, sc, sc, BLK);
      return; }
  }
}

// ---------- zegar ----------
static void cBig() { 
  String s = timeOk ? pad2(now.tm_hour) + (now.tm_sec % 2 ? ":" : " ") + pad2(now.tm_min) : "--:--";
  int k = 1; for (int q = 8; q >= 1; q--) if (tw(s, q) <= W - 4 && 7 * q <= 46) { k = q; break; }
  int y = (H - 7 * k - 11) / 2; textC(s, W / 2, y, k, clkCol()); textC(dateShort(), W / 2, y + 7 * k + 5, 1, GRY);
}
static void cBar() { if (W > 128) { cBarW(); return; }
  int k = cfg.panels == 1 ? 2 : cfg.panels == 2 ? 3 : 4, y = cfg.panels == 3 ? 6 : 8;
  textC(pad2(now.tm_hour) + (now.tm_sec % 2 ? ":" : " ") + pad2(now.tm_min), W / 2, y, k, clkCol());
  int yd = y + 7 * k + 5; textC(dateShort(), W / 2, yd, 1, GRY);
  int bw = W - 16; rect(8, yd + 12, bw, 2, DIM); rect(8, yd + 12, lroundf(bw * (now.tm_sec + msec / 1000.0f) / 60), 2, AMB);
  if (xmasOn && cfg.panels > 1) { tree(9, 60, 18); tree(W - 10, 60, 18); }
}
static void cSec() { if (W > 128) { cSecW(); return; }
  String hm = pad2(now.tm_hour) + ":" + pad2(now.tm_min), ss = ":" + pad2(now.tm_sec);
  int k = 1; for (int q = 5; q >= 1; q--) if (tw(hm + ss, q) <= W - 4) { k = q; break; }
  int x = (W - tw(hm + ss, k)) / 2, y = (H - 7 * k) / 2 - (one() ? 6 : 4);
  text(hm, x, y, k, clkCol()); text(ss, x + hm.length() * 6 * k, y, k, AMB); textC(DN(now.tm_wday), W / 2, y + 7 * k + 5, 1, GRY);
}
static void cAna() { if (W > 128) { cAnaW(); return; }
  int cx = 32, cy = 32, r = 29; float h = now.tm_hour % 12, m = now.tm_min, s = now.tm_sec + msec / 1000.0f;
  ring(cx, cy, r, RGB{70,70,80});
  for (int i = 0; i < 12; i++) { float q = i * PI / 6; int r1 = i % 3 ? r - 3 : r - 6; line(cx + cosf(q) * r1, cy + sinf(q) * r1, cx + cosf(q) * (r - 1), cy + sinf(q) * (r - 1), i % 3 ? GRY : WHT, i % 3 ? 1 : 2); }
  auto hand = [&](float a, float len, RGB c, int th) { line(cx, cy, cx + sinf(a) * len, cy - cosf(a) * len, c, th); };
  hand((h + m / 60) * PI / 6, r * 0.5f, WHT, 2); hand((m + s / 60) * PI / 30, r * 0.78f, clkCol(), 2); hand(s * PI / 30, r * 0.88f, RED, 1); disc(cx, cy, 2, AMB);
  if (!one()) { int c = RF(), w = rwF(); String str = pad2(now.tm_hour) + ":" + pad2(now.tm_min); int k = fitK(str, 3, w);
    textC(str, c, 6, k, clkCol()); textC(DN(now.tm_wday), c, 6 + 7 * k + 6, cfg.panels == 3 ? fitK(DN(now.tm_wday), 2, w) : 1, GRY);
    textC(String(now.tm_mday) + " " + MN(now.tm_mon), c, 52, 1, RGB{100,100,108}); }
}
static void cAmPm() { if (W > 128) { cAmPmW(); return; }
  int h12 = now.tm_hour % 12; if (!h12) h12 = 12; String str = String(h12) + (now.tm_sec % 2 ? ":" : " ") + pad2(now.tm_min), ap = now.tm_hour < 12 ? "AM" : "PM";
  int k = 1; for (int q = 7; q >= 1; q--) if (tw(str, q) + tw(ap, max(1, q >> 1)) + 4 <= W - 4 && 7 * q <= 46) { k = q; break; }
  int k2 = max(1, k >> 1), tot = tw(str, k) + 4 + tw(ap, k2), x = (W - tot) / 2, y = (H - 7 * k - 11) / 2;
  text(str, x, y, k, clkCol()); text(ap, x + tw(str, k) + 4, y, k2, AMB); textC(dateShort(), W / 2, y + 7 * k + 5, 1, GRY);
}
static const char* SEG[] = {"abcdef","bc","abged","abgcd","fgbc","afgcd","afgedc","abc","abcdefg","abcdfg"};
static void seg7(int x, int y, int w, int h, int th, int dg, RGB c, RGB off) {
  float m = (h - 3 * th) / 2.0f; const char* on = SEG[dg];
  struct { char k; float a, b, c, d; } S[] = {{'a',x + th,y,w - 2 * th,th},{'b',x + w - th,y + th,th,m},{'c',x + w - th,y + 2 * th + m,th,m},{'d',x + th,y + h - th,w - 2 * th,th},{'e',x,y + 2 * th + m,th,m},{'f',x,y + th,th,m},{'g',x + th,y + th + m,w - 2 * th,th}};
  for (auto& s : S) rect(lroundf(s.a), lroundf(s.b), lroundf(s.c), lroundf(s.d), strchr(on, s.k) ? c : off);
}
static void cSeg() {
  int dg[4] = {now.tm_hour / 10, now.tm_hour % 10, now.tm_min / 10, now.tm_min % 10}, gap = one() ? 2 : 4, col = 6;
  int dh = one() ? 30 : cfg.panels == 2 ? 44 : 50, dw = min((int)lroundf(dh * 0.56f), (W - 8 - col - 3 * gap) / 4), th = max(2, (int)lroundf(dh / 10.0f));
  int tot = 4 * dw + 3 * gap + col, x = (W - tot) / 2, y0 = (H - dh) / 2 - (one() ? 6 : 0); RGB c{255,40,30}, off{45,8,8};
  for (int i = 0; i < 4; i++) { seg7(x, y0, dw, dh, th, dg[i], c, off); x += dw + gap;
    if (i == 1) { if (now.tm_sec % 2) { rect(x + 1, y0 + lroundf(dh * 0.3f), th, th, c); rect(x + 1, y0 + lroundf(dh * 0.65f), th, th, c); } x += col; } }
  if (one()) textC(dateShort(), 32, y0 + dh + 5, 1, GRY);
}
static void cBin() {
  int v[3] = {now.tm_hour, now.tm_min, now.tm_sec}, cols[6]; for (int i = 0; i < 3; i++) { cols[2 * i] = v[i] / 10; cols[2 * i + 1] = v[i] % 10; }
  if (W > 128) { static const RGB CO[3] = {CY, GRN, AMB}; const char* lb[3] = {T("GODZINY","HOURS"), T("MINUTY","MINUTES"), T("SEKUNDY","SECONDS")}; for (int i = 0; i < 6; i++) { int x = 6 + (i / 2) * 64 + (i % 2) * 20, w = 17; for (int b = 0; b < 4; b++) { bool on = (cols[i] >> (3 - b)) & 1; rect(x, 2 + b * 13, w, 11, on ? CO[i / 2] : RGB{30,30,38}); } } for (int i = 0; i < 3; i++) { text(pad2(v[i]), 50 + i * 64 - (i == 2 ? 0 : 0), 45, 1, CO[i]); text3(lb[i], 6 + i * 64, 57, GRY); } return; }
  int s = one() ? 7 : 9, g = one() ? 2 : 3, gg = one() ? 3 : 8, bw = 6 * s + 5 * g + 2 * gg, x0 = (W - bw) / 2, y0 = one() ? 6 : 3;
  RGB COL[6] = {CY, CY, GRN, GRN, AMB, AMB}; int x = x0;
  for (int i = 0; i < 6; i++) { for (int b = 0; b < 4; b++) { bool on = (cols[i] >> (3 - b)) & 1; rect(x, y0 + b * (s + g), s, s, on ? COL[i] : RGB{48,48,56}); } x += s + g + (i % 2 ? gg : 0); }
  int yl = y0 + 4 * (s + g) + 2; const char* lb[3] = {"H","M","S"};
  for (int i = 0; i < 3; i++) text3C(lb[i], x0 + i * (2 * s + g + gg) + s + g / 2, yl, GRY);
  if (!one()) text3(pad2(v[0]) + ":" + pad2(v[1]) + ":" + pad2(v[2]), 2, 57, RGB{90,90,96});
}
static void cPong() {
  RGB g{80,80,86}; textC(pad2(now.tm_hour), W / 4, 3, 2, g); textC(pad2(now.tm_min), W * 3 / 4, 3, 2, g);
  for (int y = 0; y < H; y += 4) rect(W / 2, y, 1, 2, DIM);
  auto tri = [](float v, float m) { float q = fmodf(v, 2 * m); return q < m ? q : 2 * m - q; };
  int bx = lroundf(3 + tri(t / 25.0f, W - 8)), by = lroundf(1 + tri(t / 37.0f, H - 4));
  rect(bx, by, 2, 2, WHT); rect(1, constrain(by - 5, 0, H - 12), 2, 12, CY); rect(W - 3, constrain((int)lroundf(by - 5 + sinf(t / 300.0f) * 3), 0, H - 12), 2, 12, RGB{255,120,180});
}
// ---------- data ----------
static void dDay() {
  int i = now.tm_wday; bool wk = i == 0 || i == 6; RGB dc = wk ? RGB{255,90,90} : WHT;
  if (one()) { textC(tw(DN(i), 1) <= 62 ? DN(i) : DS(i), 32, 3, 1, dc); textC(String(now.tm_mday), 32, 13, 3, WHT); textC(MS(now.tm_mon), 32, 38, 1, GRY); }
  else { textC(String(now.tm_mday), 3 + (W - 8) / 7, 8, cfg.panels == 2 ? 3 : 4, WHT); int c = RF(), w = rwF(); int k = fitK(DN(i), 2, w); textC(DN(i), c, 5, k, dc);
    int y2 = 5 + 7 * k + 5, k2 = fitK(MN(now.tm_mon), 2, w); textC(MN(now.tm_mon), c, y2, k2, GRY);
    if (y2 + 7 * k2 + 4 + 7 <= 44) textC(String(now.tm_year + 1900), c, y2 + 7 * k2 + 4, 1, RGB{90,90,95}); }
  int cw = (W - 8) / 7, y = one() ? 52 : 46;
  for (int j = 0; j < 7; j++) { int di = (j + 1) % 7; rect(4 + j * cw, y, cw - 2, one() ? 6 : 4, di == i ? WHT : j >= 5 ? RGB{150,35,35} : DIM);
    if (!one()) textC(DS(di), 4 + j * cw + (cw - 2) / 2, 55, 1, di == i ? WHT : GRY); }
}
static void dCard() {
  int cw = one() ? 52 : 56, x = one() ? 6 : 4, y = one() ? 3 : 4;
  if (W > 128) { glow(0, W, RGB{200,60,60}, .13f); }
  rect(x, y, cw, 14, RGB{200,30,30}); text3C(MS(now.tm_mon) + " " + String(now.tm_year + 1900), x + cw / 2, y + 5, WHT);
  rect(x, y + 14, cw, one() ? 44 : 42, RGB{28,28,32}); textC(String(now.tm_mday), x + cw / 2, y + (one() ? 19 : 17), one() ? 3 : 4, WHT);
  text3C(DS(now.tm_wday), x + cw / 2, y + (one() ? 50 : 48), now.tm_wday % 6 == 0 ? RGB{255,90,90} : GRY);
  if (W > 128) { int x0 = 70, w = W - x0 - 4, tot = isLeap(now.tm_year + 1900) ? 366 : 365; String d = DN(now.tm_wday); int k = fitK(d, 3, w); text(d, x0, k == 3 ? 5 : 9, k, now.tm_wday % 6 == 0 ? RGB{255,90,90} : WHT); text(String(T("TYDZIEŃ ","WEEK ")) + isoWeek(), x0, 33, 1, AMB); String s = String(T("DZIEŃ ","DAY ")) + (now.tm_yday + 1) + "/" + tot; text3(s, x0, 47, GRY); String p = String((now.tm_yday + 1) * 100 / tot) + "%"; text3(p, W - 5 - tw3(p), 47, GRY); rect(x0, 56, w, 4, RGB{34,34,40}); rect(x0, 56, w * (now.tm_yday + 1) / tot, 4, AMB); return; }
  if (!one()) { int c = RF(), w = rwF(); textC(DN(now.tm_wday), c, 6, fitK(DN(now.tm_wday), 2, w), now.tm_wday % 6 == 0 ? RGB{255,90,90} : WHT);
    textC(String(T("TYDZIEŃ ","WEEK ")) + isoWeek(), c, 30, 1, AMB);
    textC(String(T("DZIEŃ ","DAY ")) + (now.tm_yday + 1) + "/" + (isLeap(now.tm_year + 1900) ? 366 : 365), c, 42, 1, GRY); }
}
static void dMonth() { 
  int y = now.tm_year + 1900, m = now.tm_mon; struct tm f = now; f.tm_mday = 1; mktime(&f); int first = (f.tm_wday + 6) % 7;
  static const int DIM_[] = {31,28,31,30,31,30,31,31,30,31,30,31}; int dim = DIM_[m] + (m == 1 && isLeap(y) ? 1 : 0), cw = 9, x0 = 1, y0 = 1;
  const char* hd = en() ? "MTWTFSS" : "PWSCPSN";
  for (int i = 0; i < 7; i++) text3C(String(hd[i]), x0 + i * cw + 4, y0, i >= 5 ? RGB{255,90,90} : GRY);
  for (int n = 1; n <= dim; n++) { int i = first + n - 1, cx = x0 + (i % 7) * cw + 4, cy = y0 + 8 + (i / 7) * 9; bool wk = i % 7 >= 5 || holOn(dayNum(y, m + 1, n));
    bool hd = (X()["tradeMark"] | true) && isHandl(dayNum(y, m + 1, n));
    if (n == now.tm_mday) { rect(cx - 4, cy - 2, cw, 9, AMB); text3C(String(n), cx, cy, BLK); } else if (hd) { rect(cx - 4, cy - 2, cw, 9, RGB{0,90,60}); text3C(String(n), cx, cy, RGB{120,255,170}); } else text3C(String(n), cx, cy, wk ? RGB{220,80,80} : RGB{190,190,196}); }
  if (!one()) { int c = RF(), w = rwF(); textC(MNN(m), c, 8, fitK(MNN(m), 2, w), WHT); textC(String(y), c, 34, 2, AMB); textC(String(T("TYDZIEŃ ","WEEK ")) + isoWeek(), c, 53, 1, GRY); }
}
static void dYear() { 
  int y = now.tm_year + 1900, doy = now.tm_yday + 1, tot = isLeap(y) ? 366 : 365, pct = doy * 100 / tot;
  String s1 = String(T("TYDZIEŃ ","WEEK ")) + isoWeek(); textC(s1, W / 2, 4, fitK(s1, 2, W - 4), WHT);
  String s2 = String(T("DZIEŃ ","DAY ")) + doy + "/" + tot; if (tw(s2, 1) <= W - 4) textC(s2, W / 2, 24, 1, GRY); else text3C(s2, W / 2, 26, GRY);
  rect(4, 38, W - 8, 8, DIM); rect(4, 38, lroundf((W - 8) * (float)doy / tot), 8, AMB);
  textC(String(y) + "  " + pct + "%", W / 2, 52, 1, AMB);
}
// ---------- pogoda ----------
static void wNow() { if (W > 128) { wNowW(); return; }
  if (!wx.ok) { noData(); return; } const char* k = wxKind(wx.code, wx.day);
  if (one()) { wxIcon(k, 32, 9, 1); textC(deg(wx.t), 32, 26, 3, tcol(wx.t)); cityFit(62, 32, 54, AMB, true); return; }
  wxIcon(k, 24, 18, 2); int c = R2(); textC(deg(wx.t), c, 4, 3, tcol(wx.t)); textC("MIN " + deg(wx.tmin), c, 30, 1, BLU); textC("MAX " + deg(wx.tmax), c, 40, 1, RGB{255,180,120});
  if (cfg.panels == 3) cityFit(124, 66, 54, AMB, true); else cityFit(62, c, 54, AMB, true);
  if (cfg.panels == 3) { textC(T("ZA 3H","IN 3H"), 160, 3, 1, GRY); textC(deg(wx.hourly[3]), 160, 30, 2, tcol(wx.hourly[3])); cloud(160, 17, 1);
    textC(String(T("OPADY ","RAIN ")) + wx.rain[3] + "%", 160, 54, 1, CY); }
}
static void wBig() {
  if (!wx.ok) { noData(); return; } String s = deg(wx.t); int k = 1; for (int q = 7; q >= 1; q--) if (tw(s, q) <= W - (one() ? 4 : 52) && 7 * q <= 48) { k = q; break; }
 
  if (one()) { textC(s, 32, 8, k, tcol(wx.t)); cityFit(62, 32, 54, AMB, true); return; }
  if (W > 128) { glow(0, W, wx.t <= 0 ? RGB{70,130,230} : RGB{230,130,40}); wxIcon(wxKind(wx.code, wx.day), 34, 26, 3); text(s, 78, 4, 6, tcol(wx.t)); String o = String(T("ODCZUWALNA ","FEELS ")) + deg(wx.feel), m = deg(wx.tmin) + " / " + deg(wx.tmax); int x = W - 6 - tw(m, 1); text(m, x, 53, 1, GRY); text3L(o, x - 84, 78, 54, WHT); cityFit(68, 36, 54, AMB, true); return; }
  wxIcon(wxKind(wx.code, wx.day), 32, 24, 2); textC(s, RF(), (H - 7 * k) / 2 - 4, k, tcol(wx.t)); cityFit(rwF(), RF(), 56, AMB, true);
}
static void wHour() { if (W > 128) { wHourW(); return; }
  if (!wx.ok) { noData(); return; }
  bool co = cityOn(); String hd = (co && one() ? String("") : String(T("TERAZ ","NOW "))) + deg(wx.t); text(hd, 2, 2, 1, tcol(wx.t));
  if (co) { int w = W - tw(hd, 1) - 8, n = tw3(LOCS[wxi].name), r = min(n <= w ? n : tw3(cityShort()), w); cityFit(r, W - 2 - (r + 1) / 2, 3, AMB, false); } else if (!one()) text3("12H", W - tw3("12H") - 2, 3, GRY);
  float mn = 99, mx = -99; for (float v : wx.hourly) { mn = min(mn, v); mx = max(mx, v); } mn -= 1; mx += 1;
  int x0 = 4, x1 = W - 4, y0 = 16, y1 = 52; auto X = [&](int i) { return x0 + (x1 - x0) * i / 12.0f; }; auto Y = [&](float v) { return y1 - (y1 - y0) * (v - mn) / (mx - mn); };
  if (mn < 0 && mx > 0) for (int x = x0; x < x1; x += 2) px(x, lroundf(Y(0)), RGB{60,60,70});
  for (int i = 0; i < 12; i++) line(X(i), Y(wx.hourly[i]), X(i + 1), Y(wx.hourly[i + 1]), tcol(wx.hourly[i]), 2);
  for (int i = 0; i < 13; i += 3) { text3C(String((wx.hour0 + i) % 24), lroundf(X(i)), 57, GRY); px(lroundf(X(i)), y1 + 2, GRY); }
}
static void wFc() {
  if (!wx.ok) { noData(); return; } int k = cfg.panels == 1 ? 2 : cfg.panels == 2 ? 4 : 5; float cw = W / (float)k;
  for (int j = 0; j < k; j++) { int cx = lroundf(cw * j + cw / 2); textC(j ? DS((now.tm_wday + j) % 7) : String(T("DZIŚ","TODAY")), cx, 3, 1, j ? GRY : AMB);
    wxIcon(wxKind(wx.dcode[j], true), cx, 19, 1); textC(deg(wx.dmax[j]), cx, 40, 1, WHT); textC(deg(wx.dmin[j]), cx, 51, 1, BLU); }
}
static void wRain() { if (W > 128) { wRainW(); return; }
  if (!wx.ok) { noData(); return; } int mxp = 0; for (int i = 0; i < 12; i++) mxp = max(mxp, wx.rain[i]);
  String s = String(mxp) + "%"; text(s, W - tw(s, 1) - 2, 2, 1, WHT); bool co = cityOn(); if (co && one()) cityFit(W - tw(s, 1) - 8, 2 + (W - tw(s, 1) - 8) / 2, 3, AMB, false); else { text(T("OPADY","RAIN"), 2, 2, 1, CY); if (co) cityFit(W - 72, W / 2, 3, AMB, false); }
  int bw = (W - 8) / 12; for (int i = 0; i < 12; i++) { int h = lroundf(wx.rain[i] / 100.0f * 36); rect(4 + i * bw, 52 - h, bw - 1, h, mixc(RGB{40,80,160}, RGB{90,180,255}, wx.rain[i] / 100.0f)); }
  for (int i = 0; i < 12; i += 3) text3C(String((wx.hour0 + i) % 24), 4 + i * bw + bw / 2, 56, GRY);
}
static String dirName(int d) { static const char* N[] = {"N","NNE","NE","ENE","E","ESE","SE","SSE","S","SSW","SW","WSW","W","WNW","NW","NNW"}; return N[((d * 16 + 180) / 360) % 16]; }
static void wWind() { if (W > 128) { wWindW(); return; }
  if (!wx.ok) { noData(); return; } bool co = one() && cityHd(); int cx = one() ? 32 : 24, cy = co ? 26 : one() ? 22 : 32, r = co ? 15 : one() ? 18 : 20;
  ring(cx, cy, r, RGB{60,60,70}); text3C("N", cx, max(0, cy - r - 2), GRY);
  float a = wx.wdir * PI / 180, dx = sinf(a), dy = -cosf(a); line(cx + dx * r * 0.8f, cy + dy * r * 0.8f, cx - dx * r * 0.8f, cy - dy * r * 0.8f, CY, 2);
  float tx = cx - dx * r * 0.8f, ty = cy - dy * r * 0.8f; line(tx, ty, tx + dx * 6 + dy * 4, ty + dy * 6 - dx * 4, CY, 2); line(tx, ty, tx + dx * 6 - dy * 4, ty + dy * 6 + dx * 4, CY, 2);
  String spd = String((int)lroundf(wx.wind)), gu = String(T("PORYWY ","GUSTS ")) + (int)lroundf(wx.gust);
  if (one()) { textC(spd + " KM/H", 32, co ? 45 : 46, 1, WHT); textC(gu, 32, 56, 1, GRY); return; }
  int c = R2(); textC(T("WIATR","WIND"), c, 4, 1, GRY); textC(spd, c, 14, 3, WHT); textC("KM/H", c, 38, 1, WHT); textC(gu, c, 50, 1, AMB);
  if (cfg.panels == 3) { textC(dirName(wx.wdir), 160, 10, 3, CY); textC(String(wx.wdir) + "\xC2\xB0", 160, 40, 1, GRY); }
}
static void drop(int cx, int cy, int r, RGB c) { for (int j = 0; j < r * 2; j++) { int w = lroundf(sqrtf(j) * r / sqrtf(2 * r) * 1.1f); rect(cx - w, cy - 2 * r + j, 2 * w + 1, 1, c); } disc(cx, cy, r, c); }
static void wHum() { if (W > 128) { wHumW(); return; }
  if (!wx.ok) { noData(); return; } String hu = String(wx.hum) + "%", pr = String((int)lroundf(wx.press)) + " HPA";
  if (one()) { drop(14, 20, 7, CY); text(hu, 26, 10, 2, WHT); textC(pr, 32, 42, 1, GRY); return; }
  drop(32, 30, 10, CY); int c = R2(); textC(T("WILG","HUM"), c, 4, 1, GRY); textC(hu, c, 14, 3, WHT); textC(pr, c, 45, 1, AMB);
  if (cfg.panels == 3) { textC(T("PUNKT ROSY","DEW POINT"), 160, 4, 1, GRY); textC(deg(wx.dew), 160, 16, 3, BLU); }
}
static void wAir() { if (W > 128) { wAirW(); return; }
  if (!air.ok) { noData(); return; } static const RGB AQC[6] = {{80,240,230},{80,204,170},{240,230,65},{255,80,80},{150,0,50},{125,33,129}};
  int lv = air.aqi < 20 ? 0 : air.aqi < 40 ? 1 : air.aqi < 60 ? 2 : air.aqi < 80 ? 3 : air.aqi < 100 ? 4 : 5; RGB c = AQC[lv];
  const char* wpl[] = {"BDB","DOBRA","ŚREDNIA","ZŁA","B.ZŁA","FATAL"}, *wen[] = {"GOOD","FAIR","MODERATE","POOR","V.POOR","EXTREME"}; String word = en() ? wen[lv] : wpl[lv];
  if (one()) { textC("AQI", 32, 3, 1, GRY); textC(String(air.aqi), 32, 13, 3, c); textC(word, 32, 38, 1, c); }
  else { textC("AQI", 32, 4, 1, GRY); textC(String(air.aqi), 32, 16, 3, c); int cx = RF();
    textC("PM2.5  " + String((int)lroundf(air.pm25)), cx, 5, 1, WHT); textC("PM10  " + String((int)lroundf(air.pm10)), cx, 16, 1, WHT); textC(word, cx, 29, fitK(word, 2, rwF()), c); }
  int sw = (W - 8) / 6; for (int i = 0; i < 6; i++) rect(4 + i * sw, 55, sw - 2, 4, AQC[i]); arrow(4 + lv * sw + (sw - 2) / 2, 50, false, 4, WHT);
}
static void wSun() { if (W > 128) { wSunW(); return; }
  if (!wx.ok) { noData(); return; } int hm = now.tm_hour * 60 + now.tm_min;
  auto toMin = [](const String& s) { return s.length() >= 5 ? s.substring(0, 2).toInt() * 60 + s.substring(3, 5).toInt() : 0; };
  bool nextSet = hm >= toMin(wx.sunrise) && hm < toMin(wx.sunset); RGB sc = nextSet ? RGB{255,120,40} : YEL;
  auto half = [&](int cx, int cy, int r) { for (int y = -r; y <= 0; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r) px(cx + x, cy + y, sc);
    rect(cx - r - 5, cy + 1, 2 * r + 11, 1, AMB); for (int a = 1; a < 4; a++) { float q = -a * PI / 4; for (int d = r + 2; d <= r + 4; d++) px(lroundf(cx + cosf(q) * d), lroundf(cy + sinf(q) * d), YEL); } };
  if (one()) { half(32, 20, 9); textC(nextSet ? T("ZACHÓD","SUNSET") : T("WSCHÓD","SUNRISE"), 32, 30, 1, GRY); textC(nextSet ? wx.sunset : wx.sunrise, 32, 42, 2, sc); return; }
  half(24, 34, 13); int c = R2(); textC(T("WSCHÓD","SUNRISE"), c, 3, 1, GRY); textC(wx.sunrise, c, 12, 2, AMB); textC(T("ZACHÓD","SUNSET"), c, 33, 1, GRY); textC(wx.sunset, c, 42, 2, RGB{255,120,40});
  if (cfg.panels == 3) { textC(T("DZIEŃ","DAY"), 160, 4, 1, GRY); textC(String(wx.daylen / 3600) + "H" + pad2(wx.daylen % 3600 / 60) + "M", 160, 15, 2, WHT); }
}
// ---------- finanse ----------
static void fFx() {
  if (!fx.ok) { noData(); return; }
  if (!one()) { fFxW(); return; }
  if (one()) { textC(T("KURSY NBP","NBP RATES"), 32, 2, 1, GRY);
    for (int i = 0; i < min(fx.n, 4); i++) { text(fx.code[i] + " " + nf(fx.val[i], 2), 3, 14 + i * 12, 1, WHT); bool up = fx.val[i] >= fx.prev[i]; arrow(57, 14 + i * 12 + 1, up, 5, up ? GRN : RED); } return; }
  int rows = cfg.panels == 2 ? 3 : 4, st = cfg.panels == 2 ? 21 : 16;
  for (int i = 0; i < min(fx.n, rows); i++) { int y = (cfg.panels == 2 ? 3 : 1) + i * st; text(fx.code[i] + " " + nf(fx.val[i], 2), 6, y, 2, WHT);
    bool up = fx.val[i] >= fx.prev[i]; arrow(cfg.panels == 2 ? 116 : 112, y + 3, up, 8, up ? GRN : RED);
    if (cfg.panels == 3) { float d = fx.val[i] - fx.prev[i]; text((d >= 0 ? "+" : "") + String(d, 3), 128, y + 4, 1, up ? GRN : RED); } }
  if (cfg.panels == 3) text("NBP", 170, 1, 1, GRY);
}
// ---------- odliczanie ----------
static void lights(int y) { RGB L[4] = {RED, YEL, GRN, CY}; for (int x = 2; x < W; x += 6) px(x, y, L[(t / 350 + x / 6) % 4]); }
// ---------- połączenie / system ----------
// znak Wi-Fi: mały wachlarz i dwa smukłe łuki, ostre krawędzie (bez półcieni); (cx, cy) = dolny czubek, R = wysokość, lit = ile części świeci (0–3)
static void wifiArcs(int cx, int cy, int R, int lit, RGB c) { const RGB off{46,49,57};
  if (R < 11) { static const uint16_t B[8] = {0x1FC,0x202,0x4F9,0x104,0x070,0,0x070,0x020}; static const uint8_t P[8] = {2,2,1,1,1,0,0,0}; for (int j = 0; j < 8; j++) for (int i = 0; i < 11; i++) if (B[j] >> (10 - i) & 1) { int p = j == 2 && (i == 0 || i == 10) ? 2 : P[j]; px(cx - 5 + i, cy - 7 + j, p < lit ? c : off); } return; }   // mały: ostry wzór bez wygładzania
  const float th = max(1.0f, R * .062f), A = .80f; for (int y = -R - 2; y <= 2; y++) for (int x = -R; x <= R; x++) { float d = hypotf(x, y), a = fabsf(atan2f(x, -y)), best = 0; int k = -1;
    { float r1 = R * .27f, o = 1.2f, e = max(d - (r1 - o), (d * sinf(min(a, (float)PI / 2) - A) + (a > PI / 2 ? d : 0)) + o); float v = o - e + .5f; if (v > 0) { best = min(1.0f, v); k = 0; } }   // wachlarz
    for (int i = 1; i < 3; i++) { float r = R * (i == 1 ? .57f : .93f), q = a <= A ? fabsf(d - r) : hypotf(fabsf((float)x) - sinf(A) * r, y + cosf(A) * r), v = min(1.0f, th - q + .5f); if (v > best) { best = v; k = i; } }
    if (k >= 0 && best >= .5f) px(cx + x, cy + y, k < lit ? c : off); } }
static void sConn() {
  bool ok = WiFi.status() == WL_CONNECTED; RGB c = ok ? GRN : RED; String ip = WiFi.localIP().toString(), ssid = WiFi.SSID(); ssid.toUpperCase();
  int lit = !ok ? 0 : WiFi.RSSI() > -55 ? 4 : WiFi.RSSI() > -65 ? 3 : WiFi.RSSI() > -75 ? 2 : 1;
  if (one()) { wifiArcs(32, 22, 14, lit, c); textC(ok ? "WIFI OK" : T("BRAK WIFI","NO WIFI"), 32, 28, 1, c); textC(String(WiFi.RSSI()) + " DBM", 32, 39, 1, WHT); text3C(ip, 32, 52, GRY); return; }
  wifiArcs(24, 29, 20, lit, c); textC("WIFI", 24, 37, 1, WHT); textC(ok ? "OK" : "--", 24, 47, 1, c);
  textL(ssid, 71, 52, 3, WHT); text(String(WiFi.RSSI()) + " DBM", 52, 15, 1, WHT); text(ip, 52, 27, 1, AMB);
  if (W > 128) { text(cfg.host + ".LOCAL", 52, 39, 1, GRY); text3(String("V ") + FW_VERSION, 52, 53, AMB); } else { text3(cfg.host + ".LOCAL", 52, 40, GRY); text3(FW_VERSION, 52, 53, AMB); }
  if (cfg.panels == 3) { uint32_t up = millis() / 1000; textC(T("CZAS PRACY","UPTIME"), 160, 4, 1, GRY); textC(String(up / 86400) + "D", 160, 15, 2, WHT);
    textC(String(up / 3600 % 24) + "H " + pad2(up / 60 % 60) + "M", 160, 32, 1, WHT); textC(T("PAMIĘĆ","MEMORY"), 160, 45, 1, GRY); text3C(String(ESP.getFreeHeap() / 1024) + " KB", 160, 56, AMB); }
}
static void logoDots(int cx, int cy, int r, int n);
char previewBoot[12] = "", previewTheme[12] = "";   // wybór z panelu jeszcze przed zapisaniem
extern bool introOn;
static void sBoot() {   // logo z kropek + napis; wyglądy: dots, logo, wave, plain = kropki układają się w logo, scan, fade = wschód
  static uint32_t t0 = 0, last = 0; static String was; uint32_t m = millis(); String st = previewId == "s_boot" && previewBoot[0] ? String(previewBoot) : String((const char*)(X()["boot"] | "dots"));
  if (introOn) { if (!last) t0 = m; was = st; } else if (!last || m - last > 500 || st != was) { t0 = m; was = st; } last = m;   // animacja od zera przy każdym pokazaniu i po zmianie wyglądu
  float ph = min(1.0f, (introOn ? m - t0 : (m - t0) % 3400) / 2700.0f); const String s = "DESKDOTS"; const RGB L{245,245,245}; bool o = one(); int k = o ? 1 : fitK(s, 3, W - 48), y = o ? 10 : k == 3 ? 14 : 18, y1; int n = st == "logo" ? min(6, (int)(ph * 9)) : 6;
  if (o) { logoDots(32, 19, 4, n); textC(s, 32, 35, 1, L); y1 = 43; y = 10; } else { int tot = 40 + tw(s, k), x0 = (W - tot) / 2; logoDots(x0 + 17, y + lroundf(7 * k / 2.0f), 4, n); text(s, x0 + 40, y, k, L); y1 = y + 7 * k; if (k < 3) { y1 = max(y1, y + 7 * k / 2 + 10); y = max(0, y + 7 * k / 2 - 10); } }
  int m0 = max(0, y - 2), m1 = y1 + 2, sx = (int)(ph * (W + 20)) - 10; auto lit = [&](int x, int q) { uint8_t* p = fb + (q * W + x) * 3; return (p[0] | p[1] | p[2]) != 0; }; auto at = [&](int x, int q) { uint8_t* p = fb + (q * W + x) * 3; return RGB{p[0], p[1], p[2]}; };
  if (st == "plain") { static uint8_t* B = nullptr; if (!B) B = psArr<uint8_t>(192 * 64 * 3); if (B) { memcpy(B, fb, W * H * 3); memset(fb, 0, W * H * 3); for (int yy = m0; yy < m1; yy++) for (int xx = 0; xx < W; xx++) { uint8_t* p = B + (yy * W + xx) * 3; if (!(p[0] | p[1] | p[2])) continue;   // każda kropka leci ze swojego miejsca
      uint32_t h = (uint32_t)((xx / 3) * 7349 + (yy / 3) * 9151); h ^= h >> 7; h *= 0x9E3779B1u; h ^= h >> 15; float d = (h % 100) / 100.0f * .35f, q = constrain((ph * 1.25f - d) / .65f, 0.0f, 1.0f); q = 1 - powf(1 - q, 3); int ax = (h >> 8) % W, ay = (h >> 18) % 46; int X_ = lroundf(ax + (xx - ax) * q) , Y_ = lroundf(ay + (yy - ay) * q); if (X_ >= 0 && X_ < W && Y_ >= 0 && Y_ < H) px(X_, Y_, mixc(BLK, RGB{p[0], p[1], p[2]}, .3f + .7f * q)); } } }
  else if (st != "logo") for (int yy = m0; yy < m1; yy++) for (int xx = 0; xx < W; xx++) { if (!lit(xx, yy)) continue; RGB c = at(xx, yy);   // zostaw tylko piksele, które już się „pojawiły”
    if (st == "scan") { if (xx >= sx) px(xx, yy, BLK); }
    else if (st == "wave") { float d = (float)xx / W - ph * 1.4f + 0.2f; if (d >= 0) { float q = 1 - d / 0.15f; px(xx, yy, q <= 0 ? BLK : mixc(BLK, AMB, 0.25f + 0.75f * q)); } }
    else if (st == "fade") { int h = m1 - (int)((m1 - m0 + 2) * ph * 1.3f); px(xx, yy, yy > h + 1 ? c : yy >= h ? AMB : BLK); }   // wschód: logo i napis wyłaniają się od dołu, tło czarne
    else { float r = ((xx * 73 + yy * 131) % 97) / 97.0f; if (r >= ph * 1.2f) { px(xx, yy, BLK); if (r < ph * 1.2f + 0.15f) { int ax = (xx * 17 + (int)(t / 40)) % W, ay = (yy * 29 + xx) % H; if (ay < m0 || ay >= m1) px(ax, ay, RGB{90,90,96}); } } } }
  int yb = o ? 52 : 50; rect(8, yb, W - 16, 2, RGB{40,40,46}); rect(8, yb, lroundf((W - 16) * ph), 2, AMB); String v = FW_VERSION; text3C(v, W / 2, 57, GRY);
  if (st == "scan" && ph < 1) for (int yy = 0; yy < yb - 2; yy++) { if (sx >= 0 && sx < W) px(sx, yy, AMB); if (sx > 0 && sx <= W) px(sx - 1, yy, mixc(BLK, AMB, .45f)); } }
static String fitT(String s, int w) { while (s.length() > 1 && tw(s, 1) > w) { int n = s.length() - 1; while (n > 1 && ((uint8_t)s[n] & 0xC0) == 0x80) n--; s = s.substring(0, n); } return s; }
static String fit3(String s, int w);
// ekrany systemowe: konfiguracja, łączenie, połączono, rozłączono, reset – jeden nagłówek na tej samej wysokości
static void sysHead(const String& h, RGB c) { if (one()) { if (tw(h, 1) <= 62) textC(h, 32, 38, 1, c); else text3C(h, 32, 39, c); return; } int cx = RF(), w = rwF(); if (W > 128 && twM(h) <= w) textM(h, cx - twM(h) / 2, 8, c); else if (tw(h, 1) <= w) text(h, cx - tw(h, 1) / 2, 9, 1, c); else text3C(h, cx, 10, c); }
static void sysRow(const String& l, const String& v, RGB c) { int cx = RF(), w = rwF(); text3C(l, cx, 27, GRY); if (tw(v, 1) <= w) textC(v, cx, 39, 1, c); else text3CW(v, w, cx, 40, c); }
static void sLink(int st) {   // 0 łączenie, 1 połączono, 2 rozłączono
  bool ok = st == 1, lost = st == 2; int ph = ok ? 3 : lost ? 0 : (t / 450) % 4, cy = one() ? 32 : 46; RGB c1 = lost ? RED : GRN; wifiArcs(32, cy, one() ? 24 : 30, ph, c1); if (lost) { int q = one() ? 10 : 13, y0 = cy - (one() ? 11 : 14); for (int k = -3; k <= 3; k++) line(32 - q + k, y0 - q, 32 + q + k, y0 + q, abs(k) > 1 ? BLK : RED); }
  String host = cfg.host + ".local", ss = cfg.ssid; ss.toUpperCase(); sysHead(ok ? T("POŁĄCZONO","CONNECTED") : lost ? T("ROZŁĄCZONO","DISCONNECTED") : T("ŁĄCZENIE","CONNECTING"), ok ? GRN : lost ? RED : WHT);
  if (one()) { text3C(ok ? host : fit3(ss, 62), 32, 50, ok ? WHT : GRY); return; }
  sysRow(ok ? T("PANEL","PANEL") : T("SIEĆ","NETWORK"), ok ? host : ss, AMB);
  if (ok || lost) { text3C(ok ? WiFi.localIP().toString() : String(W > 128 ? T("PONAWIAM ŁĄCZENIE","RECONNECTING") : T("PONAWIAM...","RECONNECTING")), RF(), 54, GRY); return; }
  String m = T("ŁĄCZENIE","CONNECTING"); int x0 = RF() - tw3(m + "...") / 2; for (int i = (t / 500) % 4; i--;) m += "."; text3(m, x0, 54, GRY);
}
static void sWait() { sLink(0); }
static void sOk() { sLink(1); }
static void sAp() {
  String url = "WIFI:T:nopass;S:" + apSsid + ";;";
  if (one()) { if ((t / 4000) % 2) qrDraw(url, 7, 7, 2);
    else { text3C(T("KONFIGURACJA","WIFI SETUP"), 32, 4, AMB); text3C(T("1. POŁĄCZ SIĘ Z","1. JOIN WIFI"), 32, 16, GRY); text3C(apSsid, 32, 24, WHT); text3C(T("2. OTWÓRZ","2. OPEN"), 32, 36, GRY); text3C("192.168.4.1", 32, 44, AMB); text3C("QR >>", 32, 56, RGB{90,90,96}); } return; }
  qrDraw(url, 7, 7, 2); int c = RF(), w = rwF(); sysHead(W > 128 ? T("KONFIGURACJA","WIFI SETUP") : T("USTAW WIFI","WIFI SETUP"), AMB);
  text3C(W > 128 ? T("1. ZESKANUJ KOD TELEFONEM","1. SCAN WITH YOUR PHONE") : T("1. ZESKANUJ KOD","1. SCAN CODE"), c, 24, GRY); if (tw(apSsid, 1) <= w) textC(apSsid, c, 31, 1, WHT); else text3C(apSsid, c, 32, WHT);
  text3C(W > 128 ? T("2. OTWÓRZ W PRZEGLĄDARCE","2. OPEN IN THE BROWSER") : T("2. OTWÓRZ","2. OPEN"), c, 44, GRY); if (tw("192.168.4.1", 1) <= w) textC("192.168.4.1", c, 51, 1, AMB); else text3C("192.168.4.1", c, 52, AMB);
}
static void sReset() {
  float ph = (t % 4000) / 4000.0f; int cx = 32, cy = one() ? 18 : 32, r = one() ? 14 : 18; const RGB dim{60,45,10};
  for (int a = 0; a < 300; a += 4) { float q = (a - 90 + ph * 360) * PI / 180; for (int d = 0; d < 2; d++) px(lroundf(cx + cosf(q) * (r - d)), lroundf(cy + sinf(q) * (r - d)), a < 300 * ph + 60 ? AMB : dim); }
  float q = (210 + ph * 360) * PI / 180; disc(lroundf(cx + cosf(q) * r), lroundf(cy + sinf(q) * r), 2, AMB); sysHead("RESET", AMB);
  if (one()) { text3C(T("USTAWIENIA FABR.","FACTORY SETTINGS"), 32, 54, GRY); return; }
  int c = RF(), w = rwF(); String l = T("USTAWIENIA FABRYCZNE","FACTORY SETTINGS"); if (tw(l, 1) <= w) textC(l, c, 27, 1, WHT); else { text3C(T("USTAWIENIA","FACTORY"), c, 25, WHT); text3C(T("FABRYCZNE","SETTINGS"), c, 33, WHT); }
  rect(c - w / 2 + 4, 42, w - 8, 3, DIM); rect(c - w / 2 + 4, 42, lroundf((w - 8) * ph), 3, AMB); text3C(W > 128 ? T("NIE WYŁĄCZAJ ZASILANIA","DO NOT UNPLUG") : T("NIE WYŁĄCZAJ","DO NOT UNPLUG"), c, 54, AMB); }

// ---------- katalog ----------

// ---------- pogoda: kilka miejsc, odczuwalna ----------
static void wMulti() {
  if (locN < 2) { eF = true; textC(T("DODAJ MIEJSCA","ADD PLACES"), W / 2, 22, 1, GRY); text3C(T("PANEL > POGODA","PANEL > WEATHER"), W / 2, 36, SOFT); return; }
  int n = one() ? min(locN, 3) : locN, cw = W / n;
  for (int i = 0; i < n; i++) { Weather& w = WX[i]; int c = i * cw + cw / 2; String nm = LOCS[i].name; nm.toUpperCase();
    if (i) for (int y = 4; y < 60; y += 2) px(i * cw, y, DIM);
    if (one()) { text3L(nm, 27, 2, 3 + i * 21, GRY); if (w.ok) { String d = deg(w.t); text(d, 62 - tw(d, 1), 10 + i * 21, 1, tcol(w.t)); } continue; }
    text3C(nm.substring(0, cw / 4), c, 3, GRY);
    if (!w.ok) { textC("--", c, 26, 2, SOFT); continue; }
    wxIcon(wxKind(w.code, w.day), c, 20, 1); String d = deg(w.t); int k = fitK(d, 2, cw - 4); textC(d, c, 32, k, tcol(w.t));
    text3C(String((int)lroundf(w.tmin)) + "/" + String((int)lroundf(w.tmax)), c, 55, GRY); }
}
static void wFeel() { if (W > 128) { wFeelW(); return; }
  if (!wx.ok) { noData(); return; } String f = deg(wx.feel); int uv = lroundf(wx.uv);
  RGB uc = uv < 3 ? GRN : uv < 6 ? YEL : uv < 8 ? RGB{255,130,0} : RED;
  if (one()) { text3C(T("ODCZUWALNA","FEELS LIKE"), 32, 3, GRY); textC(f, 32, 13, 2, tcol(wx.feel)); text3C(T("RZECZYWISTA ","ACTUAL ") + deg(wx.t), 32, 34, GRY); text3C("UV " + String(uv), 32, 48, uc); return; }
  text3C(T("ODCZUWALNA","FEELS LIKE"), 48, 4, GRY); textC(f, 48, 16, 3, tcol(wx.feel)); cityFit(88, 48, 52, AMB, false);
  int x = W > 128 ? 128 : 100; textC("UV", x, 8, 1, GRY); textC(String(uv), x, 20, 2, uc);
  for (int i = 0; i < 11; i++) rect(x - 22 + i * 4, 42, 3, 4, i <= uv ? (i < 3 ? GRN : i < 6 ? YEL : i < 8 ? RGB{255,130,0} : RED) : DIM);
  if (W > 128) { textC(T("WIATR","WIND"), 172, 8, 1, GRY); textC(String((int)lroundf(wx.wind)), 172, 20, 2, WHT); text3C("KM/H", 172, 42, GRY); }
}
// ---------- dom: czujniki ----------
static void noSensor(const char* pl, const char* en) { eF = true; textC(T("BRAK CZUJNIKA","NO SENSOR"), W / 2, 18, 1, GRY); text3C(T(pl, en), W / 2, 32, SOFT); text3C(T("PANEL > CZUJNIKI","PANEL > SENSORS"), W / 2, 44, SOFT); }
static void houseI(int cx, int cy, RGB c) { for (int i = 0; i < 9; i++) rect(cx - i, cy - 9 + i, 2 * i + 1, 1, c); rect(cx - 7, cy, 15, 9, c); rect(cx - 2, cy + 3, 4, 6, BLK); }
static void hTemp() {
  if (isnan(sens.t)) { noSensor("SHT45 / SCD40 / HA","SHT45 / SCD40 / HA"); return; }
  String v = nf(sens.t, 1) + "\xC2\xB0";
  if (one()) { text3C(T("W DOMU","INDOOR"), 32, 3, GRY); textC(v, 32, 16, 2, WARM); if (!isnan(sens.h)) text3C(String((int)sens.h) + " %", 32, 44, CY); return; }
  if (W > 128) { hTempW(); return; }
  houseI(32, 30, WARM); textC(v, RF(), 14, 3, WARM); text3C(T("TEMPERATURA W DOMU","INDOOR TEMPERATURE"), RF(), 46, GRY);
  if (wx.ok && W > 128) text3C(T("NA ZEWNĄTRZ ","OUTSIDE ") + deg(WX[0].t), RF(), 56, SOFT);
}
static void hHum() {
  if (isnan(sens.h)) { noSensor("SHT45 / SCD40","SHT45 / SCD40"); return; } int h = lroundf(sens.h);
  RGB c = h < humLo() ? YEL : h > humHi() ? BLU : GRN; String st = h < humLo() ? T("SUCHO","DRY") : h > humHi() ? T("WILGOTNO","HUMID") : "OK";
  if (W > 128) { hHumW(); return; }
  textC(String(h) + "%", W / 2, 10, one() ? 2 : 3, c); text3C(T("WILGOTNOŚĆ ","HUMIDITY ") + st, W / 2, 42, GRY);
  int bw = W - 16; rect(8, 54, bw, 3, DIM); rect(8, 54, bw * h / 100, 3, c);
}
static void hCo2() {
  if (!sens.scd || sens.co2 <= 0) { noSensor("SCD40 (CO2)","SCD40 (CO2)"); return; } int v = sens.co2;
  RGB c = v < co2W() ? GRN : v < co2A() ? YEL : RED; String st = v < co2W() ? T("DOBRE","GOOD") : v < co2A() ? T("PRZEWIETRZ","VENTILATE") : T("OTWÓRZ OKNO","OPEN WINDOW");
  if (W > 128) { hCo2W(); return; }
  textC(String(v), W / 2, 8, one() ? 2 : 3, c); text3C("CO2 PPM", W / 2, 36, GRY); textC(st, W / 2, 48, 1, c);
}
static void hLight() {
  if (isnan(sens.lux)) { noSensor("TSL2591","TSL2591"); return; }
  if (W > 128) { hLightW(); return; }
  textC(String((int)sens.lux), W / 2, 8, one() ? 2 : 3, YEL); text3C("LUX", W / 2, 36, GRY);
  text3C(cfg.autoBri ? T("AUTO JASNOŚĆ WŁ.","AUTO BRIGHTNESS ON") : T("AUTO JASNOŚĆ WYŁ.","AUTO BRIGHTNESS OFF"), W / 2, 50, cfg.autoBri ? GRN : DIM);
}
static void hDesk() {
  if (!sens.mot) { noSensor("PIR / LD2410","PIR / LD2410"); return; }
  if (W > 128) { hDeskW(); return; }
  textC(sens.present ? T("JESTEŚ","PRESENT") : T("PUSTO","EMPTY"), W / 2, 12, one() ? 1 : 2, sens.present ? GRN : GRY);
  uint32_t ago = (millis() - sens.lastMove) / 60000; text3C(T("RUCH ","MOTION ") + String(ago) + T(" MIN TEMU"," MIN AGO"), W / 2, 40, GRY);
  if (cfg.offAfter) { int o = offSecs(); text3C(T("WYGASZANIE PO ","OFF AFTER ") + (o >= 60 ? String(o / 60) + " MIN" : String("")) + (o % 60 ? String(o >= 60 ? " " : "") + String(o % 60) + " S" : String("")), W / 2, 52, SOFT); }
}
// ---------- POWIADOMIENIA: jednorazowe, na czas z ustawień, ważne przed zwykłymi ----------
// rodzaj "grupa.id" jak w panelu (sens.co2, access.door, protect.ring, net.wan, sys.upd…)
struct Ntf { String title, text, kind, src; bool imp; bool ex = false; char cls = 'n'; uint32_t at = 0; String dev; };   // cls: q szybkie, n zwykłe, i ważne; dev = urządzenie, które wysłało sygnał
#define nQ (*nQ_p)
static Ntf PSVAR(Ntf, [4], nQ); static int nQn = 0; static Ntf nCur; static uint32_t nUntil = 0;
static const char* IMPORTANT = ",sens.co2,sens.leak,sens.coal,sys.wifioff,sys.sensor,";
static bool ntEnabled(const String& k0) { String k = k0 == "inet.back" ? "inet.down" : k0 == "sysn.back" ? "sysn.off" : k0; if (k == "uni.other") return true; for (const char* g : {"cal.","wxw.","trans.","fam.","finw.","auto."}) if (k.startsWith(g)) return false;   /* usunięte grupy */   // nierozpoznany sygnał pokazujemy zawsze
  { String g = "," + String((const char*)(X()["ntGoff"] | "")) + ","; if (g.indexOf("," + k.substring(0, k.indexOf('.')) + ",") >= 0) return false; } JsonVariantConst v = X()["ntOn"]; if (!v.is<const char*>()) return true; String l = "," + String(v.as<const char*>()) + ","; if (l.indexOf("," + k + ",") >= 0) return true;
  return uniTitle(k).length() && l.indexOf("," + k.substring(0, k.indexOf('.')) + ".") < 0 && (l.indexOf(",net.") >= 0 || l.indexOf(",protect.") >= 0 || l.indexOf(",access.") >= 0); }   // lista zapisana przed zmianą grup: nowe są włączone
static bool nightNow() { return nightActive(); }
static const char* NT_QUICK = ",mon.new,mon.con,mon.dis,mon.mcon,mon.mdis,mon.roam,sysn.vcon,sysn.vdis,pcam.ai,pcam.person,pcam.car,pcam.pkg,pcam.animal,pcam.sound,pcam.motion,pcam.din,pdoor.open,pdoor.close,pdoor.scan,psen.btn,psen.relay,psite.geo,psite.arm,psite.disarm,";   // ta sama lista w panelu: NTQ
static char ntOwn(const String& k) { JsonVariantConst v = X()["ntCls"]; String b = k == "inet.back" ? "inet.down" : k == "sysn.back" ? "sysn.off" : k; const char* c = v[b] | ""; return k != b ? 0 : *c == 'q' || *c == 'n' || *c == 'i' ? *c : 0; }   // rodzaj wybrany w panelu (powrót internetu i sprzętu jest zawsze zwykły)
// pary „stan i jego odwrotność”: nowy stan tego samego urządzenia od razu zastępuje poprzedni
static const char* ntPair(const String& k) { static const char* P[][5] = {{"pdoor.open","pdoor.close","pdoor.openl","pdoor.closel"},{"inet.down","inet.back"},{"sysn.off","sysn.back"},{"mon.con","mon.dis","mon.new","mon.roam"},{"mon.mcon","mon.mdis"},{"sysn.vcon","sysn.vdis"},{"psite.arm","psite.disarm"}}; for (auto& p : P) for (const char* q : p) if (q && k == q) return p[0]; return nullptr; }
static bool ntSame(const Ntf& a, const Ntf& b) { const char *p = ntPair(a.kind), *q = ntPair(b.kind); return p && p == q && (a.dev == b.dev && a.dev.length() || (!a.dev.length() || !b.dev.length()) && strncmp(p, "mon.", 4) && strcmp(p, "sysn.off")); }   // bez nazwy urządzenia łączymy tylko to, co w domu jest jedno
String ntDev;   // urządzenie z ostatniego sygnału (ustawia web.cpp przed notifyShow)
static int ntSec(char c) { int v = c == 'q' ? (int)(X()["ntQ"] | 3) : c == 'i' ? (int)(X()["ntI"] | 15) : (int)(X()["uniDur"] | 0); return constrain(v ? v : (int)cfg.dur, c == 'q' ? 1 : 3, 120); }   // zwykłe: 0 = tyle, ile ekran
static uint32_t nAt = 0;   // kiedy pojawił się komunikat (animacje)
static void ntStart(const Ntf& n) { nCur = n; nAt = millis(); nUntil = millis() + ntSec(n.cls) * 1000UL; }
static void ntDrop(int i) { for (nQn--; i < nQn; i++) nQ[i] = nQ[i + 1]; }
String ntName() { return millis() < nUntil ? nCur.title : String(""); }
bool ntForce = false;   // „Pokaż” w panelu – także gdy rodzaj jest wyłączony albo trwa cisza
const char* ntWhy = "";   // dlaczego ostatnie powiadomienie nie zostało pokazane
void notifyShow(const String& title, const String& text, const String& kind0, const String& src, bool imp) {
  String kind = kind0.length() ? kind0 : "uni.other";
  bool force = ntForce; ntForce = false; ntWhy = ""; String dev = ntDev; ntDev = ""; if (!force && !ntEnabled(kind)) { ntWhy = "off"; return; }
  bool important = force || imp || String(IMPORTANT).indexOf("," + kind + ",") >= 0 || uniImp(kind);
  char own = ntOwn(kind); if (own && !force) important = own == 'i' || imp;
  Ntf n{title, text, kind, src, important}; n.title.toUpperCase(); n.text.toUpperCase(); n.src.toUpperCase(); n.ex = force; n.dev = dev; n.at = millis();
  n.cls = own ? own : kind == "sens.co2" ? 'n' : String(NT_QUICK).indexOf("," + kind + ",") >= 0 ? 'q' : imp || uniImp(kind) || String(IMPORTANT).indexOf("," + kind + ",") >= 0 ? 'i' : 'n';
  bool live = millis() < nUntil, swap = !force && live && ntSame(n, nCur);
  if (!force) for (int i = nQn - 1; i >= 0; i--) if (ntSame(n, nQ[i])) ntDrop(i);   // czekający stary stan jest już nieaktualny
  JsonVariantConst mu = X()["ntMute"];                                                          // przycisk w panelu: true = wyciszone, false = włączone (też w nocy), brak = automatycznie
  if (!important && mu.is<bool>() && mu.as<bool>()) { ntWhy = "mute"; return; }
  if (!important && !mu.is<bool>() && (X()["uniQuiet"] | true) && nightNow()) { ntWhy = "night"; return; }                      // cisza w nocy: tylko ważne
  if (swap) { if (n.kind != nCur.kind || n.text != nCur.text) ntStart(n); return; }           // ten sam sygnał drugi raz nie przedłuża komunikatu
  if (force) { nQn = 0; previewId = ""; }                                                  // podgląd z panelu – od razu
  if (force || millis() >= nUntil || (important && !nCur.imp)) { ntStart(n); return; }            // ważne przerywa zwykłe
  if (nQn == 4) for (int i = 0; i < nQn; i++) if (nQ[i].cls == 'q') { ntDrop(i); break; }
  if (nQn < 4) nQ[nQn++] = n;
}
void notifyShow(const String& title, const String& text) { notifyShow(title, text, "", "", false); }
// rodzaj z sygnału UniFi Alarm Managera: alarmy.cpp
#include "nt_ikony.h"
#include "nt_kinds.h"   // rodzaj → grafika, z listy w panelu (tools/miniatury.py)
static const NtIk* ntIk(const String& k) { for (const NtIk& q : NTIK) if (k == q.k) return &q; return nullptr; }
// drzwi: skrzydło na zawiasie po lewej; p = 0 zamknięte, 1 otwarte. Framuga stoi w miejscu, rusza się tylko skrzydło
static void doorArt(int cx, int cy, int fw, int fh, const String& k, RGB c, float p) { const RGB L{255,225,150}; int x0 = cx - fw / 2, y0 = cy - fh / 2, b = fw > 20 ? 3 : 2; float a = p * 1.22f; int lw = max(2, (int)lroundf(fw * cosf(a))); float dip = fh * .13f * sinf(a);
  rect(x0 - b, y0 - b, fw + 2 * b, b, GRY); rect(x0 - b, y0, b, fh, GRY); rect(x0 + fw, y0, b, fh, GRY); if (p > .01f) rect(x0, y0, fw, fh, L);
  RGB m = mixc(c, BLK, .22f + .2f * sinf(a)); for (int i = 0; i < lw; i++) { int d = lroundf(dip * i / max(1, lw - 1)); rect(x0 + i, y0 + d, 1, fh - 2 * d, i == lw - 1 && p > .01f ? mixc(c, WHT, .35f) : m); }
  int hs = fw > 20 ? 4 : 2; if (lw > hs + 3) rect(x0 + lw - hs - (fw > 20 ? 4 : 2), cy - hs / 2, max(1, (int)lroundf(hs * cosf(a) + .3f)), hs, k == "doorc" ? WHT : RGB{40,26,14}); }
static float doorP(const String& k) { if (k == "doorl") return 1; float q = constrain(((int32_t)(millis() - nAt) - 250) / 900.0f, 0.0f, 1.0f); q = q * q * (3 - 2 * q); return k == "doorc" ? 1 - q : q; }   // jedno spokojne otwarcie albo zamknięcie
static String ntKey(const String& k) { if (k.endsWith(".back")) return "ok"; String id = k.substring(k.indexOf('.') + 1); for (const auto& q : NTK) if (k == q[0]) return q[1]; for (const auto& q : NTK) if (id == q[1]) return id; return id == "ring" ? "bell" : id == "power" ? "coal" : "bell"; }
static RGB ntCol(const String& k) { if (const NtIk* q = ntIk(k)) return RGB{q->r, q->g, q->b}; static const struct { const char* k; RGB c; } C[] = {{"co2",RED},{"window",CY},{"leak",RED},{"coal",RED},{"noise",AMB},{"storm",YEL},{"plant",GRN},{"water",CY},{"wash",GRN},{"trash",AMB},{"desk",AMB},{"upd",CY},{"wifi",GRN},{"wifioff",RED},{"clock",AMB},{"sensor",AMB},{"denied",RED},{"entry",GRN},{"parcel",{230,160,70}},{"door",{242,184,0}},{"doorc",GRN},{"doorl",RED},{"bell",AMB},{"person",CY},{"car",{120,170,255}},{"pkg",{230,160,70}},{"home",GRN},{"wan",RED},{"dev",{200,140,255}},{"ap",RED},{"slow",AMB},{"ok",GRN}};
  for (auto& q : C) if (k == q.k) return q.c; return AMB; }
static void houseB(int cx, int by);
// te same grafiki co uIcon() w symulatorze
static void ntIcon(const String& k, int cx, int cy, RGB c, bool big) {
  if (const NtIk* q = ntIk(k)) { const RGB P[8] = {BLK, c, WHT, RGB{130,130,140}, RED, mixc(c, BLK, .6f), GRN, AMB}; for (int i = 0; i < 576; i++) { int v = i & 1 ? q->d[i / 2] & 15 : q->d[i / 2] >> 4; if (v) px(cx - 12 + i % 24, cy - 12 + i / 24, P[v & 7]); } return; }
  float s = big ? 1 : .75f; auto R = [&](float v) { return (int)lroundf(v * s); }; auto is = [&](const char* q) { return k == q; }; const RGB D{70,70,78};
  if (is("co2")) { ring(cx, cy, 11, c); ring(cx, cy, 10, c); text3C("CO2", cx, cy - 2, c); }
  else if (is("window")) { rect(cx - 10, cy - 12, 20, 24, GRY); rect(cx - 8, cy - 10, 16, 20, BLK); for (int j = 0; j < 8; j++) rect(cx + 1 + j, cy - 10 + lroundf(j * .4f), 1, 20 - lroundf(j * .8f), c); }
  else if (is("leak")) { drop(cx - 4, cy - 2, 6, CY); drop(cx + 7, cy + 3, 4, CY); rect(cx - 12, cy + 11, 24, 2, c); }
  else if (is("coal")) { rect(cx - 11, cy - 8, 22, 16, D); for (int i = 0; i < 5; i++) disc(cx - 8 + i * 4, cy, 1, BLK); disc(cx + 8, cy - 5, 2, c); }
  else if (is("noise")) { for (int i = 0; i < 7; i++) { int h = 4 + lroundf(fabsf(sinf(t / 300.0f + i)) * 12); rect(cx - 13 + i * 4, cy + 8 - h, 3, h, c); } }
  else if (is("storm")) { disc(cx - 4, cy - 6, 6, RGB{110,110,120}); disc(cx + 4, cy - 8, 7, RGB{130,130,140}); rect(cx - 10, cy - 6, 20, 6, RGB{120,120,130}); line(cx + 1, cy, cx - 3, cy + 7, c, 2); line(cx - 3, cy + 7, cx + 3, cy + 7, c, 2); line(cx + 3, cy + 7, cx - 1, cy + 13, c, 2); }
  else if (is("plant")) { rect(cx - 8, cy + 2, 16, 10, RGB{150,80,40}); line(cx, cy + 2, cx, cy - 9, GRN); disc(cx - 5, cy - 7, 3, GRN); disc(cx + 5, cy - 10, 3, GRN); disc(cx + 10, cy - 13, 2, CY); }
  else if (is("water")) { rect(cx - 7, cy - 11, 14, 22, GRY); rect(cx - 6, cy - 10, 12, 20, BLK); rect(cx - 6, cy + 2, 12, 8, c); }
  else if (is("wash")) { rect(cx - 11, cy - 12, 22, 24, RGB{200,200,205}); rect(cx - 11, cy - 12, 22, 4, RGB{150,150,158}); ring(cx, cy + 2, 7, RGB{80,80,90}); disc(cx, cy + 2, 5, c); }
  else if (is("trash")) binI(cx - 8, cy - 10, 16, 22, c);
  else if (is("desk") || is("clock")) { ring(cx, cy, 11, c); if (is("clock")) ring(cx, cy, 10, c); line(cx, cy, cx, cy - 7, c); if (is("clock")) line(cx, cy, cx + 6, cy, c); else line(cx, cy, cx + 5, cy + 2, c); }
  else if (is("upd")) { rect(cx - 10, cy + 6, 20, 3, c); line(cx, cy - 11, cx, cy + 3, c, 2); line(cx - 6, cy - 3, cx, cy + 3, c, 2); line(cx + 6, cy - 3, cx, cy + 3, c, 2); }
  else if (is("wifi") || is("wifioff")) { wifiArcs(cx, cy + 8, 16, 4, c); if (is("wifioff")) line(cx - 12, cy - 8, cx + 12, cy + 10, RED, 2); }
  else if (is("sensor")) { rect(cx - 9, cy - 7, 18, 14, RGB{40,90,60}); for (int i = 0; i < 4; i++) rect(cx - 7 + i * 4, cy + 7, 2, 4, GRY); disc(cx, cy, 3, c); }
  else if (is("denied")) { ring(cx, cy, 11, c); ring(cx, cy, 10, c); line(cx - 6, cy - 6, cx + 6, cy + 6, c, 2); line(cx + 6, cy - 6, cx - 6, cy + 6, c, 2); }
  else if (is("entry")) { rect(cx - 8, cy - 12, 16, 24, RGB{90,70,50}); disc(cx + 4, cy, 1, YEL); rect(cx + 10, cy - 4, 4, 8, c); }
  else if (is("parcel") || is("pkg")) { rect(cx - R(11), cy - R(7), R(22), R(17), c); rect(cx - R(2), cy - R(7), R(4), R(17), mixc(c, WHT, .5f)); rect(cx - R(11), cy - R(7), R(22), 2, mixc(c, BLK, .3f)); }
  else if (k.startsWith("door")) doorArt(cx, cy, R(16), R(26), k, c, is("doorc") ? 0 : 1);
  else if (is("person")) { disc(cx, cy - R(9), R(5), c); for (int j = 0; j < R(12); j++) { int w = lroundf((5 + j * .6f) * s); rect(cx - w, cy - R(2) + j, 2 * w + 1, 1, c); } }
  else if (is("car")) { rect(cx - R(13), cy - 1, R(26), R(8), c); for (int j = 0; j < R(6); j++) rect(cx - R(8) + j / 2, cy - 1 - j, R(16) - j, 1, c); for (int q : {-1, 1}) disc(cx + q * R(7), cy + R(8), R(3), RGB{40,40,48}); rect(cx - R(6), cy - R(5), R(5), R(3), BLK); rect(cx + 1, cy - R(5), R(5), R(3), BLK); }
  else if (is("home")) houseB(cx, cy + R(12));
  else if (is("wan") || is("slow")) { ring(cx, cy, 12 * s, c); ring(cx, cy, 11 * s, c); line(cx - R(12), cy, cx + R(12), cy, c); line(cx, cy - R(12), cx, cy + R(12), c); ring(cx, cy, 6 * s, c); if (is("wan")) line(cx - R(14), cy - R(14), cx + R(14), cy + R(14), RED, 2); }
  else if (is("dev")) { rect(cx - R(6), cy - R(11), R(13), R(22), c); rect(cx - R(4), cy - R(8), R(9), R(15), BLK); disc(cx, cy + R(9), 1, c); }
  else if (is("ap")) { disc(cx, cy, R(11), c); disc(cx, cy, R(8), BLK); disc(cx, cy, R(3), c); line(cx - R(14), cy - R(14), cx + R(14), cy + R(14), RED, 2); }
  else if (is("ok")) { disc(cx, cy, R(11), c); line(cx - R(5), cy, cx - 1, cy + R(5), BLK, 2); line(cx - 1, cy + R(5), cx + R(6), cy - R(5), BLK, 2); }
  else { for (int j = 0; j < 14; j++) { int w = lroundf(3 + j * .5f); rect(cx - w, cy - 10 + j, 2 * w + 1, 1, c); } rect(cx - 11, cy + 4, 23, 2, c); disc(cx, cy + 8, 2, c); rect(cx - 1, cy - 13, 3, 3, c); }   // dzwonek
}
// tytuł w 1 albo 2 wierszach; zwraca wysokość
static int wrap2(const String& s, int cx, int y, int k, RGB c, int w) { if (tw(s, k) <= w || s.indexOf(' ') < 0) { textC(s, cx, y, k, c); return 7 * k; } int best = -1, bw = 9999; for (int i = s.indexOf(' '); i >= 0; i = s.indexOf(' ', i + 1)) { int q = max(tw(s.substring(0, i), k), tw(s.substring(i + 1), k)); if (q < bw) { bw = q; best = i; } }
  if (bw > w && k > 1) return wrap2(s, cx, y, k - 1, c, w); textC(s.substring(0, best), cx, y, k, c); textC(s.substring(best + 1), cx, y + 7 * k + 1, k, c); return 14 * k + 1; }
static void nsDraw(int i, bool imp); static int nsIdx(const String& key); static int nmIdx(const String& key); static void nmDraw(int i, bool imp); static void nsLoop(); static void syDraw(int i, const String& tt, const String& x, bool imp); static int syIdx(const String& key); static void syLoop();
static int iconBig(IconFn icon, int cy, int maxW, int maxH, int cxv = -1); static void ntIcon(const String& key, int cx, int cy, RGB c, bool big);
static void nAlert() {
  String key = ntKey(nCur.kind); { int ns = nsIdx(key); if (ns >= 0) { nsDraw(ns, nCur.imp); return; } int nm = nmIdx(key); if (nm >= 0) { nmDraw(nm, nCur.imp); return; } int sq = syIdx(key); if (sq >= 0) { syDraw(sq, nCur.title, nCur.text, nCur.imp); return; } } RGB c = nCur.kind == "wxw.rain" ? CY : ntCol(key); bool on = bl5();
  if (nCur.imp && on) for (int x = 0; x < W; x += 2) { px(x, 0, c); px(x, 63, c); }
  RGB ic = nCur.imp && !on ? mixc(c, BLK, .5f) : c; String src = nCur.src.length() ? nCur.src : String("DESKDOTS"), tm = pad2(now.tm_hour) + ":" + pad2(now.tm_min);
  bool dr = key.startsWith("door"); if (one()) { if (dr) doorArt(32, 14, 15, 22, key, c, doorP(key)); else ntIcon(key, 32, key == "bell" ? 16 : 13, ic, false); int h = wrap2(nCur.title, 32, 28, 1, c, 62); int y = min(48, 31 + h); if (tw(nCur.text, 1) <= 62) textC(nCur.text, 32, y, 1, WHT); else text3C(nCur.text, 32, y + 1, WHT); text3C(tm, 32, 58, GRY); return; }
  if (W > 128) {   // ten sam układ co powiadomienia z czujników: tło w kolorze zdarzenia, duża ikona, treść od lewej, na dole pasek czasu
    for (int y = 1; y < 63; y++) rect(0, y, W, 1, bgc(c)); static String nk; static RGB nc; nk = key; nc = ic; if (dr) doorArt(32, 32, 34, 52, key, c, doorP(key)); else iconBig([](int x, int y) { ntIcon(nk, x, y, nc, true); }, 32 + lroundf(sinf(t / 500.0f)), 56, 56, 31);
    int x0 = 62, w = W - x0 - 5; String a = nCur.title, b = ""; int k = 2; if (tw(a, 2) > w) { int bs = -1, bw = 9999; for (int i = 1; i < (int)a.length() - 1; i++) if (a[i] == ' ') { int m = max(tw(a.substring(0, i), 2), tw(a.substring(i + 1), 2)); if (m < bw) { bw = m; bs = i; } } if (bs > 0 && bw <= w) { b = a.substring(bs + 1); a = a.substring(0, bs); } else k = 1; }
    int y = b.length() ? 2 : k == 2 ? 9 : 12; if (k == 2) text(a, x0, y, 2, c); else textL(a, w, x0, y, c); if (b.length()) { y += 15; text(b, x0, y, 2, c); } y += 7 * k + (b.length() ? 7 : 8); textL(nCur.text, w, x0, y, WHT);
    if (nCur.cls == 'q') { text3(src, x0, 55, GRY); text3(tm, W - 5 - tw3(tm), 55, GRY); return; }   // szybkie: bez paska czasu
    uint32_t tot = ntSec(nCur.cls) * 1000UL, lf = nUntil > millis() ? nUntil - millis() : 0; rect(x0, 49, w, 2, RGB{30,30,36}); rect(x0, 49, lroundf(w * min(1.0f, (float)lf / tot)), 2, mixc(c, BLK, .25f)); text3(src, x0, 55, GRY); text3(tm, W - 5 - tw3(tm), 55, GRY); return; }
  if (dr) doorArt(32, 32, 34, 52, key, c, doorP(key)); else ntIcon(key, 32, 30, ic, true); int cc = RF(), w = rwF(), h; if (W > 128 && tw(nCur.title, 3) <= w) { textC(nCur.title, cc, 4, 3, c); h = 21; } else if (tw(nCur.title, 2) <= w) { textC(nCur.title, cc, 5, 2, c); h = 14; } else h = wrap2(nCur.title, cc, 3, W > 128 ? 2 : 1, c, w);
  int y = min(46, max(30, h + 10)); if (tw(nCur.text, 1) <= w) textC(nCur.text, cc, y, 1, WHT); else text3C(nCur.text, cc, y + 1, WHT); text3C(W > 128 ? src + " · " + tm : tm, cc, 56, GRY);
}
// powiadomienia z czujników i systemu (raz na 30 min dla tego samego rodzaju)
static void ntEvents();
static void ntAuto() {
  static uint32_t lostAt = 0; static bool wasOk = true; uint32_t m = millis(); nsLoop(); syLoop();
  ntEvents();
  bool ok = WiFi.status() == WL_CONNECTED;
  if (netState == NS_OK) { if (wasOk && !ok) lostAt = m; wasOk = ok; }
}
// ======================= port z symulatora: 26.001412 =======================
// ustawienia dodatkowe z panelu (cfg.extra, JSON) – parsowane tylko po zmianie
static JsonDocument XD; static uint32_t xRev = 0xFFFFFFFF;
// Odczyt po nazwie przegląda w JSON wszystkie ustawienia po kolei, a przy każdej klatce pytamy o te same kilkadziesiąt – znalezione miejsca są zapamiętane do następnej zmiany ustawień
struct XEnt { char k[12]; bool on; JsonVariantConst v; };
JsonVariantConst XCache::operator[](const char* k) const { static XEnt* T = psArr<XEnt>(256); static uint32_t rv = 0xFFFFFFFF; if (rv != xRev) { rv = xRev; for (int i = 0; i < 256; i++) T[i].on = false; }
  uint32_t h = 5381; size_t l = 0; for (const char* p = k; *p; p++, l++) h = h * 33 + (uint8_t)*p; if (l > 11) return XD.as<JsonVariantConst>()[k]; XEnt& e = T[(h ^ h >> 9) & 255];
  if (!e.on || strcmp(e.k, k)) { memcpy(e.k, k, l + 1); e.v = XD.as<JsonVariantConst>()[k]; e.on = true; } return e.v; }
static XCache& X() { static XCache C; if (xRev != cfgRev) { XD.clear(); deserializeJson(XD, cfg.extra); xRev = cfgRev; } return C; }
static long dayNum(int y, int m, int d) { struct tm a = {}; a.tm_year = y - 1900; a.tm_mon = m - 1; a.tm_mday = d; a.tm_hour = 12; a.tm_isdst = -1; return (long)(mktime(&a) / 86400); }
static long today() { return dayNum(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday); }
static void dateOf(long dn, int& y, int& m, int& d, int& wd) { time_t s = (time_t)dn * 86400 + 43200; struct tm a; localtime_r(&s, &a); y = a.tm_year + 1900; m = a.tm_mon + 1; d = a.tm_mday; wd = a.tm_wday; }
static long isoDay(const char* s) { if (!s || strlen(s) < 10) return -1; return dayNum(atoi(s), atoi(s + 5), atoi(s + 8)); }
static int hm2m(const char* s) { return s ? atoi(s) * 60 + (strlen(s) > 3 ? atoi(s + 3) : 0) : 0; }

// ---------- niedziele handlowe ----------
static const char* HANDL[] = {"2026-01-25","2026-03-29","2026-04-26","2026-06-28","2026-08-30","2026-12-06","2026-12-13","2026-12-20",
  "2027-01-31","2027-03-21","2027-04-25","2027-06-27","2027-08-29","2027-12-05","2027-12-12","2027-12-19"};
static bool isHandl(long dn) { for (auto h : HANDL) if (isoDay(h) == dn) return true; return false; }
static int nextHandl(long& dn) { long td = today(); for (auto h : HANDL) { long d = isoDay(h); if (d >= td) { dn = d; return d - td; } } return -1; }
static void cart(int x, int y, RGB c) { line(x - 12, y - 8, x - 8, y - 8, c); line(x - 8, y - 8, x - 4, y + 4, c, 2); rect(x - 5, y - 5, 17, 8, c); rect(x - 3, y - 3, 13, 4, BLK);
  for (int i = 0; i < 3; i++) rect(x - 2 + i * 4, y - 3, 1, 4, c); rect(x - 4, y + 4, 15, 2, c); disc(x - 2, y + 9, 2, c); disc(x + 9, y + 9, 2, c); }
static void dTrade() {
  long dn; int n = nextHandl(dn); if (n < 0) { eF = true; textC(T("BRAK DANYCH","NO DATA"), W / 2, 28, 1, GRY); return; }
  int y, m, d, wd; dateOf(dn, y, m, d, wd); String dd = pad2(d) + "." + pad2(m); RGB G{40,220,120}, c = n <= 1 ? G : WHT;
  String when = n == 0 ? T("DZIŚ","TODAY") : n == 1 ? T("JUTRO","TOMORROW") : (en() ? "IN " + String(n) + " DAYS" : "ZA " + String(n) + " DNI");
  if (one()) { cart(30, 12, G); text3C(T("NIEDZIELA","SUNDAY"), 32, 25, GRY); textC(dd, 32, 33, 2, c); textC(when, 32, 52, 1, n <= 1 ? G : AMB); return; }
  if (W > 128) { infoW(T("NIEDZIELA HANDLOWA","SHOPPING SUNDAY"), GRY, [](int x, int y) { cart(x, y, RGB{40,220,120}); }, dd, c, n <= 1 ? String(when) + " · " + T("SKLEPY OTWARTE","SHOPS OPEN") : when, n <= 1 ? G : AMB, "", GRY); return; }
  cart(32, 30, (n == 0 && blink()) ? mixc(G, BLK, .5f) : G); int cc = RF(), w = rwF();
  textC(cfg.panels == 3 ? T("NIEDZIELA HANDLOWA","SHOPPING SUNDAY") : T("HANDLOWA","SHOPS OPEN"), cc, 6, 1, GRY); textC(dd, cc, 19, fitK(dd, cfg.panels == 3 ? 3 : 2, w), c);
  textC(n <= 1 ? T("SKLEPY OTWARTE","SHOPS OPEN") : when, cc, cfg.panels == 3 ? 46 : 41, 1, n <= 1 ? G : AMB);
}

// ---------- zegar dzień / noc dla dziecka ----------
int workM(bool end) { const char* s = X()[end ? "workB" : "workA"] | ""; return *s ? hm2m(s) : (end ? cfg.workE : cfg.workS) * 60; }   // godziny pracy w minutach
bool workNow() { int m = now.tm_hour * 60 + now.tm_min; return now.tm_wday % 6 && m >= workM(false) && m < workM(true); }
static String hmS(int m) { return pad2(m / 60) + ":" + pad2(m % 60); }
static int co2W() { return X()["co2Warn"] | 1000; } static int co2A() { return max(co2W(), (int)(X()["co2Alarm"] | 1500)); } static int humLo() { return X()["hLow"] | 35; } static int humHi() { return X()["hHigh"] | 60; }
static int kidState() { int m = now.tm_hour * 60 + now.tm_min, sl = hm2m(X()["kid"]["sleep"] | "19:30"), wk = hm2m(X()["kid"]["wake"] | "07:00");
  if (sl == 1170 && X()["kidSleep"].is<const char*>()) sl = hm2m(X()["kidSleep"]); if (wk == 420 && X()["kidWake"].is<const char*>()) wk = hm2m(X()["kidWake"]);
  return (m >= sl || m < wk) ? 0 : m >= sl - 30 ? 1 : m < wk + 30 ? 2 : 3; }   // 0 noc, 1 zaraz spanie, 2 rano, 3 dzień
static void cKid() { if (W > 128) { cKidW(); return; }
  int st = kidState(); bool night = st == 0; RGB sky = night ? RGB{8,10,40} : st == 1 ? RGB{90,40,60} : st == 2 ? RGB{80,120,170} : RGB{60,140,220};
  for (int y = 0; y < 64; y++) { RGB c = mixc(mixc(sky, night ? RGB{2,2,10} : RGB{140,200,255}, y / 80.0f), BLK, .55f); rect(0, y, 64, 1, c); }
  if (night) { disc(32, 24, 13, RGB{235,235,190}); disc(38, 19, 11, mixc(sky, BLK, .55f)); for (int i = 0; i < 14; i++) px((i * 23) % 62 + 1, (i * 37) % 58 + 2, ((t / 400 + i) % 5) ? RGB{200,200,230} : RGB{80,80,110}); }
  else { int sy = st == 1 ? 40 : st == 2 ? 36 : 22; RGB sc = st == 1 ? RGB{255,140,50} : YEL; disc(32, sy, 11, sc);
    for (int a = 0; a < 8; a++) { float q = a * PI / 4 + t / 2000.0f; line(32 + cosf(q) * 14, sy + sinf(q) * 14, 32 + cosf(q) * 18, sy + sinf(q) * 18, sc); } rect(0, 54, 64, 10, RGB{40,120,50}); }
  const char* TP[] = {"ŚPIMY","ZARAZ SPANIE","DZIEŃ DOBRY","DZIEŃ"}; const char* TE[] = {"SLEEP TIME","BEDTIME SOON","GOOD MORNING","DAYTIME"};
  String tt = en() ? TE[st] : TP[st]; String sl = X()["kidSleep"] | "19:30", wk = X()["kidWake"] | "07:00";
  String sub = night ? String(T("POBUDKA ","WAKE UP ")) + wk : String(T("SPANIE ","SLEEP AT ")) + sl; RGB col = night ? RGB{150,160,255} : st == 1 ? RGB{255,150,70} : YEL;
  if (one()) { rect(0, 44, 64, 20, BLK); textC(tt, 32, 46, fitK(tt, 1, 62), col); text3C(sub, 32, 56, GRY); return; }
  int c = RF(), w = rwF(); textC(pad2(now.tm_hour) + ":" + pad2(now.tm_min), c, 6, cfg.panels == 3 ? 3 : 2, night ? RGB{120,120,160} : WHT);
  textC(tt, c, cfg.panels == 3 ? 32 : 26, fitK(tt, cfg.panels == 3 ? 2 : 1, w), col); text3C(sub, c, 54, GRY);
}

// ---------- wywóz śmieci: frakcje w kolorach pojemników ----------
struct Frac { const char* id; const char* pl; const char* en; RGB c; };
static const Frac FR[] = {{"pap","PAPIER","PAPER",{40,110,255}},{"plas","TWORZYWA","PLASTIC",{255,210,0}},{"szk","SZKŁO","GLASS",{0,190,70}},{"zm","ZMIESZANE","MIXED",{150,150,156}},
  {"bio","BIO","BIO",{225,95,0}},{"bioz","BIO ZIELONE","GARDEN",{130,78,48}},{"gab","GABARYTY","BULKY",{145,95,230}},{"pop","POPIÓŁ","ASH",{240,30,140}}};   // jak w legendzie wyrzucamto.pl, dopasowane do LED
static const Frac& frac(const char* id) { for (auto& f : FR) if (id && !strcmp(id, f.id)) return f; return FR[3]; }
struct Pick { long dn; uint8_t n; const char* f[4]; };
static int trashUpcoming(Pick* out, int maxN, int loc = -1) {   // loc -1 = wszystkie adresy; zbiera w swojej tablicy, bo wołający ma miejsce tylko na maxN
  Pick P[16];
  int cnt = 0; long td = today();
  auto add = [&](long dn, const char* f) { for (int i = 0; i < cnt; i++) if (P[i].dn == dn) { for (int k = 0; k < P[i].n; k++) if (!strcmp(P[i].f[k], f)) return; if (P[i].n < 4) P[i].f[P[i].n++] = f; return; }
    if (cnt < 16) { P[cnt].dn = dn; P[cnt].n = 1; P[cnt].f[0] = f; cnt++; return; } int w = 0; for (int i = 1; i < 16; i++) if (P[i].dn > P[w].dn) w = i; if (dn < P[w].dn) { P[w].dn = dn; P[w].n = 1; P[w].f[0] = f; } };
  if (loc <= 0) for (JsonObjectConst r : X()["trash"].as<JsonArrayConst>()) { const char* f = r["f"] | "zm"; int d = r["d"] | 0, e = max(1, (int)(r["e"] | 1)); long s0 = isoDay(r["s"] | "");
    int wdT = (now.tm_wday + 6) % 7; long dn = td + ((d - wdT + 7) % 7);                    // d: 0 = poniedziałek
    if (e > 1 && s0 > 0) while (((dn - s0) / 7) % e) dn += 7;
    for (int i = 0; i < 4; i++) { add(dn, f); dn += 7 * e; } }
  for (int i = 0; i < trN; i++) if (trD[i] >= td && (loc < 0 || trL[i] == loc)) add(trD[i], trashCode(trF[i]));
  for (int i = 0; i < cnt; i++) for (int j = i + 1; j < cnt; j++) if (P[j].dn < P[i].dn) { Pick x = P[i]; P[i] = P[j]; P[j] = x; }
  int n = min(cnt, maxN); for (int i = 0; i < n; i++) out[i] = P[i]; return n;
}
static String trWhen(long dn) { long n = dn - today(); if (n == 0) return T("DZIŚ","TODAY"); if (n == 1) return T("JUTRO","TOMORROW"); int y, m, d, wd; dateOf(dn, y, m, d, wd); return DS(wd) + " " + pad2(d) + "." + pad2(m); }
static void binI(int x, int y, int w, int h, RGB c) { rect(x - 1, y, w + 2, 2, c); rect(x + w / 2 - 2, y - 2, 5, 2, c); rect(x + 1, y + 3, w - 2, h - 3, c); for (int i = x + 4; i < x + w - 3; i += 4) rect(i, y + 6, 1, h - 9, mixc(c, BLK, .45f)); }
// wspólne dla 4 wyglądów: adres (kilka adresów po kolei) i najbliższe odbiory
struct TrV { Pick P[16]; int n = 0, NL = 1, loc = 0; String LN; };
static bool trView(TrV& v, int maxN) { static int nl = 1; static uint32_t at = 0; if (!at || t - at > 10000) { nl = max(1, trashLocCount()); at = t; } v.NL = nl; v.loc = (t / 8000) % nl; if (nl > 1) v.LN = trashLocName(v.loc);
  v.n = trashUpcoming(v.P, maxN, nl > 1 ? v.loc : -1); if (!v.n) { eF = true; textC(T("USTAW ODBIORY","SET COLLECTIONS"), W / 2, 22, 1, GRY); text3C(T("W PANELU","IN THE PANEL"), W / 2, 36, SOFT); return false; } return true; }
static String trNm(const char* id) { return en() ? frac(id).en : frac(id).pl; }
static RGB trTc(const char* id) { return mixc(frac(id).c, WHT, !strcmp(id, "bioz") ? .4f : .2f); }   // napis: jaśniejszy, żeby był czytelny
static void binS(int x, int y, int w, int h, RGB c) { rect(x + w / 2 - (w > 6), y - 1, w > 6 ? 3 : 1, 1, c); rect(x, y, w, 2, c); rect(x, y + 3, w, h - 3, c); }   // wąski kosz, gdy stoi ich kilka obok siebie
static void trNames(const char* const* f, int n, int w, int x, int y) { String s[8]; RGB c[8]; n = min(n, 8); for (int i = 0; i < n; i++) { s[i] = trNm(f[i]); c[i] = trTc(f[i]); } textM(s, c, n, w, x, y); }
static void binsC(const char* const* f, int n, int cx, int y, int w, int h, float dim = 0) { int g = n > 1 ? (w > 30 ? 4 : 2) : 0, b = (w - g * (n - 1)) / n, x = cx - (b * n + g * (n - 1)) / 2; for (int i = 0; i < n; i++) { RGB c = dim > 0 ? mixc(frac(f[i]).c, BLK, dim) : frac(f[i]).c; if (b > 9) binI(x + i * (b + g) + 1, y, b - 2, h, c); else binS(x + i * (b + g), y, b, h, c); } }
static void trPages(const TrV& v, int cx, int y) { if (v.NL > 1) for (int k = 0; k < v.NL; k++) rect(cx - v.NL * 3 + k * 6, y, 3, 2, k == v.loc ? WHT : DIM); }
static void hTrash() { if (W > 128) { hTrashW(); return; }   // kosze w kolorach frakcji + następne odbiory; dwie frakcje = dwa kosze i dwa napisy
  TrV v; if (!trView(v, 3)) return; Pick& u = v.P[0]; int fi = (t / 2000) % u.n; float dm = u.dn - today() <= 1 && !blink() ? .3f : 0; String nm = trNm(u.f[fi]);
  if (one()) { if (v.NL > 1) text3C(v.LN, 32, 0, SOFT); binsC(u.f, u.n, 32, v.NL > 1 ? 8 : 6, u.n > 1 ? 44 : 22, v.NL > 1 ? 24 : 26, dm); textC(trWhen(u.dn), 32, 36, 1, GRY);
    if (u.n == 2) { for (int i = 0; i < 2; i++) text3C(trNm(u.f[i]), 32, 47 + i * 8, trTc(u.f[i])); return; } textC(nm, 32, 48, fitK(nm, 1, 62), trTc(u.f[fi]));
    for (int i = 0; i < u.n && u.n > 1; i++) rect(32 - u.n * 3 + i * 6, 59, 4, 3, i == fi ? frac(u.f[i]).c : mixc(frac(u.f[i]).c, BLK, .6f)); return; }
  binsC(u.f, u.n, 32, v.NL > 1 ? 16 : 14, u.n > 1 ? 50 : 24, 36, dm); if (v.NL > 1) { text3CW(v.LN, 59, 32, 4, GRY); trPages(v, 32, 58); }
  int x = 70, w = W - x - 4; bool two = u.n == 2; text(trWhen(u.dn), x, 3, 1, u.dn - today() <= 1 ? WHT : GRY);
  if (two) for (int i = 0; i < 2; i++) { String a = trNm(u.f[i]); int k = fitK(a, 2, w); text(a, x, 14 + i * 17 + (k < 2 ? 4 : 0), k, trTc(u.f[i])); }
  else { int k = fitK(nm, 2, w); text(nm, x, k == 2 ? 15 : 18, k, trTc(u.f[fi])); for (int i = 0; i < u.n && u.n > 1; i++) rect(x + i * 8, 32, 6, 2, i == fi ? frac(u.f[i]).c : mixc(frac(u.f[i]).c, BLK, .6f)); }
  for (int q = 1; q < v.n; q++) { int y = 27 + q * 12 + (two ? 12 : 0); if (y > 56) break; Pick& p = v.P[q]; String s2 = trWhen(p.dn); text3(s2, x, y + 1, GRY); int xx = x + tw3(s2) + 5; trNames(p.f, p.n, W - xx - 2, xx, y); } }
static void hTrash2() { if (W > 128) { hTrash2W(); return; }   // duży napis w kolorowej ramce
  TrV v; if (!trView(v, 1)) return; Pick& u = v.P[0]; int fi = (t / 2000) % u.n; RGB c = frac(u.f[fi]).c; String nm = trNm(u.f[fi]); bool soon = u.dn - today() <= 1; RGB b = soon && !blink() ? mixc(c, BLK, .6f) : c;
  rect(0, 0, W, 2, b); rect(0, 62, W, 2, b); rect(0, 0, 2, 64, b); rect(W - 2, 0, 2, 64, b); textC((soon ? String(T("WYSTAW ","PUT OUT ")) : String("")) + trWhen(u.dn), W / 2, 7, 1, soon ? WHT : GRY); int k = fitK(nm, 4, W - 12); textC(nm, W / 2, 32 - 7 * k / 2 + 2, k, c);
  if (v.NL > 1) text3C(v.LN, W / 2, 54, SOFT); else for (int i = 0; i < u.n && u.n > 1; i++) rect(W / 2 - u.n * 5 + i * 10, 55, 8, 3, i == fi ? frac(u.f[i]).c : mixc(frac(u.f[i]).c, BLK, .6f)); }
static void hTrash3() { if (W > 128) { hTrash3W(); return; }   // lista najbliższych odbiorów
  TrV v; if (!trView(v, 4)) return; int y0 = v.NL > 1 ? 10 : 3, rh = (64 - y0) / 4; if (v.NL > 1) { text3C(v.LN, W / 2, 1, GRY); }
  for (int q = 0; q < v.n; q++) { Pick& u = v.P[q]; int y = y0 + q * rh + (rh - 7) / 2; long d = u.dn - today(); String dd = d == 0 ? String(T("DZIŚ","TODAY")) : d == 1 ? String(T("JUTRO","TOMOR.")) : String((int)d) + T(" DNI"," DAYS");
    if (one()) { for (int k = 0; k < u.n; k++) rect(1, y + k * 7 / u.n, 3, (k + 1) * 7 / u.n - k * 7 / u.n, frac(u.f[k]).c); trNames(u.f, u.n, 38, 6, y); String s = d < 2 ? dd.substring(0, 4) : String((int)d) + "D"; text3(s, 63 - tw3(s), y + 1, d < 2 ? AMB : GRY); continue; }
    int bx = 3 + max(11, u.n * 6 + 2); if (u.n > 1) for (int k = 0; k < u.n; k++) binS(4 + k * 6, y, 5, 8, frac(u.f[k]).c); else rect(4, y, 6, 7, frac(u.f[0]).c); int rx = W - 3 - tw(dd, 1); if (W > 128 && d > 1) { String wn = trWhen(u.dn); rx = W - 50 - tw3(wn); text3(wn, rx, y + 1, GRY); } trNames(u.f, u.n, rx - bx - 4, bx, y); text(dd, W - 3 - tw(dd, 1), y, 1, d < 2 ? AMB : WHT);
    if (q) for (int x = 4; x < W - 4; x += 3) px(x, y0 + q * rh - 1, DIM); } }
static void hTrash4() { if (W > 128) { hTrash4W(); return; }   // tydzień: kolorowe kosze przy dniach
  TrV v; if (!trView(v, 8)) return; int cw = W / 7, x0 = (W - cw * 7) / 2; long td = today(); if (v.NL > 1 && !one()) text3C(v.LN, W / 2, 58, SOFT);
  for (int i = 0; i < 7; i++) { int y, m, d, wd; dateOf(td + i, y, m, d, wd); int cx = x0 + i * cw + cw / 2; Pick* p = nullptr; for (int q = 0; q < v.n; q++) if (v.P[q].dn == td + i) p = &v.P[q];
    text3C(DS(wd), cx, 3, i == 0 ? AMB : wd == 0 ? RED : GRY); if (one()) text3C(String(d), cx, 11, p ? WHT : SOFT); else textC(String(d), cx, 11, 1, p ? WHT : SOFT);
    if (p) { if (one()) for (int k = 0, bw = p->n > 1 ? 3 : 5, st = p->n > 2 ? 2 : 4; k < p->n; k++) binS(cx - ((p->n - 1) * st + bw) / 2 + k * st, 25, p->n > 2 ? 2 : bw, 14, frac(p->f[k]).c); else binsC(p->f, p->n, cx, 25, p->n > 1 ? cw - 3 : min(18, cw - 2), 24); }
    else rect(cx - 2, one() ? 32 : 37, 4, 1, DIM); if (i) for (int yy = 2; yy < 56; yy += 3) px(x0 + i * cw, yy, DIM); }
  if (one()) { Pick& u = v.P[0]; String nm = trNm(u.f[(t / 2000) % u.n]); text3C(trWhen(u.dn), 32, 47, GRY); text3C(nm, 32, 56, frac(u.f[(t / 2000) % u.n]).c); } }


// ---------- odjazdy ----------
static String lineTxt(const String& l) { return l.length() > 1 && l[0] == 'T' && isdigit(l[1]) ? l.substring(1) : l; }
static RGB lineCol(const String& l) { if (l == "SKM" || l == "PKM" || l.startsWith("ZKA") || (l.length() > 1 && (l[0] == 'S' || l[0] == 'R') && (isdigit(l[1]) || l[1] == 'E'))) return RGB{0,110,190}; if (l.length() > 1 && l[0] == 'T' && isdigit(l[1])) return RGB{0,150,80}; if (l.length() && l[0] == 'N') return RGB{90,60,160}; int n = l.toInt(); if (n > 0 && n < 100) return RGB{220,130,0}; return RGB{200,40,40}; }   // tramwaj < 100 (Gdańsk), noc N
static int depList(Dep* out, int maxN) { JsonVariantConst v = X()["depWalk"]; int walk = v | 0; String lines = X()["depLines"] | ""; lines.toUpperCase(); lines = "," + lines + ","; lines.replace(" ", "");
  int n = 0; time_t now_ = time(nullptr); for (int i = 0; i < deps.n && n < maxN; i++) { Dep d = deps.d[i]; int m = (d.at - now_) / 60 - walk; if (m < 0) continue; if (lines.length() > 2 && lines.indexOf("," + lineTxt(d.line) + ",") < 0) continue; d.at = m; out[n++] = d; } return n; }
static void tDep() {
  Dep D[3]; int n = depList(D, 3);
  if (!deps.ok || !n) { textC(deps.stop.length() ? deps.stop.substring(0, W / 6) : String(T("ODJAZDY","DEPARTURES")), W / 2, 14, 1, GRY);
    eF = true; textC(deps.note == "rozklad" ? T("POBIERAM ROZKŁAD","LOADING TIMETABLE") : deps.ok ? T("BRAK ODJAZDÓW","NO DEPARTURES") : T("WYBIERZ PRZYSTANEK","PICK A STOP"), W / 2, 30, 1, deps.ok ? AMB : GRY); return; }
  if (one()) { text3CW(deps.stop, 59, 32, 1, GRY);
    for (int i = 0; i < n; i++) { int y = 11 + i * 18; String lt = lineTxt(D[i].line); int bw = max(9, tw3(lt) + 3); rect(1, y, bw, 7, lineCol(D[i].line)); text3(lt, 2, y + 1, WHT); String s2 = D[i].at <= 0 ? ">>" : String((int)D[i].at);
      text(s2, 63 - tw(s2, 1), y, 1, D[i].at <= 2 ? AMB : GRN); text3L(D[i].dest, 35, bw + 3, y + 1, WHT); text3(D[i].rt ? T("NA ŻYWO","LIVE") : T("ROZKŁAD","SCHEDULE"), bw + 3, y + 9, D[i].rt ? RGB{60,140,80} : RGB{90,90,96}); } return; }
  text3(deps.stop.substring(0, W / 4 - 8), 4, 3, GRY); text3(pad2(now.tm_hour) + ":" + pad2(now.tm_min), W - 22, 3, GRY);
  for (int i = 0; i < n; i++) { int y = 14 + i * 16; String lt = lineTxt(D[i].line); int bw = max(13, tw(lt, 1) + 4); rect(4, y, bw, 9, lineCol(D[i].line)); text(lt, 4 + (bw - tw(lt, 1)) / 2, y + 1, 1, WHT);
    String s2 = D[i].at <= 0 ? ">>" : String((int)D[i].at) + " MIN"; int sx = W - tw(s2, 1) - 4; RGB c = D[i].at <= 2 ? (blink() ? AMB : BLK) : D[i].at <= 5 ? AMB : GRN;
    int room = sx - (bw + 8) - 8; String dd = D[i].dest; while (dd.length() && tw(dd, 1) > room) dd.remove(dd.length() - 1); text(dd, bw + 8, y + 1, 1, WHT); text(s2, sx, y + 1, 1, c); if (D[i].rt) disc(sx - 5, y + 4, 1, GRN);
    if (i) for (int x = 4; x < W - 4; x += 3) px(x, y - 3, DIM); }
}
static String fitTo(String s, int w, bool big) { while (s.length() && (big ? tw(s, 1) : tw3(s)) > w) s.remove(s.length() - 1); return s; }
static String hhmmIn(int m) { time_t x = time(nullptr) + m * 60; struct tm a; localtime_r(&x, &a); return pad2(a.tm_hour) + ":" + pad2(a.tm_min); }
static int walkMin() { JsonVariantConst v = X()["depWalk"]; return v | 0; }
static bool depEmpty(int n) { if (deps.ok && n) return false; eF = true; textC(deps.note == "rozklad" ? T("POBIERAM ROZKŁAD","LOADING TIMETABLE") : deps.ok ? T("BRAK ODJAZDÓW","NO DEPARTURES") : T("WYBIERZ PRZYSTANEK","PICK A STOP"), W / 2, 28, 1, deps.ok ? AMB : GRY); return true; }
static int badgeB(int x, int y, const String& l) { String lt = lineTxt(l); int bw = max(13, tw(lt, 1) + 4); rect(x, y, bw, 9, lineCol(l)); text(lt, x + (bw - tw(lt, 1)) / 2, y + 1, 1, WHT); return bw; }
static int badgeS(int x, int y, const String& l) { String lt = lineTxt(l); int bw = max(9, tw3(lt) + 3); rect(x, y, bw, 7, lineCol(l)); text3(lt, x + 1 + (bw - 1 - tw3(lt)) / 2, y + 1, WHT); return bw; }
static void tNext() {   // następny odjazd – duże minuty
  if (W > 128) { tNextW(false); return; }
  Dep D[2]; int n = depList(D, 2); if (depEmpty(n)) return; Dep& d = D[0]; int m = d.at; String big = m <= 0 ? ">>" : String(m); RGB col = m <= 2 ? (blink() ? AMB : BLK) : m <= 5 ? AMB : GRN;
  if (one()) { int bw = badgeS(2, 2, d.line); text3L(d.dest, 60 - bw, bw + 4, 3, WHT); textC(big, 32, 17, 3, col); textC("MIN", 32, 41, 1, GRY);
    if (n > 1) text3C(String(T("POTEM ","NEXT ")) + lineTxt(D[1].line) + " " + String((int)D[1].at) + "'", 32, 55, SOFT); return; }
  badgeB(4, 4, d.line); textC(big, 32, 20, 3, col); textC(m <= 0 ? T("ODJEŻDŻA","LEAVING") : "MIN", 32, 46, 1, GRY);
  int c = RF(), w = rwF(); String ds = fitTo(d.dest, w, true); if (ds.length() < d.dest.length()) text3CW(d.dest, w, c, 7, WHT); else textC(ds, c, 6, 1, WHT);
  text3C(String(T("O GODZ. ","AT ")) + hhmmIn(m + walkMin()) + (d.rt && W > 128 ? T(" · NA ŻYWO"," · LIVE") : ""), c, 20, d.rt ? RGB{60,160,90} : GRY);
  if (walkMin()) text3C(String(T("WYJDŹ ZA ","LEAVE IN ")) + String(max(0, m)) + " MIN", c, 31, AMB);
  if (n > 1) { int x0 = c - w / 2, bw = badgeB(x0, 46, D[1].line); String s2 = String((int)D[1].at) + "'"; text(s2, c + w / 2 - tw(s2, 1), 47, 1, GRN); text3L(D[1].dest, w - bw - tw(s2, 1) - 10, x0 + bw + 4, 48, SOFT); } }
static void tBoard() {  // tablica z godzinami odjazdu
  Dep D[5]; int n = depList(D, one() ? 4 : 5); if (depEmpty(n)) return; int wl = walkMin();
  if (one()) { for (int i = 0; i < n; i++) { int y = 2 + i * 15; badgeS(1, y, D[i].line); String hh = hhmmIn(D[i].at + wl); text3(hh, 63 - tw3(hh), y + 1, D[i].at <= 2 ? AMB : WHT); text3L(D[i].dest, 60, 2, y + 8, GRY); } return; }
  text3(T("ODJAZDY","DEPARTURES"), 4, 2, GRY); text3(pad2(now.tm_hour) + ":" + pad2(now.tm_min), W - 22, 2, GRY);
  bool big = true; for (int i = 0; i < n; i++) { int bw = max(11, tw3(lineTxt(D[i].line)) + 4); if (tw(D[i].dest, 1) > W - bw - 8 - tw("00:00", 1) - 10) big = false; }
  for (int i = 0; i < n; i++) { int y = 11 + i * 10; String lt = lineTxt(D[i].line); int bw = max(11, tw3(lt) + 4); rect(4, y, bw, 7, lineCol(D[i].line)); text3(lt, 4 + (bw - tw3(lt)) / 2, y + 1, WHT);
    String hh = hhmmIn(D[i].at + wl); text(hh, W - tw(hh, 1) - 4, y, 1, D[i].at <= 2 ? AMB : WHT); int room = W - bw - 8 - tw(hh, 1) - 10; RGB c = D[i].rt ? WHT : RGB{170,170,176};
    if (big) text(D[i].dest, bw + 8, y, 1, c); else text3L(D[i].dest, room, bw + 8, y + 1, c); } }
static void tLines() {  // odjazdy pogrupowane wg linii i kierunku
  Dep A[12]; int na = depList(A, 12); if (depEmpty(na)) return;
  struct G { String l, d; int m[3]; int k; } Gs[4]; int ng = 0;
  for (int i = 0; i < na; i++) { int g = -1; for (int j = 0; j < ng; j++) if (Gs[j].l == A[i].line && Gs[j].d == A[i].dest) g = j;
    if (g < 0) { if (ng >= 4) continue; g = ng++; Gs[g].l = A[i].line; Gs[g].d = A[i].dest; Gs[g].k = 0; } if (Gs[g].k < 3) Gs[g].m[Gs[g].k++] = A[i].at; }
  int show = one() ? min(3, ng) : ng, nt = W > 128 ? 3 : 2;
  for (int i = 0; i < show; i++) { G& g = Gs[i]; String ts; for (int k = 0; k < g.k && k < nt; k++) { if (k) ts += ", "; ts += g.m[k] <= 0 ? String(">>") : String(g.m[k]); } ts += " MIN"; RGB c = g.m[0] <= 2 ? AMB : GRN;
    if (one()) { int y = 2 + i * 21, bw = badgeS(1, y, g.l); text3L(g.d, 61 - bw, bw + 3, y + 1, GRY); text3(ts, 2, y + 10, c); continue; }
    int y = 3 + i * 15, bw = badgeB(4, y, g.l), tW = W > 128 ? tw(ts, 1) : tw3(ts); if (W > 128) text(ts, W - tW - 4, y + 1, 1, c); else text3(ts, W - tW - 4, y + 2, c);
    int room = W - bw - 8 - tW - 8; textL(g.d, room, bw + 8, y + 1, WHT); } }
// ---------- DASHBOARD: kafelki 64×32, dwa na panel ----------
static String nextEvent(int& days, RGB& col) {   // najbliższe wydarzenie z cfg.events
  JsonDocument d; if (deserializeJson(d, cfg.events)) return ""; long td = today(), best = 100000; String nm;
  for (JsonObject e : d.as<JsonArray>()) { const char* ds = e["d"] | ""; if (strlen(ds) < 10) continue; int y = atoi(ds), m = atoi(ds + 5), dd = atoi(ds + 8); long dn;
    if (e["y"] | false) { dn = dayNum(now.tm_year + 1900, m, dd); if (dn < td) dn = dayNum(now.tm_year + 1901, m, dd); } else dn = dayNum(y, m, dd);
    if (dn >= td && dn - td < best) { best = dn - td; nm = e["n"] | ""; const char* k = e["k"] | "event"; col = !strcmp(k, "bday") ? RGB{255,120,180} : !strcmp(k, "trip") ? CY : AMB; } }
  days = best; return nm;
}
static void cIcon(const String& k, int x, int y, RGB c) {
  if (k == "hosp") { rect(x, y, 14, 14, WHT); rect(x + 5, y + 2, 4, 10, RED); rect(x + 2, y + 5, 10, 4, RED); return; }
  if (k == "school" || k == "home") { for (int j = 0; j < (k == "home" ? 7 : 5); j++) rect(x + 7 - j, y + j, 2 * j + 1, 1, c); if (k == "home") { rect(x + 2, y + 7, 11, 7, c); rect(x + 6, y + 10, 3, 4, BLK); } else { rect(x + 1, y + 5, 13, 9, c); rect(x + 6, y + 9, 3, 5, BLK); } return; }
  rect(x + 1, y, 12, 14, c); for (int yy = y + 2; yy < y + 12; yy += 3) for (int xx = x + 3; xx < x + 12; xx += 3) rect(xx, yy, 2, 2, BLK); }
static void hCommute() {   // dojazd do pracy: 1 osoba na środku, 2–4 osoby w równych rzędach wyśrodkowanych w pionie
  int idx[4], n = 0; for (int i = 0; i < comN && n < 4; i++) if (COM[i].n.length() && (comActive(COM[i]) || previewId.startsWith("h_commute"))) idx[n++] = i;
  if (!n && comN) { textC(T("DOJAZD DO PRACY","COMMUTE"), W / 2, 22, 1, GRY); text3C(T("POZA WYBRANYMI GODZINAMI","OUTSIDE CHOSEN HOURS"), W / 2, 36, SOFT); return; }
  if (!n) { eF = true; textC(T("USTAW DOJAZDY","SET COMMUTE"), W / 2, 22, 1, GRY); text3C(T("W PANELU","IN THE PANEL"), W / 2, 36, SOFT); return; }
  bool key = commuteHasKey(); RGB IC = {200,200,210};
  auto col = [](Commute& p) { int l = p.m - p.norm; return l > 8 ? RED : l > 3 ? AMB : GRN; };
  auto val = [&](Commute& p) -> String { if (!key) return T("KLUCZ?","KEY?"); if (p.err.length()) return p.err; if (!comActive(p) && !(p.ok && previewId.startsWith("h_commute"))) return previewId.startsWith("h_commute") ? "..." : "--"; if (!p.ok) return "..."; return String(p.m) + " MIN"; };
  auto bar = [&](Commute& p, int y, int th) { if (!p.ok) return; int bw = W - 8; rect(4, y, bw, th, mixc(GRN, BLK, .55f)); rect(4, y, min(bw, bw * p.m / (p.norm * 2)), th, col(p)); };
  auto modeTx = [](Commute& p) -> String { return p.mode == "bus" ? T("KOMUNIKACJĄ","TRANSIT") : p.mode == "bike" ? T("ROWEREM","BY BIKE") : T("AUTEM","BY CAR"); };
  if (one()) { Commute& p = COM[idx[(t / 4000) % n]]; text3C(T("DOJAZD","COMMUTE"), 32, 3, SOFT); cIcon(p.ic, 4, 17, IC); text3(p.n, 22, 17, GRY); String v = val(p);
    if (p.ok && key && (comActive(p) || previewId.startsWith("h_commute"))) { String m = String(p.m); text(m, 22, 25, 1, col(p)); text3("MIN", 24 + tw(m, 1), 27, GRY); } else text3(v, 22, 27, GRY); bar(p, 44, 2);
    if (n > 1) for (int k = 0; k < n; k++) px(32 - n * 2 + k * 4, 58, k == (t / 4000) % n ? WHT : DIM); return; }
  if (W > 128) { hCommuteW(idx, n); return; }
  int h = n == 1 ? 32 : H / n, y0 = n == 1 ? 16 : (H - h * n) / 2;
  for (int i = 0; i < n; i++) { Commute& p = COM[idx[i]]; int y = y0 + i * h; String v = val(p); RGB c = p.ok ? col(p) : GRY; if (i) for (int x = 4; x < W - 4; x += 3) px(x, y, DIM);
    if (h >= 30) { cIcon(p.ic, 4, y + 3, IC); text(p.n, 24, y + 3, 1, WHT); int late = p.m - p.norm;
      text3(modeTx(p) + (p.ok ? (late > 3 ? T(" · KORKI +"," · TRAFFIC +") + String(late) + " MIN" : String(T(" · BEZ KORKÓW"," · NO TRAFFIC"))) : String("")), 24, y + 15, late > 3 && p.ok ? AMB : RGB{110,160,110});
      int k = W > 128 && v.length() < 8 ? 2 : 1; text(v, W - tw(v, k) - 4, y + (k == 2 ? 4 : 5), k, c); bar(p, y + h - 5, 2); continue; }
    int ty = y + (h - (h >= 20 ? 10 : 7)) / 2; cIcon(p.ic, 4, y + (h - 14) / 2, IC); text(p.n, 24, ty, 1, WHT);
    if (W > 128) text3(modeTx(p), 24 + tw(p.n, 1) + 8, ty + 1, RGB{110,120,110}); text(v, W - tw(v, 1) - 4, ty, 1, c); if (h >= 20) bar(p, ty + 9, 1); } }
extern bool comStyle(char v);
static void hCommute2() { comStyle('B'); hCommute(); comStyle('A'); } static void hCommute3() { comStyle('C'); hCommute(); comStyle('A'); } static void hCommute4() { comStyle('D'); hCommute(); comStyle('A'); } static void hCommute5() { comStyle('E'); hCommute(); comStyle('A'); }
static String grp(long v) { String s = String(v), o; int n = s.length(); for (int i = 0; i < n; i++) { if (i && (n - i) % 3 == 0) o += ' '; o += s[i]; } return o; }
static void playIc(int x, int y, RGB c) { for (int j = 0; j < 13; j++) rect(x + 3, y + j, (int)ceilf((13 - abs(j - 6) * 2) / 1.1f), 1, c); }
static void ytStat(const char* lab, long v, long d0) { RGB YT = {230,40,40};
  if (!ytHasKey() || !yt.ok) { eF = true; textC("YOUTUBE", W / 2, 18, 1, YT); text3C(!ytHasKey() ? T("PODAJ KLUCZ W PANELU","ADD KEY IN THE PANEL") : (yt.err.length() ? yt.err : String("...")), W / 2, 34, GRY); return; }
  String val = grp(v), dl = (v - d0 >= 0 ? "+" : "") + grp(v - d0) + T(" DZIŚ"," TODAY");
  long goal = X()["ytGoal"] | 0L; if (!goal) goal = atol(X()["ytGoal"] | "0"); String gl = goal > 0 && lab[0] == 'S' ? String(T("CEL ","GOAL ")) + grp(goal) : String("");
  if (one()) { int k = fitK(val, 2, 62), h = 5 + 4 + 13 + 5 + 7 * k + 5 + 5 + 4 + 5, y = max(1, (H - h) / 2); text3C("YOUTUBE", 32, y, YT); playIc(24, y + 9, YT); y += 9 + 13 + 5;
    textC(val, 32, y, k, WHT); y += 7 * k + 5; text3C(lab, 32, y, GRY); y += 9; text3C(dl, 32, y, GRN); return; }
  if (W > 128) { infoW(String("YOUTUBE · ") + lab, GRY, icPlay, val, WHT, dl, GRN, gl, GRY, gl.length() ? min(1.0f, (float)v / goal) : -1); return; }
  playIc(16, 19, YT); text3C("YOUTUBE", 24, 40, YT); int c = RF(), w = rwF(), k = fitK(val, W > 128 ? 3 : 2, w), h = 5 + 6 + 7 * k + 7 + 5 + (gl.length() ? 4 + 5 : 0), y = max(1, (H - h) / 2);
  text3C(lab, c, y, GRY); y += 11; textC(val, c, y, k, WHT); y += 7 * k + 7; text3C(dl, c, y, GRN); y += 9; if (gl.length()) text3C(gl, c, y, SOFT); }
static void mYt() { ytStat(T("SUBSKRYBENTÓW","SUBSCRIBERS"), yt.subs, yt.subs0); }
static void mYtV() { if (W > 128 && ytHasKey() && yt.ok) { mYtVW(); return; } ytStat(T("WYŚWIETLENIA","VIEWS"), yt.views, yt.views0); }
static void mGoal() { long goal = X()["ytGoal"] | 0; if (!goal) goal = atol(X()["ytGoal"] | "0"); RGB YT = {230,40,40};
  if (!yt.ok || goal <= 0) { eF = true; textC(T("CEL KANAŁU","CHANNEL GOAL"), W / 2, 18, 1, GRY); text3C(T("USTAW W PANELU","SET IN THE PANEL"), W / 2, 34, SOFT); return; } if (W > 128) { mGoalW(goal); return; }
  float p = min(1.0f, (float)yt.subs / goal); String pc = String((int)(p * 100)) + "%";
  if (one()) { text3C("YOUTUBE", 32, 2, YT); textC(pc, 32, 14, 2, WHT); text3C(String(T("DO ","TO ")) + grp(goal), 32, 34, GRY); rect(4, 46, 56, 4, DIM); rect(4, 46, (int)(56 * p), 4, YT); return; }
  textC(T("CEL KANAŁU","CHANNEL GOAL"), W / 2, 3, 1, GRY); String t2 = grp(yt.subs) + " / " + grp(goal); textC(t2, W / 2, 15, fitK(t2, 2, W - 8), WHT);
  rect(6, 40, W - 12, 5, DIM); rect(6, 40, (int)((W - 12) * p), 5, YT); text3C(String(T("ZOSTAŁO ","LEFT ")) + grp(max(0L, goal - yt.subs)), W / 2, 52, GRY); }


// ---------- przejścia między ekranami ----------
static uint8_t *trPrev = nullptr, *trLast = nullptr;;   // bufory przejść – w PSRAM, gdy jest
static String trCur; static uint32_t trT0 = 0; static char trKind[10] = "slideL";
static uint8_t vNoise(int x, int y) {   // gładki szum 0–255 (siatka 12 px) dla przejścia „Mgła”
  auto h = [](int a, int b) { uint32_t v = a * 374761393u + b * 668265263u; v = (v ^ (v >> 13)) * 1274126177u; return (int)((v ^ (v >> 16)) & 255); };
  int gx = x / 12, gy = y / 12, fx = x % 12, fy = y % 12; int a = h(gx, gy) * (12 - fx) + h(gx + 1, gy) * fx, b = h(gx, gy + 1) * (12 - fx) + h(gx + 1, gy + 1) * fx; return (a * (12 - fy) + b * fy) / 144; }
static void trCalm(int k, float f, int n) {   // spokojne przejścia: miękkie mieszanie obrazów, bez ruchu całego ekranu
  float s = f * f * (3 - 2 * f);
  if (k == 1) { int a = s * 256; for (int i = 0; i < n; i++) fb[i] = (trPrev[i] * (256 - a) + trLast[i] * a) >> 8; return; }
  if (k == 2) { bool out = f < .5f; float q = out ? 1 - f * 2 : f * 2 - 1; int a = q * q * (3 - 2 * q) * 256; const uint8_t* p = out ? trPrev : trLast; for (int i = 0; i < n; i++) fb[i] = (p[i] * a) >> 8; return; }
  if (k == 3) { int a = s * 256, dy = lroundf((1 - s) * 8); for (int y = 0; y < 64; y++) for (int x = 0; x < W * 3; x++) { int i = y * W * 3 + x, c = y - dy >= 0 ? trLast[(y - dy) * W * 3 + x] : 0; fb[i] = (trPrev[i] * (256 - a) + c * a) >> 8; } return; }
  static uint8_t* ns = nullptr; if (k == 5 && !ns) { ns = (uint8_t*)ps_malloc(192 * 64); if (ns) for (int y = 0; y < 64; y++) for (int x = 0; x < 192; x++) ns[y * 192 + x] = vNoise(x, y); }
  float R = hypotf(W / 2.0f, 32);
  for (int y = 0; y < 64; y++) for (int x = 0; x < W; x++) { float v; if (k == 4) v = (s * (W + 48) - x) / 48; else if (k == 5) v = (s * 1.5f - (ns ? ns[y * 192 + x] : 128) / 255.0f) * 2; else if (k == 7) v = (s * (W + 112) - x - y) / 48; else v = (s * (R + 24) - hypotf(x - W / 2.0f, y - 32)) / 24;
    int a = constrain(v, 0.0f, 1.0f) * 256, i = (y * W + x) * 3; for (int c = 0; c < 3; c++) fb[i + c] = (trPrev[i + c] * (256 - a) + trLast[i + c] * a) >> 8; } }
static void transition(const String& id) {
  if (!trPrev) { const size_t z = 192 * 64 * 3; trPrev = (uint8_t*)heap_caps_malloc(z, MALLOC_CAP_SPIRAM); trLast = (uint8_t*)heap_caps_malloc(z, MALLOC_CAP_SPIRAM);
    if (!trPrev || !trLast) { free(trPrev); free(trLast); trPrev = (uint8_t*)malloc(z); trLast = (uint8_t*)malloc(z); } if (!trPrev || !trLast) return; memset(trLast, 0, z); }
  const char* sel = X()["tr"] | "slideL"; const int n = W * 64 * 3;
  if (id != trCur) { memcpy(trPrev, trLast, n); bool had = trCur.length() > 0; trCur = id; trT0 = had ? millis() : 0;
    static const char* K[] = {"slideL","slideR","slideU","slideD","fade","wipe","dissolve","blinds","split","circ","close","diag","check","comb"}; static const char* KC[] = {"fadeS","black","rise","soft","mist","iris","diagS"};   // KC: spokojne
    strncpy(trKind, !strcmp(sel, "random") ? K[random(14)] : !strcmp(sel, "calm") ? KC[random(7)] : sel, 9); }
  int calm = !strcmp(trKind, "fadeS") ? 1 : !strcmp(trKind, "black") ? 2 : !strcmp(trKind, "rise") ? 3 : !strcmp(trKind, "soft") ? 4 : !strcmp(trKind, "mist") ? 5 : !strcmp(trKind, "iris") ? 6 : !strcmp(trKind, "diagS") ? 7 : 0;
  int D = (calm ? (calm == 3 ? 1000 : 1400) : 550) * (X()["trSp"] | 1.0f); D = constrain(D, 150, 4000);
  memcpy(trLast, fb, n); uint32_t e = millis() - trT0; if (!trT0 || !strcmp(trKind, "none") || e >= (uint32_t)D) return;
  float f = (float)e / D; if (calm) { trCalm(calm, f, n); return; } f = f < .5f ? 2 * f * f : 1 - powf(-2 * f + 2, 2) / 2; int ox = lroundf(f * W), oy = lroundf(f * 64);
  for (int y = 0; y < 64; y++) for (int x = 0; x < W; x++) { uint8_t* o = fb + (y * W + x) * 3; const uint8_t* s = nullptr;
    if (!strcmp(trKind, "slideL")) { int sx = x + ox; s = sx < W ? trPrev + (y * W + sx) * 3 : trLast + (y * W + sx - W) * 3; }
    else if (!strcmp(trKind, "slideR")) { int sx = x - ox; s = sx >= 0 ? trPrev + (y * W + sx) * 3 : trLast + (y * W + sx + W) * 3; }
    else if (!strcmp(trKind, "slideU")) { int sy = y + oy; s = sy < 64 ? trPrev + (sy * W + x) * 3 : trLast + ((sy - 64) * W + x) * 3; }
    else if (!strcmp(trKind, "slideD")) { int sy = y - oy; s = sy >= 0 ? trPrev + (sy * W + x) * 3 : trLast + ((sy + 64) * W + x) * 3; }
    else if (!strcmp(trKind, "fade")) { const uint8_t *p = trPrev + (y * W + x) * 3, *c = trLast + (y * W + x) * 3; for (int k = 0; k < 3; k++) o[k] = p[k] * (1 - f) + c[k] * f; continue; }
    else if (!strcmp(trKind, "wipe")) { s = x < ox ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3; if (x == ox) { o[0] = 255; o[1] = 190; o[2] = 60; continue; } }
    else if (!strcmp(trKind, "dissolve")) s = ((x * 7919 + y * 104729) % 997) / 997.0f < f ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;
    else if (!strcmp(trKind, "blinds")) s = (y % 8) < f * 8 ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;
    else if (!strcmp(trKind, "circ")) s = hypotf(x - W / 2.0f, y - 32) < f * (hypotf(W / 2.0f, 32) + 1) ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;
    else if (!strcmp(trKind, "close")) s = fabsf(x - W / 2.0f) > (1 - f) * W / 2 ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;
    else if (!strcmp(trKind, "diag")) s = x + y < f * (W + 64) ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;
    else if (!strcmp(trKind, "check")) { float q = ((x >> 3) + (y >> 3)) & 1 ? f * 2 - 1 : f * 2; s = (x & 7) < q * 8 ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3; }
    else if (!strcmp(trKind, "comb")) s = (y >> 2 & 1 ? x < ox : W - 1 - x < ox) ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;
    else s = fabsf(x - W / 2.0f) < f * W / 2 ? trLast + (y * W + x) * 3 : trPrev + (y * W + x) * 3;   // split
    o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; }
}


// ---------- ekrany nowych czujników ----------
static void gauge(int x, int y, int w, float v, float mx, const float* z, const RGB* zc, int n) { for (int i = 0; i < n; i++) rect(x + lroundf(w * z[i] / mx), y, max(1, (int)lroundf(w * (z[i + 1] - z[i]) / mx) - 1), 4, mixc(zc[i], BLK, .45f)); arrow(x + lroundf(w * min(v, mx * .995f) / mx), y - 5, false, 4, WHT); }
static float prH[36]; static int prN = 0;
float pressDrop3h() { static uint32_t ht = 0; if (!isnan(sens.press) && (!ht || millis() - ht > 300000UL)) { ht = millis(); if (prN < 36) prH[prN++] = sens.press; else { memmove(prH, prH + 1, 35 * sizeof(float)); prH[35] = sens.press; } } return prN > 1 ? prH[0] - sens.press : 0; }   // 3 h co 5 min
bool press3hOk() { return prN >= 36; }   // pełne 3 godziny od włączenia
String pressJson() { String o = "["; for (int i = 0; i < prN; i++) { if (i) o += ','; o += String(prH[i], 1); } return o + "]"; }
static void hPress() {
  if (!sens.bme || isnan(sens.press)) { noSensor("CZUJNIK BME688","BME688 SENSOR"); return; }
  float drop = pressDrop3h(); XCache& x = X(); float lim = x["pDrop"] | 2.0f; bool chg = drop >= lim;
  String v = String((int)lroundf(sens.press)), sub = chg ? T("IDZIE ZMIANA","WEATHER CHANGING") : T("STABILNIE","STEADY"); RGB c = chg ? AMB : GRN;
  if (one()) { text3C(T("CIŚNIENIE","PRESSURE"), 32, 6, GRY); textC(v, 32, 16, 2, AMB); text3C("HPA", 32, 34, GRY); textC(sub, 32, 44, fitK(sub, 1, 62), c); return; }
  if (W > 128) { hPressW(); return; }
  ring(32, 32, 16, GRY); ring(32, 32, 15, GRY); float a = -2.2f + constrain((sens.press - 990) / 50, 0.0f, 1.0f) * 2.6f; line(32, 32, 32 + cosf(a) * 12, 32 + sinf(a) * 12, AMB, 2); disc(32, 32, 2, AMB);
  int cc = RF(), w = rwF(), k = fitK(v, cfg.panels == 3 ? 3 : 2, w); textC(T("CIŚNIENIE","PRESSURE"), cc, 6, 1, GRY); textC(v, cc, 16, k, AMB); text3C("HPA", cc, 18 + 7 * k, GRY); textC(sub, cc, 27 + 7 * k, 1, c);
}
static void hVoc() {
  if (!sens.bme || sens.iaq < 0) { noSensor("CZUJNIK BME688","BME688 SENSOR"); return; } int v = sens.iaq; XCache& x = X(); int warn = x["iaqWarn"] | 150;
  RGB c = v < 50 ? GRN : v < 100 ? RGB{160,220,60} : v < warn ? AMB : RED; String sub = v < 50 ? T("ŚWIETNE","EXCELLENT") : v < 100 ? T("DOBRE","GOOD") : v < warn ? T("ŚREDNIE","FAIR") : T("PRZEWIETRZ","OPEN A WINDOW");
  static const float Z[] = {0, 50, 100, 150, 200, 300}; static const RGB ZC[] = {GRN, {160,220,60}, AMB, RED, {150,0,80}};
  if (one()) { text3C(T("POWIETRZE","AIR"), 32, 4, GRY); textC(String(v), 32, 14, 2, c); text3C("IAQ", 32, 32, GRY); textC(sub, 32, 42, fitK(sub, 1, 62), c); gauge(4, 58, 56, v, 300, Z, ZC, 5); return; }
  if (W > 128) { hVocW(); return; }
  for (int i = 0; i < 3; i++) for (int a = 0; a < 14; a++) px(24 + i * 8 + lroundf(sinf(a / 2.0f + t / 400.0f + i) * 2), 38 - a, mixc(GRN, BLK, a / 16.0f));
  int cc = RF(), w = rwF(); textC(T("JAKOŚĆ POWIETRZA","AIR QUALITY"), cc, 4, 1, GRY); textC(String(v), cc, 14, 3, c); text3C("IAQ", cc, 37, GRY); textC(sub, cc, 45, 1, c); gauge(SPL + 4, 58, W - SPL - 10, v, 300, Z, ZC, 5);
}
static void hRadar() {
  if (!sens.ldOk) { noSensor("RADAR LD2410C (UART)","LD2410C RADAR (UART)"); return; } if (W > 128) { hRadarW(); return; } bool p = sens.ldState != 0; float d = sens.ldDist / 100.0f; RGB col = p ? GRN : GRY; int cx = 32, cy = 56, R = 44;
  for (int a = -150; a <= -30; a += 3) { float q = a * PI / 180; for (float f : {0.33f, 0.66f, 1.0f}) px(cx + cosf(q) * R * f, cy + sinf(q) * R * f, RGB{45,45,52}); }
  if (p) { XCache& x = X(); float gate = (x["ldRes"] | 0) ? (x["ldGateF"] | 1.6f) : (x["ldGate"] | 3.0f); float r = min((float)R, R * d / gate); disc(cx, cy - r, 3, (t / 400) % 2 ? GRN : mixc(GRN, WHT, .4f)); } disc(cx, cy, 2, AMB);
  String v = p ? nf(d, 1) + " M" : String(T("PUSTO","NOBODY"));
  if (one()) { textC(v, 32, 2, 1, col); return; }
  int c = RF(), w = rwF(); textC(T("PRZY BIURKU","AT THE DESK"), c, 4, 1, GRY); textC(v, c, 16, fitK(v, 2, w), col);
  text3C(p ? (sens.ldMove > 20 ? T("W RUCHU","MOVING") : T("SIEDZI BEZ RUCHU","SITTING STILL")) : T("NIKOGO NIE MA","NOBODY HERE"), c, 36, p ? WHT : AMB);
  if (cfg.panels == 3) { int bx = SPL + 10, bw = W - SPL - 20; text3(String(T("RUCH ","MOVE ")) + sens.ldMove, bx, 46, GRY); rect(bx + 50, 47, bw - 50, 3, DIM); rect(bx + 50, 47, (bw - 50) * sens.ldMove / 100, 3, AMB);
    text3(String(T("BEZRUCH ","STILL ")) + sens.ldStill, bx, 54, GRY); rect(bx + 50, 55, bw - 50, 3, DIM); rect(bx + 50, 55, (bw - 50) * sens.ldStill / 100, 3, GRN); }
}

#include "screens_more.inc"
#include "screens_fin.inc"
#include "screens_misc.inc"
#include "screens_uni.inc"
#include "screens_sport.inc"
#include "screens_soc.inc"
#include "screens_tz.inc"
#include "screens_extra.inc"
#include "screens_gar.inc"
#include "screens_sens.inc"
#include "screens_spot.inc"
#include "screens_uninew.inc"
#include "screens_uni3.inc"
#include "screens_wxnew.inc"
#include "screens_cal.inc"
#include "screens_plane.inc"
#include "screens_ntsens.inc"
#include "screens_ntmix.inc"
#include "screens_ntsys.inc"
#include "screens_clk.inc"
#include "screens_wxw.inc"
#include "screens_cal2.inc"
#include "screens_k3.inc"
#include "screens_d3.inc"
#include "screens_dash.inc"
#include "screens_finw.inc"
#include "screens_sensw.inc"
#include "screens_homew.inc"
#include "screens_cdw.inc"
#include "screens_sportw.inc"
#include "screens_netw.inc"
#include "screens_transw.inc"
#include "screens_spotw.inc"
#include "screens_uniw.inc"
#include "screens_pres.inc"
const Group GROUPS[] = {{"dash","Pulpity","Dashboards"},{"clk","Czas","Time"},{"date","Data","Date"},{"cal","Kalendarz","Calendar"},{"wx","Pogoda","Weather"},{"home","Odbiór odpadów","Waste"},{"sens","Pomiary i czujniki","Sensors"},{"fin","Finanse","Finance"},{"trans","Transport","Transport"},{"plane","Samoloty","Planes"},{"sport","Sport","Sport"},{"rss","RSS","RSS"},{"media","Media społecznościowe","Social media"},{"cd","Odliczanie","Countdown"},{"net","Stan urządzenia","Device status"},{"wall","Animacje i logo","Logo wallpapers"},{"spot","Spotify","Spotify"},{"uni","UniFi","UniFi"},{"sys","Ekrany systemowe","Startup"}};
const int GROUP_COUNT = sizeof(GROUPS) / sizeof(GROUPS[0]);
const Screen SCREENS[] = {
  {"m_spot","spot","Teraz gra","Now playing",mSpot},{"sp_big","spot","Duży tytuł utworu","Large title",spBig},{"sp_back","spot","Okładka w tle","Cover background",spBack},{"sp_vinyl","spot","Płyta winylowa","Vinyl record",spVinyl},{"sp_tape","spot","Kaseta magnetofonowa","Cassette",spTape},{"sp_wave","spot","Fala dźwięku","Track wave",spWave},{"sp_clock","spot","Zegar i muzyka","Clock & music",spClock},{"sp_next","spot","Teraz i następnie","Up next",spNext},
  {"s_conn","net","Stan połączenia","Connection overview",sOver},{"s_path","net","Droga do internetu","Path to the internet",sPath},{"s_rssi","net","Siła sygnału Wi-Fi","Wi-Fi signal",sSigW},{"s_ping","net","Opóźnienia połączenia","Connection monitoring",sPingW},{"s_pingg","net","Wykres opóźnień","Connection monitoring – chart",sPingG},{"s_net","net","Szczegóły sieci","Network details",sNetW},{"s_ip","net","Adres urządzenia","Address & QR code",sIpW},{"s_data","net","Dostępność danych","Data sources",sData},{"s_heap","net","Pamięć urządzenia","Device resources",sRes},{"s_up","net","Czas bez przerwy","Uptime",sUpW},{"s_ntp","net","Synchronizacja czasu","Exact time",sNtpW},{"s_updchk","net","Wersja oprogramowania","Version & updates",sVerW},
  {"o_all","cd","Wszystkie odliczania","Countdowns at a glance",oAll},{"o_next","cd","Najbliższe wydarzenie","Next event",oNext},{"o_list","cd","Lista wydarzeń","Event list",oList},{"o_bar","cd","Wydarzenia na osi czasu","Event timeline",oAxis},{"o_bday","cd","Do urodzin","Birthday",oBday},{"o_trip","cd","Do wyjazdu","Trip",oTrip},{"o_today","cd","Dzisiejsza okazja","Today we celebrate",oToday},{"o_fest","cd","Do świąt","Holidays & New Year",oFest},{"o_seas","cd","Do zmiany pory roku","Seasons",oSeas},{"o_summer","cd","Do lata","To summer",oSummer},{"o_fri","cd","Do piątku po południu","To Friday 15:00",oFriday},{"o_work","cd","Do końca pracy","Until end of work",oWork},
  {"f_mkt","fin","Rynki w skrócie","Markets today",fMkt},{"f_fx","fin","Kursy walut","Exchange rates",fFx},{"f_fx1","fin","Wykres kursu waluty","Currency 30-day chart",fFx1},{"f_conv","fin","Przelicznik walut","Currency converter",fConv},{"f_stkl","fin","Lista moich spółek","My stocks – list",fStkL},{"f_stk1","fin","Wykres akcji","Stock with chart",fStk1},{"f_stk","fin","Akcje na pasku","Stocks ticker",fStk},{"f_wig","fin","Indeks WIG20","WIG20 index",fWig},{"f_heat","fin","Mapa zmian WIG20","WIG20 heatmap",fHeat},{"f_move","fin","Największe zmiany WIG20","WIG20 movers",fMove},{"f_crypto","fin","Kursy kryptowalut","Crypto",fCrypto},{"f_btc1","fin","Wykres Bitcoina","Bitcoin with chart",fBtc1},{"f_gold","fin","Złoto i srebro","Precious metals",fGold},{"f_gold1","fin","Wykres ceny złota","Gold with chart",fGold1},{"f_eco","fin","Stopy procentowe i inflacja","Rates & inflation",fEco},{"f_world","fin","Giełdy świata","World markets",fWorld},
  {"h_all","sens","Wszystkie pomiary","Room at a glance",hAll},{"h_comf","sens","Komfort w pokoju","Room comfort",hComf},{"h_temp","sens","Temperatura","Indoor temperature",hTemp},{"h_hum","sens","Wilgotność","Indoor humidity",hHum},{"h_co2","sens","Dwutlenek węgla","CO2",hCo2},{"h_voc","sens","Zanieczyszczenia powietrza","Air quality (VOC)",hVoc},{"h_press","sens","Ciśnienie i zmiany","Pressure & trend",hPress},{"h_light","sens","Natężenie światła","Light",hLight},{"h_tempg","sens","Wykres temperatury","Temperature chart",hTempC},{"h_humg","sens","Wykres wilgotności","Humidity chart",hHumC},{"h_co2g","sens","Wykres dwutlenku węgla","CO2 chart",hCo2C},{"h_luxg","sens","Wykres światła","Light chart",hLuxC},{"h_day","sens","Pomiary z doby","Room last 24 h",hDayR},{"h_inout","sens","Wewnątrz i na zewnątrz","Indoors & outdoors",hInOut},{"h_vent","sens","Kiedy wietrzyć","When to air out",hVent},{"h_mold","sens","Ryzyko pleśni","Dew point & mould risk",hMold},{"h_desk","sens","Czas przy biurku","Desk presence",hDesk},{"h_radar","sens","Odległość od biurka","Presence at desk (radar)",hRadar},{"h_pfan","sens","Radar obecności","Radar from above",hPFan},{"h_pzone","sens","Ruch w pomieszczeniu","Movement by zone",hPZone},{"h_pday","sens","Dziś przy biurku","Day at the desk",hPDay},{"h_pweek","sens","Tydzień przy biurku","Week at the desk",hPWeek},{"h_level","sens","Poziomica","Spirit level",hLevel},{"h_power","sens","Pobór prądu","Energy use",hPower},
  {"w_alert","wx","Ostrzeżenia pogodowe","Alerts (only when active)",wAlert},{"w_now","wx","Pogoda teraz","Now",wNow},{"w_scene","wx","Widok za oknem","Outside the window",wScene},{"w_big","wx","Duża temperatura","Large temperature",wBig},{"w_all","wx","Szczegółowa pogoda","Now in detail",wAll},{"w_feel","wx","Odczuwalna i słońce","Feels like & UV",wFeel},{"w_hours","wx","Prognoza godzinowa","Hour by hour",wHours},{"w_hour","wx","Wykres na 12 godzin","12 h chart",wHour},{"w_24","wx","Wykres na dobę","24-hour chart",w24},{"w_part","wx","Cztery pory dnia","Morning to night",wParts},{"w_next","wx","Opady przez 3 godziny","Rain in the next 3 hours",wNext},{"w_rain","wx","Szansa na deszcz","Rain chance",wRain},{"w_tmrw","wx","Jutro","Tomorrow",wTmrw},{"w_wknd","wx","Weekend","Weekend weather",wWknd},{"w_fc","wx","Prognoza na kilka dni","Daily forecast",wFc},{"w_5d","wx","Temperatury na 5 dni","5 days with ranges",w5d},{"w_week","wx","Prognoza na 7 dni","7-day forecast",wWeek},{"w_wind","wx","Wiatr","Wind",wWind},{"w_hum","wx","Wilgotność i ciśnienie","Humidity & pressure",wHum},{"w_press","wx","Wykres ciśnienia","Pressure chart",wPress},{"w_air","wx","Jakość powietrza","Air quality",wAir},{"w_sun","wx","Wschód i zachód słońca","Sunrise & sunset",wSun},{"w_multi","wx","Miasta w kolumnach","Several locations – columns",wMulti},{"w_multi2","wx","Miasta na liście","Several locations – list",wMultiL},
  {"t_plal","plane","Gdzie wypatrywać samolotu","Alerts: when and where to look",tPlAlert},{"t_plane","plane","Samolot nad domem","Plane overhead",tPlane},{"t_plcard","plane","Karta lotu","Flight card",tPlCard},{"t_plinfo","plane","Szczegóły lotu","Flight data",tPlInfo},{"t_plroute","plane","Trasa lotu","Flight route",tPlRoute},{"t_pltype","plane","Model samolotu","What plane is it",tPlType},{"t_plfly","plane","Samolot w przelocie","Fly-by with a banner",tPlFly},{"t_plwin","plane","Kierunek obserwacji","Where to look",tPlWin},{"t_plradar","plane","Radar samolotów","Planes – radar",tPlRadar},{"t_plalt","plane","Samoloty na różnych wysokościach","Sky cross-section",tPlAlt},{"t_planes","plane","Lista samolotów","Planes – list",tPlanes},{"t_plapt","plane","Przyloty i odloty","Airport – arrivals and departures",tPlApt},{"t_plapw","plane","Pogoda na lotnisku","Airport – weather",tPlApw},{"t_pltop","plane","Rekordziści na niebie","Closest, highest, fastest",tPlTop},{"t_plday","plane","Dzisiejsze przeloty","Planes today",tPlDay},{"t_plsum","plane","Podsumowanie przelotów","Day summary",tPlSum},
  {"c_word","clk","Godzina słownie","Word clock",cWord},{"c_word2","clk","Godzina słownie dokładnie","Words, to the minute",cWord2},{"c_grid","clk","Słowny z osią czasu","Words with an hour line",w3Line},{"c_big","clk","Duże cyfry","Large digits",c3Big},{"c_bar","clk","Pasek sekund","Seconds bar",cBar},{"c_sec","clk","Godzina z sekundami","With seconds",cSec},{"c_ana","clk","Tarcza ze wskazówkami","Analog face",cAna},{"c_roll","clk","Zegar bębnowy","Rolling drums",cRoll},{"c_fill","clk","Wypełnianie cyfr","Filling hour",cFill},{"c_rule","clk","Linijka czasu","Time ruler",cRule},{"c_sky","clk","Zegar na tle nieba","City sky",cSky},{"c_day","clk","Pasek doby","Day bar",cDayBar},{"c_ampm","clk","Zegar 12-godzinny","12 h AM/PM",cAmPm},{"c_world","clk","Mój czas i świat","World clock + local",cWorld},{"c_zones","clk","Godziny na świecie","Selected zones only",cZones},{"c_kid","clk","Zegar dla dziecka","Clock for kids",cKid},
  {"d_day","date","Dzień i tydzień","Day and week",d3Day},{"d_day2","date","Dzień z jasnym tłem","Day and week – white box",d3Day2},{"d_word","date","Data słownie","Date in words",dWord},{"d_big","date","Duża data","Large date",d3Big},{"d_card","date","Kartka z kalendarza","Calendar page",d3Card},{"d_month","date","Cały miesiąc","Month calendar",d3Month},{"d_3m","date","Dwa miesiące","Two months",d33m},{"d_2w","date","Trzy tygodnie","Three weeks",d32w},{"d_week","date","Do weekendu","To the weekend",d3Wknd},{"d_wk","date","Numer tygodnia","Week number",d3Wk},{"d_mprog","date","Do końca miesiąca","Month progress",d3Mprog},{"d_year","date","Do końca roku","Year progress",d3Year},{"d_dots","date","Rok w kropkach","Year in dots",d3Dots},{"d_season","date","Pory roku","Season",d3Season},{"d_sun","date","Dzień i noc","Day and night length",dSun},{"d_moon","date","Faza Księżyca","Moon phase",dMoon},{"d_trade","date","Niedziele handlowe","Shopping Sunday",d3Trade},
  
  
  {"t_logo","wall","Logo z napisem","Logo & wordmark",wLogo},{"t_grid","wall","Falujące kropki","Dot wave",wGrid},{"t_pulse","wall","Pulsujące logo","Logo pulse",wPulse},{"t_rain","wall","Deszcz kropek","Falling dots",wRainLogo},{"t_border","wall","Świetlna ramka","Light frame",wBorder},{"t_night","wall","Gwiazdozbiór","Constellation",wNight},{"t_plasma","wall","Świetlna fala","Wordmark light wave",wPlasma},{"t_code","wall","Napis z kropek","Dots build the wordmark",wCode},{"t_fire","wall","Iskrzące logo","Logo sparks",wFire},{"t_snow","wall","Śnieg na napisie","Snow on the wordmark",wSnowfall},{"t_warp","wall","Lecące kropki","Dot flight",wWarp},{"t_aurora","wall","Dywan kropek","Dot carpet",wAurora},{"t_life","wall","Logo z kropek","Dots form the logo",wLife},{"t_bounce","wall","Skaczące logo","Bouncing logo",wBounce},{"t_lava","wall","Obracające się logo","Rotating logo",wLava},{"t_eq","wall","Wielki napis","Giant wordmark",wEqualizer},
  {"x_custom","dash","Mój układ 1","My dashboard 1",xCustom},{"x_custom2","dash","Mój układ 2","My dashboard 2",xCustom2},{"x_custom3","dash","Mój układ 3","My dashboard 3",xCustom3},{"x_custom4","dash","Mój układ 4","My dashboard 4",xCustom4},
  {"x_main","dash","Mój dzień","My day",xMain},{"x_wx","dash","Przegląd pogody","Weather",xWx},{"x_sens","dash","Powietrze i pomiary","Air & sensors",xSens},{"x_home","dash","Co w domu","Home",xHome},{"x_fin","dash","Przegląd finansów","Finance",xFin},{"x_net","dash","Stan sieci","Network & UniFi",xNet},{"x_commute","dash","Odjazdy i dojazdy","Transport",xCom},{"x_plane","dash","Samoloty i muzyka","Planes & music",xPlane},
  {"k_next","cal","Zbliżające się wydarzenie","Alerts (when an event is near)",kNext},{"k_first","cal","Najbliższe wydarzenie","Next event – large",kFirst},{"k_agenda","cal","Lista na kolejne dni","Agenda – next days",kAgenda},{"k_aga","cal","Prosta lista wydarzeń","Agenda – simple",k3AgA},{"k_agb","cal","Lista z wyróżnionym dziś","Agenda – today highlighted",k3AgB},{"k_agc","cal","Lista z kropkami","Agenda – dotted columns",k3AgC},{"k_brief","cal","Dzień w skrócie","Day in brief",kBrief},{"k_today","cal","Plan dnia","Today",k3Today},{"k_tdl","cal","Dzisiejsze wydarzenia","Today – list",kTdl},{"k_lane","cal","Plan dnia według osób","Day plan by person",kLane},{"k_free","cal","Wolny czas dziś","Free time today",kFree},{"k_tom","cal","Jutro","Tomorrow",k3Tom},{"k_two","cal","Dziś i jutro","Today and tomorrow",k3Two},{"k_wknd","cal","Weekend","Weekend",k3Wknd},{"k_week","cal","Wydarzenia tygodnia","Week",k3Week},{"k_load","cal","Zajętość tygodnia","Week load",kLoad},{"k_now","cal","Teraz i potem","Now and next",kNow},{"k_3d","cal","Trzy dni","Three days",k3Days},{"k_wgrid","cal","Tydzień godzinowo","Week – hour grid",kWGrid},{"k_span","cal","Wydarzenia wielodniowe","Multi-day events, from–to",kSpan},{"k_month","cal","Miesiąc z wydarzeniami","Month with events",k3Month},{"k_count","cal","Dni do wydarzeń","Days to go",kCnt},{"k_occ","cal","Urodziny i rocznice","Birthdays & anniversaries",k3Occ},{"k_who","cal","Najbliższe plany osób","People – what is next",k3Who},
  
  
  
  
  
  
  
  
  {"h_trash","home","Kosze i terminy","Waste – bin",hTrash},{"h_trash2","home","Najbliższy odbiór","Waste – large text",hTrash2},{"h_trash3","home","Lista odbiorów","Waste – list",hTrash3},{"h_trash4","home","Odbiory w tygodniu","Waste – week",hTrash4},{"m_yt","media","Subskrybenci YouTube","YouTube – subscribers",mYt},{"m_ytv","media","Dzisiejsze wyświetlenia YouTube","YouTube – views today",mYtV},{"m_tw","media","Widzowie Twitch","Twitch – live",mTw},{"m_game","media","Aktualna gra Steam","Steam – now playing",mGame},{"m_news","rss","Wiadomości po kolei","One headline",mNews},{"m_newsl","rss","Lista wiadomości","Headline list",mNewsL},{"m_pod","rss","Odcinek podcastu","RSS podcast",mPod},{"m_goal","media","Cel subskrypcji YouTube","YouTube – channel goal",mGoal},{"m_ytall","media","Statystyki YouTube","YouTube – overview",mYtAll},{"m_brief","media","Wszystkie kanały","Social at a glance",mBrief},{"p_live","sport","Mecz na żywo","Live match",pLive},{"p_last","sport","Ostatni wynik","Last result",pLast},{"p_next","sport","Następny mecz","Next match",pNext},{"p_all","sport","Wyniki moich drużyn","My teams – overview",pAll},
  {"u_dash","uni","Przegląd sieci","Network overview",uDash},{"u_traf","uni","Ruch przez dobę","Internet traffic – 24 h",uTraf},{"u_isp","uni","Jakość łącza przez dobę","Link – last 24 h",uIsp},{"u_rec","uni","Ostatnie połączenia urządzeń","Last connected",uRec},{"u_wan","uni","Wykorzystanie łącza","Internet link",uWan},{"u_hub","uni","Centrum sieci","Network hub",uHub},{"u_gear","uni","Sprzęt w skrócie","Gear at a glance",uGear},{"u_now","uni","Ruch internetowy teraz","Internet now",uNow},{"u_week","uni","Jakość łącza przez tydzień","Link – last 7 days",uWeek},{"u_ports","uni","Porty przełącznika","Switch ports",uPorts},{"u_radio","uni","Jakość Wi-Fi","Wi-Fi quality",uRadio},{"u_hw","uni","Stan urządzeń sieciowych","Device health",uHw},{"u_src","uni","Urządzenia według lokalizacji","Clients: type and location",uSrc},{"u_use","uni","Dzisiejszy transfer danych","Data used today",uUse},{"u_sens","uni","Czujniki bezpieczeństwa","Protect sensors",uSens},{"u_guest","uni","Wi-Fi dla gości","Guest Wi-Fi (QR)",uGuest},
  {"t_two","trans","Dwa przystanki","Two stops",tTwo},{"t_bike","trans","Dostępne rowery MEVO","MEVO bikes",tBike},{"t_alert","trans","Utrudnienia w ruchu","Disruptions",tAlert},{"t_nightl","trans","Odjazdy nocne","Night lines",tNight},{"t_dest","trans","Odjazdy w jednym kierunku","Towards a direction",tDest},{"t_delay","trans","Opóźnione odjazdy","Delays",tDelay},{"t_dep","trans","Najbliższe odjazdy","Next departures",tDep},{"t_next","trans","Następny odjazd","Next departure (big)",tNext},{"t_board","trans","Tablica odjazdów","Board with times",tBoard},{"t_lines","trans","Odjazdy według linii","By line",tLines},{"t_leave","trans","Kiedy wyjść z domu","Leave in…",tLeave},{"t_tl","trans","Odjazdy na osi czasu","30-min timeline",tTimeline},{"t_train","trans","Odjazdy pociągów","Trains only",tTrain},{"t_bus","trans","Odjazdy autobusów","Buses only",tBus},{"t_tb","trans","Odjazdy trolejbusów","Trolleybuses only",tTrolley},
  {"h_commute","trans","Dojazd z trasą","Commute – road",hCommute},{"h_commute2","trans","Prosty czas dojazdu","Commute – simple",hCommute2},{"h_commute3","trans","Dojazd z ikonami","Commute – icon on the left",hCommute3},{"h_commute4","trans","Dojazdy w kolumnach","Commute – columns",hCommute4},{"h_commute5","trans","Dojazd z paskiem czasu","Commute – time bar",hCommute5},
  
  
  
  
  
  
  
  
  {"s_lost","sys","Brak połączenia Wi-Fi","Disconnected",sLost},
  
  {"s_boot","sys","Uruchamianie urządzenia","Boot screen",sBoot},{"s_upd2","sys","Postęp na pasku","Update – bar",sUpd2},{"s_upd3","sys","Postęp w pierścieniu","Update – ring",sUpd3},{"s_upd4","sys","Etapy aktualizacji","Update – steps",sUpd4},{"s_upd5","sys","Postęp z logo","Update – logo",sUpd5},{"s_upd6","sys","Postęp z falą","Update – wave",sUpd6},{"s_upd7","sys","Postęp z rakietą","Update – rocket",sUpd7},{"s_upd8","sys","Postęp z wężem","Update – snake",sUpd8},{"s_ap","sys","Konfiguracja Wi-Fi","Wi-Fi setup (QR)",sAp},
  {"s_wait","sys","Łączenie z Wi-Fi","Connecting",sWait},{"s_ok","sys","Połączono z Wi-Fi","Connected",sOk},{"s_reset","sys","Przywracanie ustawień fabrycznych","Factory reset",sReset},
  {"g_park","sys","Asystent parkowania","Parking demo",gParkDemo},{"g_stats","sys","Dokładność parkowania","Parking stats",gStats},{"co","sys","Alarm czadu","CO alarm",gaCo},{"door","sys","Otwarta brama","Gate open",gaDoor},
  {"fault","sys","Awaria czujnika","Sensor fault",gaFault},{"work","sys","Jasne światło","Work light",gaWork},{"hello","sys","Powitanie","Welcome",gaHello},{"bye","sys","Pożegnanie","Goodbye",gaBye}};
const int SCREEN_COUNT = sizeof(SCREENS) / sizeof(SCREENS[0]);

static const Screen* findScreen(const String& k) { int c = k.indexOf('~'); const String id = c < 0 ? k : k.substring(0, c); for (int i = 0; i < SCREEN_COUNT; i++) if (id == SCREENS[i].id) return &SCREENS[i]; return nullptr; }
static bool inList(const String& list, const char* id) { String l = "," + list + ","; return l.indexOf("," + String(id) + ",") >= 0; }

// śnieg na wybranych ekranach
struct Flake { float x, y, v; }; static Flake fl[40]; static int flN = 0;
// motyw: spadające płatki, liście, iskry, serca – tylko na czarnych pikselach
struct Thm { const char* id; RGB c[4]; int n; float v; int dir; bool tw, heart, big, tall = false; };
static const Thm THM[] = {{"xmas",{{190,195,215}},1,.25f,1,false,false,false},{"ny",{{255,210,60},{255,90,90},{80,200,255}},3,.2f,-1,true,false,false},{"valentine",{{255,90,140},{255,150,180}},2,.18f,-1,false,true,false},
  {"easter",{{255,200,230},{200,240,190},{255,240,170},{190,220,255}},4,.2f,1,false,false,false},{"spring",{{255,190,220},{255,255,255}},2,.22f,1,false,false,false},{"summer",{{255,230,120},{180,255,120}},2,.06f,0,true,false,false},
  {"autumn",{{230,120,40},{200,80,30},{220,170,50},{150,80,40}},4,.3f,1,false,false,true},{"halloween",{{255,130,20},{160,80,220}},2,.15f,-1,true,false,false},
  {"party",{{255,80,90},{255,210,60},{80,200,255},{120,230,110}},4,.45f,1,false,false,true},{"flag",{{225,225,230},{230,30,50}},2,.25f,1,false,false,true},{"stars",{{235,235,240},{255,220,140}},2,.0f,0,true,false,false},
  {"rain",{{70,150,230},{50,110,190}},2,1.3f,1,false,false,false,true},{"bubbles",{{90,200,230},{60,140,220},{170,230,240}},3,.3f,-1,false,false,false},{"fire",{{255,140,20},{255,70,20},{255,210,80}},3,.6f,-1,true,false,false,true}};
static void snow(const Thm& h) {
  int n = cfg.panels * 12; static const Thm* was = nullptr; if (flN != n || was != &h) { flN = n; was = &h; for (int i = 0; i < n; i++) fl[i] = {(float)random(W), (float)random(H), h.v * (0.6f + random(90) / 100.0f)}; }
  for (int i = 0; i < flN; i++) { Flake& f = fl[i]; float p = i * 1.7f;
    if (!h.dir) { f.x += sinf(t / 900.0f + p) * .15f; f.y += cosf(t / 1100.0f + p) * .1f; } else { f.y += f.v * h.dir; f.x += sinf(f.y / 6 + p) * (h.big ? .35f : .15f); }
    if (f.y >= H) { f.y = 0; f.x = random(W); } if (f.y < 0) { f.y = H - 1; f.x = random(W); } if (f.x < 0) f.x += W; if (f.x >= W) f.x -= W;
    int x = lroundf(f.x), y = lroundf(f.y); if (x < 0 || x >= W || y < 0 || y >= H) continue; int k = (y * W + x) * 3; if (fb[k] + fb[k + 1] + fb[k + 2] >= 75) continue;   // napisy i ikony zostają, ciemne tło może być zasłonięte
   
    RGB c = mixc(BLK, h.c[i % h.n], h.tw ? .4f + .6f * fabsf(sinf(t / 400.0f + p)) : 1); if (h.heart) { px(x - 1, y, c); px(x + 1, y, c); px(x, y + 1, c); } else { px(x, y, c); if (h.big) px(x + 1, y, c); if (h.tall) px(x, y + 1, c); } }
}
static const Thm* thmNow() {   // wybrany motyw; „auto” według daty (liczone raz na minutę)
  static uint32_t at = 0, rev = 0xFFFFFFFF; static String aut; String s = previewTheme[0] && previewId.length() && millis() < previewUntil ? String(previewTheme) : String((const char*)(X()["theme"] | (cfg.xmas ? "xmas" : "none")));
  if (s == "auto") { if (rev != cfgRev || millis() - at > 60000 || !at) { at = millis(); rev = cfgRev; aut = ""; if (timeOk) { int m = now.tm_mon + 1, d = now.tm_mday; int de = (int)(easterDn(now.tm_year + 1900) - today());
        aut = (m == 11 && d == 11) || (m == 5 && (d == 2 || d == 3)) ? "flag" : m == 12 || (m == 1 && d <= 6) ? ((m == 12 && d == 31) || (m == 1 && d == 1) ? "ny" : "xmas") : m == 2 && d >= 10 && d <= 14 ? "valentine" : de >= -1 && de <= 10 ? "easter" : (m == 10 && d >= 25) || (m == 11 && d == 1) ? "halloween" : m >= 3 && m <= 5 ? "spring" : m >= 6 && m <= 8 ? "summer" : m >= 9 && m <= 11 ? "autumn" : "none"; } else at = 0; } s = aut; }
  for (auto& h : THM) if (s == h.id) return &h; return nullptr; }
static const char* SNOWY = /* ta sama lista co THS w web/index.html */ "c_word,c_word2,c_grid,c_big,c_bar,c_sec,c_ana,c_roll,c_fill,c_rule,c_day,c_ampm,c_world,d_day,d_word,d_big,d_card,d_week,d_wk,d_mprog,d_year,d_season,d_trade,w_now,w_big,w_feel,w_part,w_tmrw,w_wknd,w_fc,w_sun,h_temp,h_comf,f_fx,k_first,t_logo";   // spokojne ekrany z wolnym miejscem; gęste wykresy i listy bez motywu

// ---------- sterowanie bez telefonu (przyciski, gesty, stuknięcia) ----------
int rotLive = 0, rotPos = 0; uint32_t rotSec = 0;   // ile pozycji ma teraz pętla (bez ukrytych i pustych; pogoda, kalendarz i samoloty mogą mieć po kilka)
static uint32_t rBase = 0, rT0 = 0, rCur = 0; static int rN = 1; static bool rPaused = false, rBack = false;
uint8_t forceDim = 0; static uint32_t ovT = 0; static char ovKind = 0; static String ovName;
String scrKey() { return curKey; }
bool rotPaused() { return rPaused; }
// Wyłączenie z panelu: dane są już zapisane, obraz mówi, że można odłączyć zasilanie
void offScreen() { gClear(); if (one()) { text3C(T("MOŻNA","SAFE TO"), W / 2, 20, WHT); text3C(T("ODŁĄCZYĆ","UNPLUG"), W / 2, 30, WHT); text3C(T("ZASILANIE",""), W / 2, 40, WHT); } else { textC(T("MOŻNA ODŁĄCZYĆ","SAFE TO UNPLUG"), W / 2, 18, fitK(T("MOŻNA ODŁĄCZYĆ","SAFE TO UNPLUG"), 2, W - 4), WHT); textC(T("ZASILANIE","THE POWER"), W / 2, 40, 1, AMB); } }
void screenAction(const String& a) {
  if (a == "next" || a == "prev" || a == "first") sleepNow = false;
  if (a == "first") { rBase = rCur / max(1, rN) * rN; rT0 = millis(); rBack = false; previewUntil = 0; ovKind = 0; return; }
  if (a == "next" || a == "prev") { rBase = rCur + (a == "next" ? 1 : rN - 1); rT0 = millis(); rBack = a == "prev"; previewUntil = 0; ovKind = 0; }   // bez nakładki z nazwą ekranu
  else if (a == "bri+" || a == "bri-") { cfg.bri = constrain(cfg.bri + (a == "bri+" ? 10 : -10), 5, 100); ovT = millis(); ovKind = 'b'; saveSettings(); }
  else if (a == "dash") { previewId = "x_main"; previewUntil = millis() + 15000; }
  else if (a == "guest") { if (previewId == "u_guest" && millis() < previewUntil) previewUntil = millis(); else { previewId = "u_guest"; previewUntil = millis() + 300000; } }   // drugie naciśnięcie chowa
  else if (a == "ip") { previewId = "s_ip"; previewUntil = millis() + 15000; }
  else if (a == "pause") { if (rPaused) { rT0 = millis(); rPaused = false; } else { rBase = rCur; rPaused = true; } ovT = millis(); ovKind = 'p'; }
  else if (a == "dismiss") { nUntil = 0; nQn = 0; }
  else if (a == "off") forceDim = forceDim == 1 ? 0 : 1;
  else if (a == "night") forceDim = forceDim == 2 ? 0 : 2;
}
static void overlay() {   // nakładka na 1,5 s: jasność albo zmiana ekranu
  if (!ovT || millis() - ovT > 1500) return; int w = min(W - 8, 120), x0 = (W - w) / 2, y0 = 40; rect(x0 - 3, y0 - 4, w + 6, 22, RGB{20,20,24});
  if (ovKind == 'b') { sunI(x0 + 6, y0 + 7, 2); rect(x0 + 14, y0 + 5, w - 40, 4, DIM); rect(x0 + 14, y0 + 5, (w - 40) * cfg.bri / 100, 4, YEL); text3(String(cfg.bri) + "%", x0 + w - 22, y0 + 3, WHT); }
  else if (ovKind == 'p') textC(rPaused ? T("PAUZA","PAUSED") : T("DALEJ","PLAY"), W / 2, y0 + 4, 1, AMB);
  else { text3(String(ovKind), x0 + 2, y0 + 5, AMB); const Screen* sc = nullptr; for (int i = 0; i < SCREEN_COUNT; i++) if (currentId == SCREENS[i].id) sc = &SCREENS[i];
    if (sc) { String nm = en() ? sc->en : sc->pl; nm.toUpperCase(); textC(nm.substring(0, w / 6 - 2), W / 2 + 3, y0 + 4, 1, WHT); } }
}
volatile int otaPct = -1; bool introOn = true;
static uint32_t hsh(uint32_t n) { n = (n ^ 61) ^ (n >> 16); n = n + (n << 3); n ^= n >> 4; n *= 0x27d4eb2d; return n ^ (n >> 15); }
static String updForce;
#include "screens_updnew.inc"
static void updScreen(int p) {   // ekran podczas aktualizacji – wygląd wybrany w panelu (updStyle)
  String st = updForce.length() ? updForce : String((const char*)(X()["updStyle"] | "s_upd7")); updForce = ""; updNew(st, p, ext.updNew && ext.updVer.length() ? ext.updVer : String(FW_VERSION)); }
static void updDemo(const char* id) { updForce = id; updScreen((millis() / 90) % 101); }
static void sUpd2() { updDemo("s_upd2"); } static void sUpd3() { updDemo("s_upd3"); } static void sUpd4() { updDemo("s_upd4"); }
static void sUpd5() { updDemo("s_upd5"); } static void sUpd6() { updDemo("s_upd6"); } static void sUpd7() { updDemo("s_upd7"); } static void sUpd8() { updDemo("s_upd8"); }
// ---------- wyśrodkowanie w pionie (jak vCenter w symulatorze): S = osobno lewy panel i reszta, A = cała szerokość ----------
static const char* VC_S = ",d_season,h_hum,h_press,h_window,a_srv,o_bday,o_trip,h_voc,h_pm,h_uv,h_noise,h_dist,h_soil,h_water,h_blue,h_storm,h_leak,h_co,h_wash,w_big,h_temp,h_light,d_trade,m_game,m_pod,m_ytn,o_today,h_desk,m_goal,";
static const char* VC_A = ",s_ip,s_up,s_net,f_fx,o_next,u_wan,f_crypto,f_gold,t_nightl,t_dest,t_tb,t_bus,t_train,t_delay,t_dep,t_next,t_leave,t_tl,t_planes,t_alert,u_speed,f_conv,d_2w,c_word,c_day,c_bar,s_upd4,";
static void vShiftCol(int x0, int x1, int sh) { if (!sh) return; for (int x = x0; x < x1; x++) {
    if (sh > 0) for (int y = H - 1; y >= 0; y--) { int src = y - sh; uint8_t* d = fb + (y * W + x) * 3; if (src < 0) { d[0] = d[1] = d[2] = 0; } else { uint8_t* q = fb + (src * W + x) * 3; d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; } }
    else for (int y = 0; y < H; y++) { int src = y - sh; uint8_t* d = fb + (y * W + x) * 3; if (src >= H) { d[0] = d[1] = d[2] = 0; } else { uint8_t* q = fb + (src * W + x) * 3; d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; } } } }
static int vMeasure(int x0, int x1) { int a = H, b = -1; for (int y = 0; y < H; y++) for (int x = x0; x < x1; x++) { uint8_t* q = fb + (y * W + x) * 3; if (q[0] | q[1] | q[2]) { if (y < a) a = y; if (y > b) b = y; break; } }
  return b < 0 || b - a >= 58 ? 0 : (H - (b - a + 1)) / 2 - a; }
static void vCenter(const char* id) { if (W > 128 && id[0] != 'u' && id[0] != 's') return;   // przesunięcie liczone przy wejściu na ekran i co 5 s – bez drgania przy zmianie treści
  static String last; static int shL = 0, shR = 0; static uint32_t at = 0; String key = String(",") + id + ","; bool sMode = String(VC_S).indexOf(key) >= 0;
  if (!sMode && String(VC_A).indexOf(key) < 0) return; bool split = sMode && !one();
  static bool wide = false; if (last != id || millis() - at > 5000) { wide = false; if (split) for (int y = 0; y < H && !wide; y++) for (int x = 62; x < 66; x++) { uint8_t* q = fb + (y * W + x) * 3; if (q[0] | q[1] | q[2]) { wide = true; break; } } }   // treść przechodzi przez styk paneli – przesuwaj całość razem
  if (wide) split = false;
  if (last != id || millis() - at > 5000) { last = id; at = millis(); if (split) { shL = vMeasure(0, 64); shR = vMeasure(64, W); } else { shL = vMeasure(0, W); shR = 0; } }
  if (split) { vShiftCol(0, 64, shL); vShiftCol(64, W, shR); } else vShiftCol(0, W, shL); }
// kilka miejsc pogody na zmianę: ekran, który sam nie podpisuje miejsca, dostaje nazwę nad treścią; gdy jest pełny – planszę z nazwą na początek
static void cityTag(const char* id) {
  static String key; static uint32_t at = 0; String k = String(id) + wxi; if (k != key) { key = k; at = millis(); }
  if (id[0] != 'w' || id[1] != '_' || !cityOn() || cityOwn || eF || !strncmp(id, "w_multi", 7) || !strcmp(id, "w_alert")) return;
  int a = -1, b = -1; for (int y = 0; y < 64; y++) { const uint8_t* q = fb + y * W * 3; bool on = false; for (int i = 0; i < W * 3 && !on; i++) on = q[i]; if (on) { if (a < 0) a = y; b = y; } } if (a < 0) return; int h = b - a + 1;
  bool rs = !one() && (W == 128 || !strcmp(id, "w_tmrw")) && strcmp(id, "w_fc") && strcmp(id, "w_week"); int cx = rs ? RF() : W / 2, cw = rs ? rwF() : W - 4;   // nazwa nad kolumną z tekstem
  if (h <= 57) { int g = 5 + constrain(64 - h - 5, 2, 5), y0 = (64 - h - g) / 2; memmove(fb + (y0 + g) * W * 3, fb + a * W * 3, h * W * 3); memset(fb, 0, (y0 + g) * W * 3); int e = y0 + g + h; if (e < 64) memset(fb + e * W * 3, 0, (64 - e) * W * 3); cityFit(cw, cx, y0, AMB, false); return; }
  if (millis() - at < 2000) { gClear(); String c = cityU(); if (tw(c, 2) <= W - 4) textC(c, W / 2, 24, 2, AMB); else cityFit(W - 4, W / 2, 28, AMB, true); text3C(T("POGODA","WEATHER"), W / 2, 46, GRY); } }
static bool wifiDot = false;
// ---------- test wyświetlacza (Ustawienia → Test wyświetlacza): sam kończy się po 5 minutach ----------
char pinCode[8] = ""; uint32_t pinUntil = 0;
char testPat[10] = ""; int testBri = 40; uint32_t testUntil = 0;
bool testOn() { return testPat[0] && !introOn && (int32_t)(testUntil - millis()) > 0; }
static void testDraw() {
  static const char* A[] = {"white","red","green","blue","yellow","cyan","magenta","gray","black","grad","check","lines","panels"}; static uint32_t a0 = 0, aL = 0; String p = testPat;
  if (p == "auto") { if (millis() - aL > 1000) a0 = millis(); aL = millis(); p = A[((millis() - a0) / 4000) % 13]; }
  auto fill = [](RGB c) { rect(0, 0, W, H, c); };
  if (p == "white") fill({255,255,255}); else if (p == "red") fill({255,0,0}); else if (p == "green") fill({0,255,0}); else if (p == "blue") fill({0,0,255}); else if (p == "yellow") fill({255,255,0}); else if (p == "cyan") fill({0,255,255}); else if (p == "magenta") fill({255,0,255}); else if (p == "gray") fill({64,64,64});
  else if (p == "grad") { for (int x = 0; x < W; x++) { uint8_t v = (uint8_t)(x * 255 / (W - 1)); rect(x, 0, 1, 16, RGB{v,0,0}); rect(x, 16, 1, 16, RGB{0,v,0}); rect(x, 32, 1, 16, RGB{0,0,v}); rect(x, 48, 1, 16, RGB{v,v,v}); } }
  else if (p == "check") { int f = (t / 1000) & 1; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (((x + y) & 1) == f) px(x, y, RGB{255,255,255}); }
  else if (p == "lines") { rect((t / 40) % W, 0, 1, H, RGB{255,255,255}); rect(0, (t / 80) % H, W, 1, RGB{255,255,255}); }
  else if (p == "panels") { static const RGB C[] = {{255,0,0},{0,255,0},{0,0,255}}; for (int k = 0; k < cfg.panels; k++) { int x = k * 64; rect(x, 0, 64, 1, C[k]); rect(x, 63, 64, 1, C[k]); rect(x, 0, 1, 64, C[k]); rect(x + 63, 0, 1, 64, C[k]); text(String(k + 1), x + 20, 14, 5, C[k]); } } }
// żądanie podglądu przychodzi z zadania serwera WWW – zapisujemy je, a stosuje je pętla główna (inaczej na chwilę migał zwykły ekran z pełną jasnością)
static char pvId[24], pvBoot[12], pvTheme[12]; static volatile bool pvNew = false;
static volatile int pvSec = 30;
void previewSet(const char* id, const char* boot, const char* theme, int sec) { pvNew = false; pvSec = sec; strlcpy(pvId, id, sizeof pvId); strlcpy(pvBoot, boot, sizeof pvBoot); strlcpy(pvTheme, theme, sizeof pvTheme); pvNew = true; }
void previewTick() { if (!pvNew) return; pvNew = false; previewUntil = millis() + pvSec * 1000UL; previewId = pvId; strlcpy(previewBoot, pvBoot, 12); strlcpy(previewTheme, pvTheme, 12); }
// dane potrzebne kafelkom dashboardów: 1 odjazdy, 2 dojazd, 4 MEVO, 8 samoloty, 16 Spotify
static uint8_t dashNeed(const char* id) { static uint8_t M[12] = {0}; static uint32_t rev = 0xFFFFFFFF; static const char* K[12] = {"x_custom","x_custom2","x_custom3","x_custom4","x_main","x_wx","x_sens","x_home","x_fin","x_net","x_commute","x_plane"};
  if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); static const char* D[12] = {"clock,wx,co2,dep,trash,event","","","","","","","commute,spot","","","dep,commute,bike","plnear,spot"}; static const char* O[4] = {"dashW","dashW2","dashW3","dashW4"};
    for (int i = 0; i < 12; i++) { String v = i < 4 ? x[O[i]] | "" : x[String("dashR_") + K[i]] | ""; if (!v.length()) v = D[i]; v.replace('|', ','); v = "," + v; uint8_t m = 0; if (v.indexOf(",dep") >= 0) m |= 1; if (v.indexOf(",commute") >= 0) m |= 2; if (v.indexOf(",bike") >= 0) m |= 4; if (v.indexOf(",pl") >= 0 || v.indexOf(",metar") >= 0) m |= 8; if (v.indexOf(",spot") >= 0) m |= 16; M[i] = m; } }
  for (int i = 0; i < 12; i++) if (!strcmp(id, K[i])) return M[i]; return 0; }
// ekrany w rotacji i w podglądzie, razem z ekranami, z których danych korzystają włączone dashboardy
static String baseIds(const String& s) { if (s.indexOf('~') < 0) return s; String o; o.reserve(s.length()); bool sk = false; for (size_t i = 0; i < s.length(); i++) { if (s[i] == '~') sk = true; else if (s[i] == ',') sk = false; if (!sk) o += s[i]; } return o; }   // „w_24~2” → „w_24”
static String onListB() { String o = "," + baseIds(cfg.on) + ","; if (previewId.length() && millis() < previewUntil) o += baseIds(previewId) + ","; if (o.indexOf(",x_") < 0) return o; uint8_t m = 0; for (int a = o.indexOf(",x_"); a >= 0; a = o.indexOf(",x_", a + 1)) { int b = o.indexOf(',', a + 1); m |= dashNeed(o.substring(a + 1, b).c_str()); } if (m & 1) o += "t_dep,"; if (m & 2) o += "h_commute,"; if (m & 4) o += "t_bike,"; if (m & 8) o += "t_plcard,"; if (m & 16) o += "m_spot,"; return o; }
String onList() {   // pyta o nią kilkanaście miejsc w każdym obiegu pętli – wynik jest pamiętany ćwierć sekundy (zadania w tle liczą własną kopię)
#ifndef HOST
  extern TaskHandle_t loopTaskHandle; if (xTaskGetCurrentTaskHandle() != loopTaskHandle) return onListB();
#endif
  static String o; static uint32_t at = 0, rv = 0; if (!at || millis() - at > 250 || rv != cfgRev || pvNew) { at = millis() | 1; rv = cfgRev; o = onListB(); } return o; }
// przedziały godzin „05:00-07:00+19:00-20:00”: 0 = poza nimi, 1 = w którymś, 2 = w części po północy (koniec wcześniejszy niż początek)
int hrIn(const char* s, int m) { while (true) { int a, b, c, d; if (sscanf(s, "%d:%d-%d:%d", &a, &b, &c, &d) != 4) return 1; int f = a * 60 + b, e = c * 60 + d; if (f == e || (f < e && m >= f && m < e) || (f > e && m >= f)) return 1; if (f > e && m < e) return 2; while (*s && *s != '+' && *s != ',') s++; if (*s != '+') return 0; s++; } }
// godziny ekranu: scrT = "c_big=10:00-11:00+19:00-20:00,c_ana=22:00-06:00"
static uint8_t hidC[48], hidE[48];   // ukryte teraz ekrany: C – poza porą, E – bez danych
static void hidS(uint8_t* b, const Screen* q, bool on) { int i = q - SCREENS; if (i < 0 || i >= 384) return; if (on) b[i >> 3] |= 1 << (i & 7); else b[i >> 3] &= ~(1 << (i & 7)); }
String hiddenJson() { String s = "["; for (int i = 0; i < SCREEN_COUNT && i < 384; i++) if ((hidC[i >> 3] | hidE[i >> 3]) >> (i & 7) & 1) { if (s.length() > 1) s += ','; s += String("\"") + SCREENS[i].id + "\""; } return s + "]"; }
static bool scrHours(const char* id) {
  const char* s = X()["scrT"] | ""; if (!*s || !timeOk) return true; size_t l = strlen(id);
  while (*s) { if (!strncmp(s, id, l) && s[l] == '=') { return hrIn(s + l + 1, now.tm_hour * 60 + now.tm_min); }
    s = strchr(s, ','); if (!s) break; s++; }
  return true; }
// zegar z wybranym miastem: na czas rysowania podstawiamy godzinę tej strefy i podpisujemy miasto
static void drawScr(const Screen* s) { struct Keep { bool v = blinkOn; ~Keep() { blinkOn = v; } } kb; blinkOn = X()["scBlink"] | blinkOn;   // ekrany mają własny wyłącznik migania, powiadomienia swój
  if (strcmp(s->grp, "clk") || !strcmp(s->id, "c_world") || !strcmp(s->id, "c_zones") || !strcmp(s->id, "c_kid")) { s->fn(); return; }
  JsonVariantConst z = X()["scrP"][curKey]["z"]; if (!z.is<JsonArrayConst>() || !z.size()) { s->fn(); return; } String e = zoneFind(z[0] | ""); struct tm keep = now; Zt q = zoneNow(e, &now); if (!q.ok) { now = keep; s->fn(); return; } s->fn(); now = keep; int w = tw3(q.lab) + 3; rect(0, 0, w, 8, BLK); text3(q.lab, 2, 1, AMB); }
void screensLoop() {
  blinkOn = X()["uniBlink"] | true;
  wxi = 0;   // powiadomienia, auto itp. liczą zawsze z głównego miejsca
  t = millis(); timeOk = ts.synced && nowTm(&now); struct timeval tv; gettimeofday(&tv, nullptr); msec = tv.tv_usec / 1000;
  gClear();
  const Screen* s = nullptr;
  { static uint32_t t0 = 0, tW = 0, tOk = 0; uint32_t m = millis(); if (!t0) t0 = m;   // start: logo 3 s → łączenie (co najmniej 2 s) → połączono 4 s
    if (netState != NS_OK) tOk = 0; const char* st = nullptr;
    if (m - t0 < 3000) st = "s_boot"; else if (netState == NS_AP) st = "s_ap";
    else { if (!tW) tW = m; if (netState != NS_OK || (!tOk && m - tW < 2000)) st = "s_wait"; else { if (!tOk) tOk = m; if (m - tOk < 4000) st = "s_ok"; } }
    introOn = st && strcmp(st, "s_ap"); if (st) s = findScreen(st); }
  // utrata WiFi: po 5 s ekran „Rozłączono” na 8 s (potem co 5 min), a cały czas czerwony punkt w prawym górnym rogu
  static uint32_t lostT = 0; static bool wasL = false; bool lostN = netState == NS_OK && WiFi.status() != WL_CONNECTED; if (lostN && !wasL) lostT = millis(); static uint32_t backT = 0; if (!lostN && wasL && millis() - lostT > 5000) backT = millis(); wasL = lostN; wifiDot = lostN;
  if (!s && lostN) { uint32_t a = millis() - lostT; if (a > 5000 && (a - 5000) % 300000UL < 8000) s = findScreen("s_lost"); } else if (!s && backT && millis() - backT < 4000) s = findScreen("s_ok");
  if (otaPct >= 0) { updScreen(otaPct); currentId = "s_upd"; return; }
  if (!introOn && pinCode[0] && (int32_t)(pinUntil - millis()) > 0) { text3C(T("KOD DO PANELU","PANEL CODE"), W / 2, 10, GRY); textC(pinCode, W / 2, 24, one() ? 1 : 3, AMB); currentId = "s_code"; return; }
  if (testOn()) { testDraw(); currentId = "s_test"; return; }
  if (!s && garSimStep()) { gPark(); currentId = "g_park"; return; }
  { PfT pf(PF_NT); if (timeOk) ntAuto(); }
  rssiSample();
  if (millis() >= nUntil) while (nQn) { Ntf q = nQ[0]; ntDrop(0); if (q.cls == 'q' && millis() - q.at > 5000) continue; ntStart(q); break; }   // spóźnione szybkie przepadają
  static uint32_t ntAt = 0; if (millis() >= nUntil && ntAt) { rT0 += min((uint32_t)(millis() - ntAt), (uint32_t)(millis() - rT0)); ntAt = 0; }   // powiadomienie nie zabiera czasu pętli: przerwany ekran dokańcza swoje
  if (!s && millis() < nUntil) { if (!ntAt) ntAt = millis() | 1; gClear(); nAlert(); currentId = "n_alert"; return; }
  if (!s && previewId.startsWith("z_") && millis() < previewUntil) { standbyDraw(previewId.substring(2)); currentId = "z_sleep"; return; }   // podgląd ekranu czuwania
  if (!s && previewId.length() && millis() < previewUntil) s = findScreen(previewId);
#if defined(DEV_MODE) && !defined(HOST)
  { extern bool devDraw(); if (!s && devDraw()) { currentId = "z_dev"; return; } }
#endif
  if (!s && standbyActive()) { standbyDraw(); currentId = "z_sleep"; return; }
  bool drawn = false;
  if (!s) {
    static const Screen* (&rot)[260] = psNew<const Screen*[260]>(); static uint8_t (&rotP)[260] = psNew<uint8_t[260]>(); static uint8_t (&rotL)[260] = psNew<uint8_t[260]>(); static uint16_t (&rotO)[260] = psNew<uint16_t[260]>(); static int n = 0; auto rKey = [&](int i) { return cfg.on.substring(rotO[i], rotO[i] + rotL[i]); }; static bool skip = false; static uint32_t lAt = 0, lRev = 0; static String lOn;
    if (lAt && millis() - lAt < 250 && lRev == cfgRev && lOn == cfg.on) ; else {   // lista ekranów 4 razy na sekundę zamiast przy każdej klatce
    PfT pf(PF_LIST); lAt = millis() | 1; lRev = cfgRev; lOn = cfg.on; n = 0; skip = false;
    for (int a = 0; a <= (int)cfg.on.length() && n < 260; ) {   // kolejność = kolejność w cfg.on (ustawiana w panelu przeciąganiem)
      int b = cfg.on.indexOf(',', a); if (b < 0) b = cfg.on.length(); String id = cfg.on.substring(a, b); int a0 = a; a = b + 1;
      const Screen* q = id.length() ? findScreen(id) : nullptr; if (!q || inList(cfg.goff, q->grp)) continue;
      bool dup = false; for (int k = 0; k < n; k++) if (rot[k] == q && rKey(k) == id) dup = true; if (dup) continue; curKey = id;
      if (!scrHours(id.c_str())) { skip = true; hidS(hidC, q, true); continue; }   // godziny ustawione w „Kolejności ekranów”
      if (!strcmp(q->grp, "spot") && !spot.playing && (X()["spOnly"] | true)) { skip = true; hidS(hidC, q, true); continue; }   // Spotify tylko gdy coś gra
      if (!strcmp(q->grp, "uni") && strcmp(q->id, "u_guest") && (X()["uniDis"] | false)) { skip = true; hidS(hidC, q, true); continue; }   // integracja wyłączona
      if (!strcmp(q->id, "w_alert") && !wxAlN) { skip = true; hidS(hidC, q, true); continue; }   // tylko gdy jest ostrzeżenie
      if (!strcmp(q->id, "t_plal") && !plNear()) { skip = true; hidS(hidC, q, true); continue; }
      if (q->id[0] == 'k' && q->id[1] == '_' && calSkip(q->id)) { skip = true; hidS(hidC, q, true); continue; }   // kalendarz: gdy nie ma czego pokazać
      if (!strcmp(q->id, "u_sens") && seSkip()) { skip = true; hidS(hidC, q, true); continue; }   // czujniki tylko przy zdarzeniu
      if (!strncmp(q->id, "h_commute", 9) && comN && !comAny()) { skip = true; hidS(hidC, q, true); continue; }   // poza godzinami pomiń
      if (!strcmp(q->id, "o_fest")) { int lim = X()["cdFest"] | 0; long td = today(), dn = 1L << 30; int yy = now.tm_year + 1900; for (int y = yy; y <= yy + 1; y++) for (long z : {(long)dayNum(y, 12, 24), (long)easterDn(y), (long)dayNum(y, 12, 31)}) if (z >= td) dn = min(dn, z); if (lim && dn - td > lim) { skip = true; hidS(hidC, q, true); continue; } }   // święta: tyle dni przed
      if (!strcmp(q->id, "d_trade")) { long dn; int left = nextHandl(dn), lim = X()["tradeDays"] | 7; if (left < 0 || (lim && left > lim)) { skip = true; hidS(hidC, q, true); continue; } }
      hidS(hidC, q, false);
      uint8_t wl[MAX_LOC]; int pp = wxCyc(q->id) && strncmp(q->id, "w_multi", 7) && strcmp(q->id, "w_alert") ? wxPlaces(id.c_str(), wl) : q->id[0] == 'k' && q->id[1] == '_' ? calPages(q->id) : plMulti(q->id) && planes.ok ? plNum() : 1, mu = pp > 1 && q->id[0] == 'k' ? calMul() : 1; for (int k = 0; k < pp * mu && n < 260; k++) { rotP[n] = k / mu; rotO[n] = a0; rotL[n] = id.length(); rot[n++] = q; } } }   // kilka stron = kilka miejsc w pętli
    auto none = [&](bool wait) { gClear(); wxi = 0; kPgNow = -1; currentId = ""; int y = wait ? 17 : 12;   // sześć kropek z logo mruga po kolei, pod nimi jedno zdanie
      for (int i = 0; i < 6; i++) disc(W / 2 - 9 + (i % 3) * 9, y + (i / 3) * 9, 2, mixc(RGB{48,48,54}, AMB, powf(max(0.0f, sinf(t / 500.0f - i * 0.8f)), 2)));
      textC(wait ? T("CISZA I SPOKÓJ","ALL QUIET") : T("DODAJ EKRANY","ADD SCREENS"), W / 2, y + 19, 1, AMB); if (!wait) { String h = cfg.host + ".LOCAL"; h.toUpperCase(); text3C(h, W / 2, y + 34, GRY); } };
    if (!n) { none(skip); return; }
    static const Screen* lS = nullptr; static uint8_t lP = 0; static String lK; if (n != rN && lS && rN > 0) for (int i = 0; i < n; i++) if (rot[i] == lS && rotP[i] == lP && rKey(i) == lK) { rBase = rBase / rN * n + i; break; }   // zmiana liczby ekranów nie przerywa bieżącego
    if (!rPaused) { int g = 0; for (; g <= n; g++) { uint32_t d = scrMs(rot[rBase % n], rKey(rBase % n)); if (millis() - rT0 < d) break; rBase++; rT0 += d; } if (g > n) rT0 = millis(); } uint32_t slot = rBase;   // każdy ekran ma swój czas (wiadomości: liczba × sekundy)
    // ekran, który nie ma nic do pokazania, jest pomijany; gdy żaden nie ma – komunikat
    static uint32_t allE = 0; if (!allE || millis() - allE > 2000) { allE = 0; for (int k = 0; k < n; k++) {
      rCur = slot; rN = n; s = rot[slot % n]; lS = s; lP = rotP[slot % n]; curKey = lK = rKey(slot % n); kPgNow = lP; { uint8_t pl[MAX_LOC]; wxOwn = false; int pc = wxCyc(s->id) ? wxPlaces(curKey.c_str(), pl) : 1; wxi = wxCyc(s->id) ? pl[lP % pc] : 0; if (wxCyc(s->id)) kPgNow = -1; }   // pogoda: jedna strona na każde wybrane miejsce; pozostałe ekrany zawsze z głównego
      const Thm* th0 = thmNow(); xmasOn = th0 == &THM[0]; currentId = s->id; eF = false; cityOwn = false; drawScr(s); bool x = s->id[0] == 'x'; hidS(hidE, s, eF && !x); if (!eF || x) { drawn = true; rBack = false; break; }
      gClear(); slot = rBase = slot + (rBack ? n - 1 : 1); rT0 = millis(); } if (!drawn) allE = millis() | 1; }
    { int c = 0, cu = slot % n; for (int i = 0; i < n; i++) { int q = rot[i] - SCREENS; if (q < 0 || q >= 384 || !(hidE[q >> 3] >> (q & 7) & 1)) c++; if (i == cu) rotPos = c; } rotLive = c; static uint32_t ra = 0; if (!ra || millis() - ra > 2000) { ra = millis() | 1; uint32_t m = 0; for (int i = 0; i < n; i++) { int q = rot[i] - SCREENS; if (q < 0 || q >= 384 || !(hidE[q >> 3] >> (q & 7) & 1)) m += scrMs(rot[i], rKey(i)); } rotSec = m / 1000; } }
    if (!drawn) { none(true); return; }
  } else { curKey = s == findScreen(previewId) ? previewId : String(s->id); uint8_t pl[MAX_LOC]; wxOwn = false; wxi = 0; if (wxCyc(s->id)) { int pc = wxPlaces(curKey.c_str(), pl); wxi = pl[millis() / (max(3, (int)cfg.dur) * 1000UL) % pc]; } kPgNow = -1; }   // podgląd: miejsca tego ekranu po kolei
  const Thm* th = thmNow(); xmasOn = th == &THM[0];
  currentId = s->id; if (!drawn) { eF = false; cityOwn = false; drawScr(s); } vCenter(s->id); cityTag(s->id);
  if (th && inList(SNOWY, s->id)) snow(*th);
  if (wxCyc(s->id) && strncmp(s->id, "w_multi", 7) && strcmp(s->id, "w_alert") && !eF) wxPips();
  transition(wxCyc(s->id) ? currentId + "|" + wxi : currentId);   // zmiana miejsca dotyczy tylko ekranów pogody
  overlay(); if (wifiDot && (millis() / 700) % 2) rect(W - 3, 1, 2, 2, RGB{255,0,0});
}

