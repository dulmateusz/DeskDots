// DeskDots – czuwanie (ekrany czuwania), szybkie akcje z panelu i historia czujników (doba / tydzień)
#include "app.h"
#include "gfx.h"

bool sleepNow = false;                 // „Uśpij teraz” z panelu (do „Obudź” albo następnego ekranu)
static struct { String mode = "on", scr = "pixel"; int from = 23, to = 6; uint32_t rev = 0xFFFFFFFF; } sb;
static void sbCfg() {
  if (sb.rev == cfgRev) return; sb.rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra);
  sb.mode = x["sleepMode"] | (cfg.offAfter ? "presence" : "on"); sb.scr = x["sleepScr"] | "pixel";
  sb.from = constrain((int)(x["sleepFrom"] | 23), 0, 23); sb.to = constrain((int)(x["sleepTo"] | 6), 0, 23);
}
bool standbyActive() {
  sbCfg(); if (sleepNow) return true;
  bool pres = (sb.mode == "presence" || sb.mode == "both") && sens.mot && millis() - sens.lastMove > (cfg.offAfter ? cfg.offAfter : 10) * 60000UL;
  bool hrs = false; struct tm t;
  if ((sb.mode == "hours" || sb.mode == "both") && ts.synced && getLocalTime(&t, 0)) { int h = t.tm_hour; hrs = sb.from > sb.to ? (h >= sb.from || h < sb.to) : (h >= sb.from && h < sb.to); }
  return pres || hrs;
}
bool standbyDark() { sbCfg(); return sb.scr == "off"; }

static inline void pa(int x, int y, RGB c, float a) { a = constrain(a, 0.0f, 1.0f); px(x, y, RGB{uint8_t(c.r * a), uint8_t(c.g * a), uint8_t(c.b * a)}); }
// to samo co sbFrame() w panelu: 8 ekranów czuwania, bardzo przygaszonych
void standbyDraw() {
  sbCfg(); gClear(); const RGB O{240,140,20}; float s = millis() / 1000.0f; int cx = W / 2; const String& k = sb.scr;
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
  // "off" – całkiem wygaszony (jasność 0)
}

// ---------- historia czujników: doba co 15 min (96), tydzień co 1 h (168) ----------
struct Hist { float v[168]; uint16_t n = 0, head = 0, cap; uint32_t step; time_t last = 0; };
static Hist HD[4], HW[4];              // 0 CO₂, 1 temperatura, 2 wilgotność, 3 światło
static double acc[2][4]; static uint16_t accN[2][4];
static float metric(int m) { switch (m) { case 0: return sens.co2 > 0 ? sens.co2 : NAN; case 1: return sens.t; case 2: return sens.h; default: return sens.lux; } }
static void push(Hist& h, float v, time_t at) { h.v[h.head] = v; h.head = (h.head + 1) % h.cap; if (h.n < h.cap) h.n++; h.last = at; }
void histLoop() {
  static bool init = false; if (!init) { init = true; for (int m = 0; m < 4; m++) { HD[m].cap = 96; HD[m].step = 900; HW[m].cap = 168; HW[m].step = 3600; } }
  static uint32_t lastS = 0; if (millis() - lastS < 30000) return; lastS = millis();
  for (int m = 0; m < 4; m++) { float v = metric(m); if (!isnan(v)) for (int b = 0; b < 2; b++) { acc[b][m] += v; accN[b][m]++; } }
  if (!ts.synced) return; time_t now = time(nullptr);
  static time_t slotD = 0, slotW = 0; time_t sd = now / 900, sw = now / 3600;
  if (!slotD) slotD = sd; if (!slotW) slotW = sw;
  if (sd != slotD) { for (int m = 0; m < 4; m++) { push(HD[m], accN[0][m] ? acc[0][m] / accN[0][m] : NAN, slotD * 900); acc[0][m] = 0; accN[0][m] = 0; } slotD = sd; }
  if (sw != slotW) { for (int m = 0; m < 4; m++) { push(HW[m], accN[1][m] ? acc[1][m] / accN[1][m] : NAN, slotW * 3600); acc[1][m] = 0; accN[1][m] = 0; } slotW = sw; }
}
String histJson(const String& metricId, int hours) {
  int m = metricId == "co2" ? 0 : metricId == "t" ? 1 : metricId == "h" ? 2 : 3; Hist& h = hours > 24 ? HW[m] : HD[m];
  time_t last = h.last ? h.last : (ts.synced ? time(nullptr) : 0); String o = "{\"step\":" + String(h.step) + ",\"t0\":" + String((long)(last - (long)(h.cap - 1) * h.step)) + ",\"v\":[";
  for (int i = 0; i < h.cap; i++) { if (i) o += ','; int back = h.cap - 1 - i; if (back >= h.n || !h.last) { o += "null"; continue; }
    float v = h.v[(h.head + h.cap - 1 - back) % h.cap]; if (isnan(v)) o += "null"; else o += String(v, m == 1 ? 1 : 0); }
  return o + "]}";
}
