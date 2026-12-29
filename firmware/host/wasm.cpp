// Prawdziwy program ekranów urządzenia w przeglądarce. put(n) → bufor na tekst, potem: setcfg (ustawienia), pv (podgląd), note (powiadomienie), act (gałka); run(panele, ms) rysuje klatkę do buf(), cur() = id ekranu
#include <Arduino.h>
#include <ArduinoJson.h>
#include "app.h"
#define EX extern "C" __attribute__((visibility("default")))
void demoInit(long, time_t); void demoDraw(const char*, int, uint32_t); void demoCfg(JsonDocument& d); void demoNote(const char*); void demoRun(int, uint32_t); void demoPrev(const char*); void screenAction(const String&); void garSimStart(); extern bool demoLive; extern uint8_t* fb; extern String currentId; static char* B = nullptr; static size_t BN = 0;
EX void init(int tz, double t0) { demoLive = true; demoInit(tz, (time_t)t0); for (int i = 0; i < 260; i++) demoDraw("c_big", 3, 34000 + i * 100); demoPrev(""); }
EX char* put(int n) { if ((size_t)n + 1 > BN) { free(B); BN = n + 4096; B = (char*)malloc(BN); } B[n] = 0; return B; }
EX uint8_t* buf() { return fb; }
EX const char* cur() { return currentId.c_str(); }
extern int wxi;
EX int curwx() { return wxi; }   // które miejsce pogody (test pętli)
EX void run(int panels, uint32_t ms) { demoRun(panels, ms); }
EX void setcfg() { JsonDocument d; if (!deserializeJson(d, (const char*)B)) demoCfg(d); }
EX void pv() { demoPrev(B); }
EX void note() { demoNote(B); }
EX void act() { screenAction(B); }
EX void park() { cfg.gar = true; garSimStart(); }
