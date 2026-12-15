#include "app.h"
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

int W = 192;
uint8_t fb[192 * 64 * 3];
static uint8_t shown[192 * 64 * 3];
static MatrixPanel_I2S_DMA* dma = nullptr;

void displayBegin() {
  W = 64 * cfg.panels;
  // piny Adafruit Matrix Portal S3 (zgodne z biblioteką Adafruit Protomatter)
  HUB75_I2S_CFG::i2s_pins pins = {42, 41, 40, 38, 39, 37, 45, 36, 48, 35, 21, 47, 14, 2};
  HUB75_I2S_CFG mx(64, 64, cfg.panels, pins);
  mx.clkphase = false;
  mx.i2sspeed = HUB75_I2S_CFG::HZ_10M;
  mx.min_refresh_rate = 120;
  if (cfg.fm6126) mx.driver = HUB75_I2S_CFG::FM6126A;
  dma = new MatrixPanel_I2S_DMA(mx);
  dma->begin();
  dma->clearScreen();
  memset(shown, 1, sizeof(shown));
  displaySetBrightness(cfg.bri);
}

void displaySetBrightness(uint8_t pct) {
  if (dma) dma->setBrightness8(pct == 0 ? 0 : map(constrain(pct, 1, 100), 1, 100, 3, 255));
}

// wysyła tylko zmienione piksele – brak migotania i mało pracy
bool upsideDown = false;   // z akcelerometru LIS3DH (autoobrót)
void displayFlush() {
  if (!dma) return;
  bool rot = cfg.rot180 != upsideDown; static int lastRot = -1; if (rot != lastRot) { lastRot = rot; memset(shown, 1, sizeof shown); dma->clearScreen(); }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int i = (y * W + x) * 3;
    if (fb[i] == shown[i] && fb[i + 1] == shown[i + 1] && fb[i + 2] == shown[i + 2]) continue;
    shown[i] = fb[i]; shown[i + 1] = fb[i + 1]; shown[i + 2] = fb[i + 2];
    int px = x, py = y;
    if (cfg.reverse) px = (cfg.panels - 1 - x / 64) * 64 + x % 64;
    if (rot) { px = W - 1 - px; py = H - 1 - py; }
    dma->drawPixelRGB888(px, py, fb[i], fb[i + 1], fb[i + 2]);
  }
}
