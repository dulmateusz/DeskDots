#include "app.h"
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

int W = 192;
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
  displaySetBrightness(cfg.bri);
}

void displaySetBrightness(uint8_t pct) {
  if (dma) dma->setBrightness8(pct == 0 ? 0 : 3 + lroundf(252 * powf(constrain(pct, 1, 100) / 100.0f, 1.8f)));   // procenty według oka: 50 % wygląda na połowę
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
  bool ch = false;
  bool rot = cfg.rot180 != upsideDown; static int lastRot = -1; if (rot != lastRot) { lastRot = rot; memset(shown, 1, FB_SIZE); if (dma) dma->clearScreen(); ch = true; }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int i = (y * W + x) * 3;
    if (fb[i] == shown[i] && fb[i + 1] == shown[i + 1] && fb[i + 2] == shown[i + 2]) continue;
    shown[i] = fb[i]; shown[i + 1] = fb[i + 1]; shown[i + 2] = fb[i + 2];
    ch = true; if (!dma) continue;
    int px = x, py = y;
    if (cfg.reverse) px = (cfg.panels - 1 - x / 64) * 64 + x % 64;
    if (rot) { px = W - 1 - px; py = H - 1 - py; }
    dma->drawPixelRGB888(px, py, fb[i], fb[i + 1], fb[i + 2]);
  }
  if (ch) frameSeq++;
}
