// DeskDots – czuwanie (ekrany czuwania), szybkie akcje z panelu i historia czujników (doba / tydzień)
#include "app.h"
#include "gfx.h"

bool sleepNow = false;                 // „Uśpij teraz” z panelu (do „Obudź” albo następnego ekranu)
static struct { String mode = "on", scr = "pixel"; int from = 1380, to = 360; uint32_t rev = 0xFFFFFFFF; } sb;
static int hmin(JsonVariantConst v, int d) {   // „23:30” albo dawna pełna godzina (23) → minuty od północy
  if (v.is<int>()) return constrain(v.as<int>(), 0, 23) * 60; const char* s = v | ""; if (!isdigit((uint8_t)*s)) return d; const char* c = strchr(s, ':'); return constrain(atoi(s), 0, 23) * 60 + (c ? constrain(atoi(c + 1), 0, 59) : 0); }
static void sbCfg() {
  if (sb.rev == cfgRev) return; sb.rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra);
  sb.mode = x["sleepMode"] | (cfg.offAfter ? "presence" : "on"); sb.scr = x["sleepScr"] | "pixel";
  sb.from = hmin(x["sleepFrom"], 1380); sb.to = hmin(x["sleepTo"], 360);
}
bool standbyActive() {
  sbCfg(); if (sleepNow) return true;
  bool pres = (sb.mode == "presence" || sb.mode == "both") && sens.mot && millis() - sens.lastMove > (cfg.offAfter ? cfg.offAfter : 10) * 60000UL;
  bool hrs = false; struct tm t;
  if ((sb.mode == "hours" || sb.mode == "both") && ts.synced && getLocalTime(&t, 0)) { int h = t.tm_hour * 60 + t.tm_min; hrs = sb.from > sb.to ? (h >= sb.from || h < sb.to) : (h >= sb.from && h < sb.to); }
  return pres || hrs;
}
bool standbyDark() { sbCfg(); return sb.scr == "off"; }

static inline void pa(int x, int y, RGB c, float a) { a = constrain(a, 0.0f, 1.0f); px(x, y, RGB{uint8_t(c.r * a), uint8_t(c.g * a), uint8_t(c.b * a)}); }
// to samo co sbFrame() w panelu: 10 ekranów czuwania, bardzo przygaszonych
void standbyDraw(const String& force) {
  sbCfg(); gClear(); const RGB O{240,140,20}; float s = millis() / 1000.0f; int cx = W / 2; const String& k = force.length() ? force : sb.scr;
  if (k == "pixel") { float a = powf((sinf(s * PI * 0.8f) + 1) / 2, 1.6f); int X = W - 6, Y = 58;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { float e = constrain(1.6f + 0.5f - sqrtf(x * x + y * y), 0.0f, 1.0f); if (e > 0) pa(X + x, Y + y, O, (0.12f + 0.88f * a) * e); } }
  else if (k == "breath") { float a = (sinf(s * 1.6f) + 1) / 2; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) pa(cx + dx, 32 + dy, O, (dx || dy ? 0.35f : 1) * (0.12f + 0.88f * a)); }
  else if (k == "walk") { float p = fmodf(s * 8, W * 2); int X = p < W ? (int)p : 2 * W - 1 - (int)p, Y = 32 + (int)lroundf(12 * sinf(s * 0.6f));
    pa(X, Y, O, 1); for (int i = 1; i < 4; i++) pa(X - (p < W ? i : -i), Y, O, 0.35f / i); }
  else if (k == "clock") { struct tm t; if (ts.synced && getLocalTime(&t, 0)) { char b[6]; snprintf(b, 6, "%02d:%02d", t.tm_hour, t.tm_min); textC(b, cx, 27, 1, RGB{60,60,64}); } }
  else if (k == "logo") { const RGB C[2] = {RGB{240,170,0}, RGB{130,130,136}}; for (int i = 0; i < 6; i++) { float a = (sinf(s * 1.4f - i * 0.6f) + 1) / 2; int ox = cx - 6 + (i % 3) * 5, oy = 29 + (i / 3) * 5; RGB c = C[(i % 3 + i / 3) % 2];
      for (int q = 0; q < 4; q++) pa(ox + (q & 1), oy + (q >> 1), c, 0.2f + 0.8f * a); } }
  else if (k == "stars") { for (int i = 0; i < 14; i++) { float h = sinf(i * 91.7f) * 43758.5f; int X = (int)fabsf(fmodf(h * 13, W)), Y = (int)fabsf(fmodf(h * 7, 64)); float a = max(0.0f, sinf(s * (0.6f + (i % 5) * 0.17f) + i * 1.3f));
      pa(X, Y, i % 4 ? RGB{200,200,210} : RGB{240,150,40}, 0.85f * a * a); } }
  else if (k == "minute") { struct timeval tv; gettimeofday(&tv, nullptr); float f = ((tv.tv_sec % 60) + tv.tv_usec / 1e6f) / 60; int n = lroundf(f * (W - 24)); for (int x = 0; x < n; x++) pa(12 + x, 58, O, 0.35f); pa(12 + n, 58, O, 1); }
  else if (k == "moon") {   // prawdziwa faza księżyca; co minutę przesuwa się odrobinę
    time_t n = time(nullptr); double a = fmod((n - 947182440.0) / 86400.0, 29.530588853); if (a < 0) a += 29.530588853; float p = a / 29.530588853, m = (n / 60) % 1440; int R = 9, X = cx + (int)lroundf(sinf(m * .13f) * (W / 2 - 16)), Y = 32 + (int)lroundf(cosf(m * .21f) * 16);
    for (int y = -R; y <= R; y++) { float w = sqrtf(R * R + R * .6f - y * y); for (int x = -(int)w; x <= (int)w; x++) { float tx = w * cosf(2 * PI * p); bool lit = p < .5f ? x >= tx : x <= -tx; pa(X + x, Y + y, RGB{235,225,190}, lit ? .5f : .07f); } } }
  else if (k == "candle") {   // świeczka z migoczącym płomieniem
    float f = .72f + .18f * sinf(s * 7.3f) + .1f * sinf(s * 17.1f), sw = sinf(s * 2.3f) * .8f; for (int y = 0; y < 9; y++) for (int x = -2; x <= 2; x++) pa(cx + x, 37 + y, RGB{190,120,70}, .32f * (1 - y / 14.0f)); pa(cx, 36, RGB{90,60,40}, .5f);
    for (int y = 0; y < 9; y++) { float w = y < 3 ? .6f + y * .5f : 2.1f - (y - 3) * .3f, o = sw * y / 8.0f; for (int x = -3; x <= 3; x++) { float d = fabsf(x - o); if (d <= w) pa(cx + x, 35 - y, d < w * .5f && y < 5 ? RGB{255,215,120} : O, f * (1 - y / 11.0f)); } } }
  // "off" – całkiem wygaszony (jasność 0)
}

