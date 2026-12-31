#pragma GCC optimize("O2")   // rysowanie i wysyłanie obrazu: szybkość ważniejsza niż rozmiar
#include "app.h"
#include <ArduinoJson.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

int W = 192;
static uint16_t lumT[256];   // wartość koloru → ile prądu bierze dioda (ta sama krzywa co w bibliotece paneli)
uint8_t* fb = nullptr;
static uint8_t* shown = nullptr;   // oba w PSRAM – pamięć wewnętrzna zostaje dla DMA paneli i WiFi
static uint8_t* bigBuf() { uint8_t* p = (uint8_t*)heap_caps_calloc(1, FB_SIZE, MALLOC_CAP_SPIRAM); return p ? p : (uint8_t*)calloc(1, FB_SIZE); }
void statusLed(uint8_t r, uint8_t g, uint8_t b) { static uint32_t last = 0xFFFFFFFF; uint32_t c = (uint32_t)r << 16 | g << 8 | b; if (c != last) { last = c;
  rgbLedWrite(RGB_BUILTIN, r, g, b);
 } }
void memLog(const char* gdzie) { Serial.printf("[pamiec] %s: wewn. %u B (najw. blok %u B), PSRAM %u B\n", gdzie, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM)); }
static MatrixPanel_I2S_DMA* dma = nullptr;

void displayBegin() {
  fb = bigBuf(); shown = bigBuf();
  W = 64 * cfg.panels;
  // piny Adafruit Matrix Portal S3 (zgodne z biblioteką Adafruit Protomatter)
  HUB75_I2S_CFG::i2s_pins pins = {42, 41, 40, 38, 39, 37, 45, 36, 48, 35, 21, 47, 14, 2};
  HUB75_I2S_CFG mx(64, 64, cfg.panels, pins);
  mx.clkphase = false;
  mx.i2sspeed = HUB75_I2S_CFG::HZ_10M;
  mx.min_refresh_rate = 120;
  if (cfg.fm6126) mx.driver = HUB75_I2S_CFG::FM6126A;
  dma = new MatrixPanel_I2S_DMA(mx);
  if (!dma->begin()) { Serial.println("[wyswietlacz] za malo pamieci na bufor paneli"); delete dma; dma = nullptr; }
  if (dma) dma->clearScreen();
  memset(shown, 1, FB_SIZE);
  for (int v = 0; v < 256; v++) { float l = v * 100 / 255.0f; lumT[v] = lroundf(4095 * (l <= 8 ? l / 903.3f : powf((l + 16) / 116, 3))); }
  displaySetBrightness(cfg.bri);
}

// ---------- największy pobór prądu ----------
// Pobór = suma świecenia pikseli × jasność × 4 A na panel w pełnej bieli. Miernik prądu poprawia ten szacunek (mK).
// Za jasny obraz ściemnia się od razu przy rysowaniu, z powrotem rozjaśnia się powoli.
volatile bool briLimited = false;
static uint32_t lit = 0;                       // suma lumT wszystkich świecących diod
static int bWant = 0, bNow = -1; static float mK = 1, estF = 0, maxA = 9;
static float ampsAt(int b) { return 4.0f * lit / (64.0f * 64 * 3 * 4095) * b / 255; }
static void limitApply() {
  static uint32_t rev = 0xFFFFFFFF, tUp = 0, tLog = 0; if (rev != cfgRev) { rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); maxA = constrain(x["maxA"] | 9.0f, 2.0f, 10.0f); }
  float full = ampsAt(255) * mK; int top = full > 0.1f ? (int)min(255.0f, maxA / full * 255) : 255, b = min(bWant, max(top, 1)); if (bWant == 0) b = 0;
  bool lim = b < bWant; if (lim && !briLimited && (!tLog || millis() - tLog > 3600000UL)) { tLog = millis(); devLog(0, "Zasilanie", "Jasność ograniczona, żeby pobór nie przekroczył " + String(maxA, 1) + " A"); }
  if (b > bNow && briLimited && bNow > 0) { if (millis() - tUp < 100) return; b = min(b, bNow + 6); }      // po ograniczeniu rozjaśniaj stopniowo
  briLimited = lim || b < bWant; if (b == bNow) return; tUp = millis(); bNow = b; if (dma) dma->setBrightness8(b);
}
void displayMeter(float a) {                   // odczyt z miernika, 5 razy na sekundę
  float e = ampsAt(max(bNow, 0)); bool calm = fabsf(e - estF) < 0.08f * max(e, 0.3f); estF = e;            // obraz się nie zmienia = pomiar i szacunek dotyczą tego samego
  if (isnan(a) || e < 0.5f) return; if (a > maxA && a / e > mK) { mK = min(a / e, 3.0f); limitApply(); return; }   // za duży pobór – ściemnij od razu
  if (e < 1.5f || !calm) return;                                                                            // przy ciemnym obrazie za dużo waży pobór samej płytki
  float k = constrain(a / e, 0.4f, 3.0f); mK += (k - mK) * (k > mK ? 0.5f : 0.05f); limitApply();
}
void displaySetBrightness(uint8_t pct) {
  bool same = false; int w = pct == 0 ? 0 : 3 + lroundf(252 * powf(constrain(pct, 1, 100) / 100.0f, 1.8f));   // procenty według oka: 50 % wygląda na połowę
  same = w == bWant; bWant = w; if (!same || bNow < 0) limitApply();
}

uint32_t frameSeq = 1;   // rośnie, gdy obraz się zmienił
size_t frameRle(uint8_t* o, size_t cap) {
  size_t n = 0; int px = W * H; if (!shown) return 0;
  for (int i = 0; i < px;) { const uint8_t* a = shown + i * 3; int k = 1; while (k < 255 && i + k < px && !memcmp(a, a + k * 3, 3)) k++;
    if (n + 4 > cap) return 0; o[n++] = k; o[n++] = a[0]; o[n++] = a[1]; o[n++] = a[2]; i += k; }
  return n;
}
// wysyła tylko zmienione piksele – brak migotania i mało pracy
bool upsideDown = false;   // z akcelerometru LIS3DH (autoobrót)
void displayFlush() {
  bool ch = false; uint32_t sum = 0;
  bool rot = cfg.rot180 != upsideDown; static int lastRot = -1; if (rot != lastRot) { lastRot = rot; memset(shown, 1, FB_SIZE); if (dma) dma->clearScreen(); ch = true; }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int i = (y * W + x) * 3; sum += lumT[fb[i]] + lumT[fb[i + 1]] + lumT[fb[i + 2]];
    if (fb[i] == shown[i] && fb[i + 1] == shown[i + 1] && fb[i + 2] == shown[i + 2]) continue;
    shown[i] = fb[i]; shown[i + 1] = fb[i + 1]; shown[i + 2] = fb[i + 2];
    ch = true; if (!dma) continue;
    int px = x, py = y;
    if (cfg.reverse) px = (cfg.panels - 1 - x / 64) * 64 + x % 64;
    if (rot) { px = W - 1 - px; py = H - 1 - py; }
    dma->drawPixelRGB888(px, py, fb[i], fb[i + 1], fb[i + 2]);
  }
  lit = sum; limitApply();
  if (ch) frameSeq++;
}
