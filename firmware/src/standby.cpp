// DeskDots – czuwanie (ekrany czuwania), szybkie akcje z panelu i historia czujników (doba / tydzień)
#include "app.h"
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
// to samo co sbFrame() w panelu: 15 ekranów czuwania, bardzo przygaszonych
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
  // "off" – całkiem wygaszony (jasność 0)
}

