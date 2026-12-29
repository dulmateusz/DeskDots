// Tryb deweloperski: próbne ekrany (style) przysłane z panelu. Trzymane tylko w PSRAM – nic nie trafia do pamięci stałej, po wyłączeniu albo restarcie znikają.
// Włącza go #define DEV_MODE w app.h; bez niego ten plik i część panelu (<dev>…</dev>) nie wchodzą do oprogramowania.
#include "app.h"
#ifdef DEV_MODE
static const int DEV_MAX = 15; static const size_t FB = 192 * 64 * 3;
static uint8_t* dF[DEV_MAX]; static int dN = 0, dDur = 5; static uint32_t dT0 = 0, dAt = 0;
static void devFree() { dN = 0; for (auto& p : dF) { free(p); p = nullptr; } }
int devRoom() { int have = 0; for (auto p : dF) if (p) have++; size_t f = heap_caps_get_free_size(MALLOC_CAP_SPIRAM); return min(DEV_MAX, have + (f > 350000 ? (int)((f - 350000) / FB) : 0)); }   // zostawia 350 KB dla pogody, samolotów i kalendarza
void devOff() { devFree(); }
void devOn(int n, int dur) { dN = 0; for (int i = 0; i < min(n, DEV_MAX) && dF[i]; i++) dN++; dDur = constrain(dur, 2, 60); dT0 = dAt = millis(); }
int devCount() { return dN; }
bool devPut(int i, const uint8_t* b, size_t len, size_t at, size_t total) { if (i < 0 || i >= DEV_MAX || total != FB || at + len > FB) return false; if (!at) dN = 0;
  if (!dF[i]) { if (i >= devRoom()) return false; dF[i] = (uint8_t*)heap_caps_malloc(FB, MALLOC_CAP_SPIRAM); } if (!dF[i]) return false; memcpy(dF[i] + at, b, len); return true; }
bool devDraw() { if (!dN) return false; if (millis() - dAt > 3600000UL) { devFree(); return false; }   // sam się wyłącza po godzinie
  const uint8_t* s = dF[(millis() - dT0) / (dDur * 1000UL) % dN]; for (int y = 0; y < H; y++) memcpy(fb + y * W * 3, s + y * 192 * 3, min(W, 192) * 3); return true; }
#endif
