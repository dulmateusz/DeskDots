// DeskDots by mowmimejt – Adafruit Matrix Portal S3 + 1..3 panele HUB75 64x64 P2.5
#include "app.h"
void webLoop();

static void applyBrightness() {
  static int last = -1; int b = cfg.bri; struct tm t;
  if (cfg.autoBri && !isnan(sens.lux)) b = constrain((int)(5 + sens.lux / 4), 5, (int)cfg.bri);   // lux z TSL2591 albo BH1750   // ciemniej w ciemnym pokoju
  if (cfg.night && ts.synced && getLocalTime(&t, 0)) { int h = t.tm_hour; bool n = cfg.nightFrom > cfg.nightTo ? (h >= cfg.nightFrom || h < cfg.nightTo) : (h >= cfg.nightFrom && h < cfg.nightTo); if (n) b = cfg.nightBri; }
  if (sens.mot && cfg.offAfter && !sens.present) b = 0;                // nikogo przy biurku – wygaś
  if (forceDim == 1) b = 0; else if (forceDim == 2) b = cfg.nightBri;   // z przycisku / gestu
  if (b != last) { last = b; displaySetBrightness(b); }
}
void setup() {
  Serial.begin(115200);
  loadSettings(); trashLoad();
  displayBegin();
  parseLocs();
  sensorsBegin();
  netBegin();
  webBegin();
  inputBegin();
}
void loop() {
  static uint32_t lastFrame = 0;
  netLoop(); dataLoop(); sensorsLoop(); webLoop(); inputLoop(); trashLoop(); commuteLoop(); uniLoop(); sportLoop(); homeLoop(); socialLoop(); calLoop(); extrasLoop(); spotLoop(); mediaLoop();
  if (millis() - lastFrame >= 40) { lastFrame = millis(); applyBrightness(); screensLoop(); displayFlush(); }
  delay(1);
}
