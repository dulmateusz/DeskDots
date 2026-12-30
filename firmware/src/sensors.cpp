// Czujniki: wykrywane same na złączu STEMMA QT (I2C) + czujnik ruchu na pinie
//  SHT40 (0x44) temperatura/wilgotność · BH1750 (0x23) światło · SCD40/41 (0x62) CO2+temp+wilg.
//  PIR albo LD2410C: wyjście OUT na pinie A0 albo UART (TX/RX, 256000 bodów) z odległością
#include "app.h"
#include <Wire.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_TSL2591.h>
#include <Adafruit_BME680.h>
#include <Adafruit_INA260.h>
Sensors sens;
static Adafruit_TSL2591 tsl(2591);
static Adafruit_BME680 bme(&Wire);
static Adafruit_INA260 ina;
static bool ping(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
// Miernik prądu pod adresem 0x40: INA260 (biblioteka) albo INA228 / INA237 / INA238 na płytce z rezystorem 15 mΩ (rejestry wprost)
static uint8_t inaKind = 0;   // 1 = INA260, 2 = INA228 (20 bitów), 3 = INA237 / INA238 (16 bitów)
static bool inaReg(uint8_t reg, uint8_t n, uint32_t& v) { Wire.beginTransmission(0x40); Wire.write(reg); if (Wire.endTransmission()) return false; if (Wire.requestFrom((uint8_t)0x40, n) != n) return false; v = 0; while (n--) v = v << 8 | (uint8_t)Wire.read(); return true; }
static bool inaSet(uint8_t reg, uint16_t v) { Wire.beginTransmission(0x40); Wire.write(reg); Wire.write(v >> 8); Wire.write(v & 0xFF); return Wire.endTransmission() == 0; }
static bool inaBegin() {
  if (!cfg.i2cOn || !ping(0x40)) return false; uint32_t mf = 0, id = 0;
  if (inaReg(0x3E, 2, mf) && mf == 0x5449 && inaReg(0x3F, 2, id) && (id >> 4 == 0x228 || id >> 4 == 0x237 || id >> 4 == 0x238)) {
    inaKind = id >> 4 == 0x228 ? 2 : 3; inaSet(0x00, 0x8000); delay(2); inaSet(0x01, 0xFB6A);   // reset (zakres ±163 mV), pomiar ciągły, średnia z 16 = ok. 50 ms
    sens.inaChip = inaKind == 2 ? "INA228" : "INA237/238"; return sens.ina = true; }
  if (ina.begin(0x40, &Wire)) { inaKind = 1; ina.setAveragingCount(INA260_COUNT_16); sens.inaChip = "INA260"; return sens.ina = true; }
  return false;
}
static bool inaRead(float& a, float& v) {   // ampery i wolty
  if (inaKind == 1) { a = ina.readCurrent() / 1000.0f; v = ina.readBusVoltage() / 1000.0f; return true; }
  uint32_t s, b; if (inaKind == 2) { if (!inaReg(0x04, 3, s) || !inaReg(0x05, 3, b)) return false; a = ((int32_t)(s << 8) >> 12) * 312.5e-9f / 0.015f; v = (b >> 4) * 195.3125e-6f; }
  else { if (!inaReg(0x04, 2, s) || !inaReg(0x05, 2, b)) return false; a = (int16_t)s * 5e-6f / 0.015f; v = b * 3.125e-3f; }
  a = fabsf(a); return true;   // przewody Vin+ i Vin− zamienione miejscami nie psują pomiaru
}
static float inaLow() { JsonDocument x; deserializeJson(x, cfg.extra); return x["vLow"] | 4.75f; }
static void tslSetup();
static float gasBase = 0;   // najwyższy opór gazu z ostatnich godzin = „czyste powietrze” (przybliżenie bez biblioteki Bosch BSEC)
static bool cmd16(uint8_t a, uint16_t c) { Wire.beginTransmission(a); Wire.write(c >> 8); Wire.write(c & 0xFF); return Wire.endTransmission() == 0; }

void sensorsBegin() {
  { bool l = sens.lis, a = sens.apds; sens = Sensors(); sens.lis = l; sens.apds = a; }   // LIS3DH i APDS9960 uruchamia inputBegin() – ponowne szukanie ich nie wyłącza
  if (cfg.i2cOn) {
    Wire.begin(16, 17); Wire.setClock(100000);
    sens.sht = ping(0x44); sens.bh = ping(0x23); sens.scd = ping(0x62);
    if (sens.bh) { Wire.beginTransmission(0x23); Wire.write(0x10); Wire.endTransmission(); }   // pomiar ciągły 1 lx
    if (sens.scd) cmd16(0x62, 0x21B1);                                                           // pomiar okresowy co 5 s
    if (ping(0x29) && tsl.begin(&Wire)) { sens.tsl = true; tslSetup(); }                       // TSL2591 – światło
    if ((ping(0x77) && bme.begin(0x77, true)) || (ping(0x76) && bme.begin(0x76, true))) { sens.bme = true;   // BME688 – warunki
      bme.setTemperatureOversampling(BME680_OS_8X); bme.setHumidityOversampling(BME680_OS_2X); bme.setPressureOversampling(BME680_OS_4X); bme.setIIRFilterSize(BME680_FILTER_SIZE_3); }
  }
  inaBegin();   // miernik prądu – moc, napięcie, prąd
  sens.mot = cfg.motion != "none";
  if (cfg.motion == "ld2410u") { Serial1.begin(256000, SERIAL_8N1, RX, TX); delay(100); ldApplyConfig(); }   // LD2410C TX → RX płytki, RX → TX płytki
  else if (sens.mot) pinMode(cfg.motionPin, INPUT_PULLDOWN);
  sens.lastMove = millis(); sens.present = true;
}
const char* sensorGone() { if (!cfg.i2cOn) return nullptr; if (sens.sht && !ping(0x44)) return "SHT45"; if (sens.scd && !ping(0x62)) return "SCD41"; if (sens.tsl && !ping(0x29)) return "TSL2591"; if (sens.bh && !ping(0x23)) return "BH1750"; if (sens.bme && !ping(0x77) && !ping(0x76)) return "BME688"; if (sens.ina && !ping(0x40)) return sens.inaChip; return nullptr; }   // czujnik wykryty przy starcie, który przestał odpowiadać
// TSL2591 mierzy bez przerwy, a tu tylko odczytujemy gotowy wynik – biblioteka czekałaby ok. 0,25 s przy każdym pomiarze i zacinała obraz
static struct { bool autoGain = true, use = true; int ms = 200, mul = 100; uint32_t rev = 0xFFFFFFFF, skip = 0; } tc;
static void tslSetup() {
  JsonDocument x; deserializeJson(x, cfg.extra); const char* gn = x["tslGain"] | "auto"; int ms = x["tslTime"] | 200;
  tsl.setGain(!strcmp(gn, "low") ? TSL2591_GAIN_LOW : !strcmp(gn, "high") ? TSL2591_GAIN_HIGH : !strcmp(gn, "max") ? TSL2591_GAIN_MAX : TSL2591_GAIN_MED);
  tsl.setTiming(ms <= 100 ? TSL2591_INTEGRATIONTIME_100MS : ms <= 200 ? TSL2591_INTEGRATIONTIME_200MS : ms <= 300 ? TSL2591_INTEGRATIONTIME_300MS : ms <= 400 ? TSL2591_INTEGRATIONTIME_400MS : ms <= 500 ? TSL2591_INTEGRATIONTIME_500MS : TSL2591_INTEGRATIONTIME_600MS);
  tc.autoGain = !strcmp(gn, "auto"); tc.use = x["tslAuto"] | true; tc.ms = constrain(ms, 100, 600); tc.mul = x["tslMul"] | 100; tc.rev = cfgRev;
  tsl.enable(); tc.skip = millis() + tc.ms * 5 / 2;
}
static bool tslReg(uint8_t reg, uint16_t& v) { Wire.beginTransmission(0x29); Wire.write(0xA0 | reg); if (Wire.endTransmission()) return false; if (Wire.requestFrom(0x29, 2) != 2) return false; v = Wire.read(); v |= Wire.read() << 8; return true; }
static void readTsl() {
  if (tc.rev != cfgRev) { tslSetup(); return; }                                                          // zmienione ustawienia
  if ((int32_t)(millis() - tc.skip) < 0) return;                                                          // po zmianie wzmocnienia poczekaj na pełny pomiar
  static uint32_t okAt = 0; uint16_t full, ir; if (!tslReg(0x14, full) || !tslReg(0x16, ir)) { if (okAt && millis() - okAt > 10000 && !sens.bh) { sens.lux = NAN; okAt = 0; } return; } okAt = millis();   // odłączony czujnik: jasność wraca do ręcznej sens.ir = ir; sens.full = full;
  const uint16_t top = tc.ms <= 100 ? 33000 : 60000; bool chg = false;
  if (tc.autoGain) { tsl2591Gain_t g = tsl.getGain(), n = g;                                              // auto: dobierz wzmocnienie do jasności
    if (full > top) n = g == TSL2591_GAIN_MAX ? TSL2591_GAIN_HIGH : g == TSL2591_GAIN_HIGH ? TSL2591_GAIN_MED : TSL2591_GAIN_LOW;
    else if (full < 200) n = g == TSL2591_GAIN_LOW ? TSL2591_GAIN_MED : g == TSL2591_GAIN_MED ? TSL2591_GAIN_HIGH : TSL2591_GAIN_MAX;
    chg = n != g; if (chg) { tsl.setGain(n); tsl.enable(); tc.skip = millis() + tc.ms * 5 / 2; } }
  if (chg && full > top) return;                                                                           // prześwietlony pomiar pomiń
  float lux = full ? tsl.calculateLux(full, ir) : 0;                                                      // 0 = zupełnie ciemno
  if (lux >= 0 && (tc.use || !sens.bh)) sens.lux = lux * tc.mul / 100.0f;
}
static void readBme() {
  static uint32_t started = 0; JsonDocument x; deserializeJson(x, cfg.extra); bool gasOn = x["bmeGas"] | true;
  if (!started) { bme.setGasHeater(gasOn ? 320 : 0, gasOn ? 150 : 0); started = bme.beginReading() ? millis() : 0; return; }
  if (millis() - started < 200) return; started = 0; if (!bme.endReading()) return;
  float tOff = (int)(x["bmeOff"] | -15) / 10.0f; sens.press = bme.pressure / 100.0f; sens.bmeT = bme.temperature + tOff; sens.bmeH = bme.humidity;
  if (gasOn && bme.gas_resistance > 0) { float g = bme.gas_resistance / 1000.0f; sens.gas = g;
    gasBase = max(gasBase * 0.9995f, g);                                                       // powoli zapominaj stary maks
    float hs = 100 - min(100.0f, fabsf(bme.humidity - 40) * 2.5f), gs = min(100.0f, 100 * g / max(1.0f, gasBase));
    sens.iaq = constrain((int)lroundf((100 - (0.25f * hs + 0.75f * gs)) * 5), 0, 500); }          // 0 = świetnie … 500 = bardzo źle
}
static float hOffV = 0; static void readSht() {
  Wire.beginTransmission(0x44); Wire.write(0xFD); if (Wire.endTransmission()) return; delay(10);
  if (Wire.requestFrom(0x44, 6) != 6) return; uint8_t b[6]; for (auto& x : b) x = Wire.read();
  sens.shtT = -45 + 175.0f * ((b[0] << 8) | b[1]) / 65535.0f + cfg.tOff; sens.shtH = constrain(-6 + 125.0f * ((b[3] << 8) | b[4]) / 65535.0f + hOffV, 0.0f, 100.0f);
}
static void readBh() { if (Wire.requestFrom(0x23, 2) != 2) return; uint16_t v = (Wire.read() << 8) | Wire.read(); sens.lux = v / 1.2f; }
// SCD4x: samokalibracja i wysokość n.p.m. – czujnik przyjmuje je tylko po zatrzymaniu pomiaru (0,5 s), więc krok po kroku, bez czekania
static bool scdSet(uint16_t c, uint16_t v) { uint8_t b[2] = {(uint8_t)(v >> 8), (uint8_t)v}, k = 0xFF; for (uint8_t x : b) { k ^= x; for (int i = 0; i < 8; i++) k = k & 0x80 ? (k << 1) ^ 0x31 : k << 1; } Wire.beginTransmission(0x62); Wire.write(c >> 8); Wire.write(c & 0xFF); Wire.write(b[0]); Wire.write(b[1]); Wire.write(k); return Wire.endTransmission() == 0; }
static bool scdCfg() { static uint32_t rev = 0xFFFFFFFF, stopAt = 0; static int cur = -1, want = 0; if (stopAt) { if (millis() - stopAt < 600) return true; stopAt = 0; if (scdSet(0x2416, want >> 16) && (delay(2), scdSet(0x2427, want & 0xFFFF))) cur = want; delay(2); cmd16(0x62, 0x21B1); return true; }
  if (rev == cfgRev) return false; rev = cfgRev; JsonDocument x; deserializeJson(x, cfg.extra); want = ((x["co2Asc"] | true) ? 1 : 0) << 16 | constrain((int)(x["alt"] | 20), 0, 3000); if (want == cur) return false; if (cmd16(0x62, 0x3F86)) stopAt = millis() | 1; return true; }
static void readScd() {
  if (!cmd16(0x62, 0xE4B8)) return; delay(1); if (Wire.requestFrom(0x62, 3) != 3) return;      // czy są nowe dane
  uint16_t rdy = (Wire.read() << 8) | Wire.read(); Wire.read(); if (!(rdy & 0x07FF)) return;
  if (!cmd16(0x62, 0xEC05)) return; delay(1); if (Wire.requestFrom(0x62, 9) != 9) return;
  uint16_t w[3]; for (int i = 0; i < 3; i++) { w[i] = (Wire.read() << 8) | Wire.read(); Wire.read(); }
  sens.co2 = w[0]; sens.scdT = -45 + 175.0f * w[1] / 65535.0f + cfg.tOff; sens.scdH = 100.0f * w[2] / 65535.0f;
}
// główna temperatura i wilgotność: wybrany czujnik, a gdy go nie ma – najdokładniejszy z podłączonych (SHT → SCD → BME)
static void pickRoom() { static JsonDocument x; static uint32_t rev = 0xFFFFFFFF; if (rev != cfgRev) { rev = cfgRev; x.clear(); deserializeJson(x, cfg.extra); hOffV = x["hOff"] | 0.0f; }
  auto pick = [](const char* src, const float* V, float& out) { if (!strcmp(src, "avg")) { float a = 0; int n = 0; for (int i = 0; i < 3; i++) if (!isnan(V[i])) { a += V[i]; n++; } if (n) out = a / n; return; } int k = !strcmp(src, "scd") ? 1 : !strcmp(src, "bme") ? 2 : 0; if (isnan(V[k])) for (k = 0; k < 3 && isnan(V[k]); k++) {} if (k < 3) out = V[k]; };
  const float T3[3] = {sens.shtT, sens.scdT, sens.bmeT}, H3[3] = {sens.shtH, sens.scdH, sens.bmeH}; pick(x["tSrc"] | "sht", T3, sens.t); pick(x["hSrc"] | "sht", H3, sens.h); }
// ---- LD2410C: polecenia konfiguracyjne (ramka FD FC FB FA | długość | polecenie | dane | 04 03 02 01) ----
static void ldCmd(uint16_t cmd, const uint8_t* d = nullptr, uint8_t n = 0) {
  uint8_t h[] = {0xFD, 0xFC, 0xFB, 0xFA, (uint8_t)(n + 2), 0, (uint8_t)(cmd & 0xFF), (uint8_t)(cmd >> 8)}; Serial1.write(h, 8);
  if (n) Serial1.write(d, n); const uint8_t t[] = {0x04, 0x03, 0x02, 0x01}; Serial1.write(t, 4); Serial1.flush(); delay(60);
  int k = 0; const uint8_t A[] = {0xFD, 0xFC, 0xFB, 0xFA}; while (Serial1.available()) { uint8_t c = Serial1.read(); k = c == A[k] ? k + 1 : c == 0xFD; if (k == 4) { sens.ldAck = true; k = 0; } }   // potwierdzenie = radar słyszy płytkę
}
static void ldCfgOn() { const uint8_t v[] = {0x01, 0x00}; ldCmd(0x00FF, v, 2); }
static void ldCfgOff() { ldCmd(0x00FE); }
static void put32(uint8_t* p, uint16_t key, uint32_t v) { p[0] = key; p[1] = key >> 8; p[2] = v; p[3] = v >> 8; p[4] = v >> 16; p[5] = v >> 24; }
static void ldGateSens(uint16_t gate, uint8_t move, uint8_t still) { uint8_t d[18]; put32(d, 0, gate); put32(d + 6, 1, move); put32(d + 12, 2, still); ldCmd(0x0064, d, 18); }
static float ex(const char* k, float def) { JsonDocument x; if (deserializeJson(x, cfg.extra)) return def; return x[k] | def; }
volatile bool ldPend = false; static String ldSig; static volatile uint32_t ldLook = 0; static bool ldEng = false; uint8_t ldGM[9], ldGS[9]; void ldWatch() { ldLook = millis() | 1; }
int offSecs() { int s = (int)ex("offSec", 0); return s > 0 ? constrain(s, 5, 14400) : cfg.offAfter ? cfg.offAfter * 60 : 600; }   // po ilu sekundach bez nikogo zaczyna się czuwanie
int ldHoldS() { return constrain((int)ex("ldHold", 30), 1, max(1, offSecs())); }   // radar nie może czekać dłużej, niż wynosi czas do czuwania
void ldApplyConfig() {
  if (cfg.motion != "ld2410u") return;
  int gates = constrain((int)roundf(ex("ldGate", 3) / 0.75f), 2, 8), hold = ldHoldS();
  uint8_t mv = 100 - constrain((int)ex("ldMove", 50), 0, 100), st = 100 - constrain((int)ex("ldStill", 40), 0, 100);   // czułość % → próg energii
  ldCfgOn();
  uint8_t d[18]; put32(d, 0, gates); put32(d + 6, 1, gates); put32(d + 12, 2, hold); ldCmd(0x0060, d, 18);         // zasięg i czas „pusto”
  if (!ex("ldCalOk", 0)) ldGateSens(0xFFFF, mv, st);                                                                  // bez kalibracji: jedna czułość dla wszystkich bramek
  static int lastBt = -1; int btOn = ex("ldBt", 0) ? 1 : 0;
  const uint8_t bt[] = {(uint8_t)btOn, 0}; ldCmd(0x00A4, bt, 2);                                                      // Bluetooth radaru
  if (lastBt >= 0 && lastBt != btOn) { ldCmd(0x00A3); lastBt = btOn; delay(1500); return; }                          // zmiana Bluetooth działa po restarcie radaru
  lastBt = btOn;
  ldCfgOff();
}
// kalibracja: przez 10 s tryb inżynierski, zapamiętaj najwyższą energię w każdej bramce pustego pokoju,
// potem ustaw progi = szum + 10 (maks. 100), żeby radar nie widział w pustym pokoju „kogoś”
void ldCalibrate() {
  if (cfg.motion != "ld2410u") return;
  memset(sens.ldMaxM, 0, 9); memset(sens.ldMaxS, 0, 9); sens.ldCal = 0; sens.ldCalStart = millis();
  ldCfgOn(); ldCmd(0x0062); ldCfgOff();   // tryb inżynierski: energie wszystkich bramek
}
static void ldCalFinish() {
  ldCfgOn(); ldCmd(0x0063);               // koniec trybu inżynierskiego
  for (int g = 0; g < 9; g++) ldGateSens(g, min(100, sens.ldMaxM[g] + 10), min(100, sens.ldMaxS[g] + 10));
  ldCfgOff(); ldEng = false; sens.ldCal = 100;
  JsonDocument x; deserializeJson(x, cfg.extra); x["ldCalOk"] = 1; cfg.extra = ""; serializeJson(x, cfg.extra); saveSettings();
}
// LD2410C: ramka danych F4 F3 F2 F1 | długość(2) | typ 0x02 | 0xAA | stan | ruch cm(2) | energia ruchu | bezruch cm(2) | energia bezruchu | odległość(2) | 0x55 0x00 | F8 F7 F6 F5
static void readLd() {
  static uint8_t b[64]; static int n = 0;
  while (Serial1.available()) {
    uint8_t c = Serial1.read();
    if (n < 4) { const uint8_t H[4] = {0xF4, 0xF3, 0xF2, 0xF1}; if (c == H[n]) b[n++] = c; else n = (c == 0xF4); if (n == 1) b[0] = c; continue; }
    b[n++] = c; if (n >= (int)sizeof(b)) { n = 0; continue; }
    if (n >= 6) { int len = b[4] | (b[5] << 8); if (len > 40) { n = 0; continue; }
      if (n == 6 + len + 4) {
        if (b[n - 4] == 0xF8 && b[n - 1] == 0xF5 && b[7] == 0xAA) {
          sens.ldState = b[8]; sens.ldMove = b[11]; sens.ldStill = b[14]; sens.ldDist = b[15] | (b[16] << 8); sens.ldAt = millis(); if (!sens.ldOk) { sens.ldOk = true; devLog(0, "Czujniki", "Czujnik obecności LD2410C wysyła dane"); }
          if (b[6] == 0x01 && len >= 31) for (int g = 0; g < 9; g++) { ldGM[g] = b[19 + g]; ldGS[g] = b[28 + g]; }
          if (b[6] == 0x01 && sens.ldCal >= 0 && sens.ldCal < 100) for (int g = 0; g < 9; g++) {   // ramka inżynierska: 9 bramek ruchu i 9 bezruchu
            sens.ldMaxM[g] = max(sens.ldMaxM[g], b[19 + g]); sens.ldMaxS[g] = max(sens.ldMaxS[g], b[28 + g]); }
          if (sens.ldState) { sens.lastMove = millis(); sens.present = true; }
        }
        n = 0; } }
  }
}
void sensorsLoop() {
  static uint32_t tI2c = 0; uint32_t m = millis();
  if (cfg.motion == "ld2410u") { readLd(); static uint32_t tA = 0; static uint8_t tries = 0;
    if (ldPend && sens.ldCal != 0 && !(sens.ldCal > 0 && sens.ldCal < 100)) { ldPend = false; String g = String(ex("ldGate", 3)) + "/" + ldHoldS() + "/" + ex("ldMove", 50) + "/" + ex("ldStill", 40) + "/" + ex("ldBt", 0) + "/" + ex("ldCalOk", 0); if (g != ldSig) { ldSig = g; ldApplyConfig(); ldEng = false; } }   // tylko gdy coś się zmieniło
    { bool cal = sens.ldCal >= 0 && sens.ldCal < 100, want = ldLook && millis() - ldLook < 4000; if (sens.ldOk && !cal && want != ldEng) { ldEng = want; if (!want) ldLook = 0; ldCfgOn(); ldCmd(want ? 0x0062 : 0x0063); ldCfgOff(); } }   // energie stref tylko wtedy, gdy ktoś patrzy na podgląd w panelu
    if (sens.ldOk && !sens.ldAck && tries < 3 && m - tA > 5000) { tA = m; tries++; ldApplyConfig(); if (sens.ldAck) devLog(0, "Czujniki", "Czujnik obecności przyjął ustawienia"); else if (tries == 3) devLog(1, "Czujniki", "Czujnik obecności nie odbiera ustawień – sprawdź przewód TX płytki do RX czujnika"); }   // radar bywa gotowy później niż płytka
    if (sens.ldOk && millis() - sens.ldAt > 10000) { sens.ldOk = false; sens.ldAck = false; ldEng = false; tries = 0; sens.ldState = 0; devLog(1, "Czujniki", "Czujnik obecności przestał wysyłać dane"); }
    if (sens.ldCal >= 0 && sens.ldCal < 100) { uint32_t e = m - sens.ldCalStart; if (e >= 10000) ldCalFinish(); else sens.ldCal = e / 100; } }
  else if (sens.mot && digitalRead(cfg.motionPin)) { sens.lastMove = m; sens.present = true; }
  if (sens.mot && sens.present && millis() - sens.lastMove > (cfg.motion == "ld2410u" ? 3000UL : 60000UL)) sens.present = false;   // radar sam odczekuje „czas do pusto”, PIR potrzebuje podtrzymania
  if (sens.scd && scdCfg()) return;
  if (m - tI2c > 5000) { tI2c = m; if (sens.sht) readSht(); if (sens.bh && !(sens.tsl && tc.use)) readBh(); if (sens.scd) readScd(); pickRoom(); }
  if (sens.tsl) { static uint32_t tL = 0; if (m - tL >= 200) { tL = m; readTsl(); } }
  if (sens.bme) readBme();
  { static uint32_t tTry = 0; if (cfg.i2cOn && !sens.ina && m - tTry > 30000) { tTry = m; inaBegin(); } }   // miernik podłączony później – wykryj bez restartu
  if (sens.ina) { static uint32_t tF = 0; static int bad = 0;                                             // 5 razy na sekundę: pilnowanie największego poboru
    if (m - tF >= 200) { tF = m; float a, v; if (inaRead(a, v)) { bad = 0; sens.cur = a; sens.noVbus = inaKind > 1 && v < 1; sens.vbus = sens.noVbus ? NAN : v; sens.pw = a * (sens.noVbus ? 5.0f : v); displayMeter(a); }
      else if (++bad == 10) { sens.cur = sens.vbus = sens.pw = NAN; } } }
  if (sens.ina) { static uint32_t tI = 0, low = 0, lowMsg = 0; if (m - tI >= 1000) { float dt = tI ? (m - tI) / 3600000.0f : 0; tI = m;
      struct tm t; if (ts.synced && nowTm(&t)) { if (sens.whYday != t.tm_yday) { sens.whYday = t.tm_yday; sens.whDay = 0; } }
      if (!isnan(sens.pw)) sens.whDay += sens.pw * dt;
      if (sens.vbus > 1 && sens.vbus < inaLow()) { if (!low) low = m; if (m - low > 10000 && (!lowMsg || m - lowMsg > 3600000UL)) { lowMsg = m;
          notifyShow(T("NISKIE NAPIĘCIE","LOW VOLTAGE"), String(sens.vbus, 2) + " V · " + T("SPRAWDŹ ZASILACZ","CHECK PSU"), "sys.power", sens.inaChip, true); devLog(1, "Zasilanie", "Napięcie spadło do " + String(sens.vbus, 2) + " V"); } }
      else low = 0; } }
}
// podgląd „co widzi radar”: stan, odległości i energia w 9 strefach po 0,75 m
String ldLive() { ldLook = millis() | 1; JsonDocument d; d["ok"] = sens.ldOk; d["s"] = sens.ldState; d["d"] = sens.ldDist; d["m"] = sens.ldMove; d["st"] = sens.ldStill; d["eng"] = ldEng; for (int g = 0; g < 9; g++) { d["gm"][g] = ldGM[g]; d["gs"][g] = ldGS[g]; } String s; serializeJson(d, s); return s; }
String sensorsJson() {
  JsonDocument d;
  d["ina"] = sens.ina; if (briLimited) d["lim"] = true; if (sens.ina) { d["inaChip"] = sens.inaChip; if (sens.noVbus) d["noVbus"] = true; if (!isnan(sens.pw)) d["pw"] = roundf(sens.pw * 100) / 100; if (!isnan(sens.vbus)) d["vbus"] = roundf(sens.vbus * 1000) / 1000; if (!isnan(sens.cur)) d["cur"] = roundf(sens.cur * 1000) / 1000; d["kwhD"] = roundf(sens.whDay) / 1000.0; }
  d["sht"] = sens.sht; d["bh"] = sens.bh; d["scd"] = sens.scd; d["tsl"] = sens.tsl; d["bme"] = sens.bme; d["apds"] = sens.apds; d["lis"] = sens.lis;
  if (!isnan(sens.press)) d["hpa"] = (int)lroundf(sens.press); if (sens.iaq >= 0) d["iaq"] = sens.iaq; d["mot"] = sens.mot;
  if (!isnan(sens.t)) d["t"] = roundf(sens.t * 10) / 10; if (!isnan(sens.h)) d["h"] = (int)sens.h; if (!isnan(sens.lux)) d["lux"] = (int)lroundf(sens.lux); { extern volatile int briOut; if (briOut >= 0) d["bri"] = (int)briOut; }
  if (sens.co2) d["co2"] = sens.co2; d["present"] = sens.present; if (sens.ldOk) { d["ldDist"] = sens.ldDist; d["ldMove"] = sens.ldMove; d["ldStill"] = sens.ldStill; d["ldState"] = sens.ldState; d["ldAck"] = sens.ldAck; }
  auto f1 = [](float v) { return roundf(v * 10) / 10; };
  if (!isnan(sens.shtT)) { d["shtT"] = f1(sens.shtT); d["shtH"] = (int)lroundf(sens.shtH); }
  if (!isnan(sens.scdT)) { d["scdT"] = f1(sens.scdT); d["scdH"] = (int)sens.scdH; } if (!isnan(sens.bmeT)) { d["bmeT"] = f1(sens.bmeT); d["bmeH"] = (int)sens.bmeH; }
  if (sens.ir >= 0) { d["ir"] = sens.ir; d["full"] = sens.full; } if (sens.cc >= 0) { d["cr"] = sens.cr; d["cg"] = sens.cg; d["cb"] = sens.cb; d["cc"] = sens.cc; d["cct"] = sens.cct; d["clux"] = sens.clux; }
  if (sens.shakeAt) d["shakeAgo"] = (millis() - sens.shakeAt) / 1000;
  if (!isnan(sens.gas)) d["gas"] = roundf(sens.gas * 10) / 10;
  if (!isnan(sens.ax)) { d["ax"] = roundf(sens.ax * 10) / 10; d["ay"] = roundf(sens.ay * 10) / 10; d["az"] = roundf(sens.az * 10) / 10; d["tapAgo"] = sens.tapAt ? (long)((millis() - sens.tapAt) / 1000) : -1; d["upside"] = upsideDown; }
  if (sens.prox >= 0) d["prox"] = sens.prox; if (sens.gestAt) { d["gest"] = sens.gest; d["gestAgo"] = (millis() - sens.gestAt) / 1000; }
  if (sens.ldCal >= 0) d["ldCal"] = sens.ldCal; d["moveAgo"] = (millis() - sens.lastMove) / 1000;
  String s; serializeJson(d, s); return s;
}
