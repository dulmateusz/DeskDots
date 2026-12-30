// Proste rysowanie do bufora fb – te same funkcje co w symulatorze
#pragma once
#include "app.h"
struct RGB { uint8_t r, g, b; };
static const RGB RED{235,35,35}, YEL{242,184,0}, GRN{30,230,70}, WHT{235,235,235}, GRY{120,120,125}, DIM{38,38,40},
  AMB{242,184,0}, CY{60,190,255}, BLU{120,170,255}, BLK{0,0,0}, WARM{235,235,235}, SOFT{110,110,118};
inline RGB mixc(RGB a, RGB b, float f) { return RGB{uint8_t(a.r + (b.r - a.r) * f), uint8_t(a.g + (b.g - a.g) * f), uint8_t(a.b + (b.b - a.b) * f)}; }
// Tła: jeden równy, ciemny kolor na całej powierzchni. Przejście tonalne w tak ciemnych barwach robi na matrycy pasy,
// a szarości i wartości na granicy świecenia świecą czerwonawo. Zostaje czysty odcień: składowa jest wygaszona albo wyraźnie świeci.
inline RGB bgc(RGB c, int lv = 34) {
  int mx = c.r > c.g ? (c.r > c.b ? c.r : c.b) : (c.g > c.b ? c.g : c.b), mn = c.r < c.g ? (c.r < c.b ? c.r : c.b) : (c.g < c.b ? c.g : c.b); if (!mx) return c; if (mx == mn) return RGB{0,0,uint8_t(lv)};
  float k = mn * .85f; bool cold = c.r < mx; auto f = [&](int v, bool red) { float q = (v - k) / (mx - k); if (q < .4f || (red && cold && q < .7f)) return 0; int z = q * lv; return z < 14 ? 14 : z; };
  int r = f(c.r, true), g = f(c.g, false), b = f(c.b, false); if (b > g && g > 16) g = 16; if (g >= b && g > r && g > lv * 7 / 10) g = lv * 7 / 10; return RGB{uint8_t(r), uint8_t(g), uint8_t(b)}; }
void gClear();
void px(int x, int y, RGB c);
void rect(int x, int y, int w, int h, RGB c);
void disc(int cx, int cy, int r, RGB c);
void ring(int cx, int cy, float r, RGB c);
void line(float x0, float y0, float x1, float y1, RGB c, int th = 1);
int  tw(const String& s, int k);
int  twM(const String& s); void textM(const String& s, int x, int y, RGB c);   // krój pogrubiony, 10 punktów wysokości (tools/font_gruba.py)
void text(const String& s, int x, int y, int k, RGB c);
void textC(const String& s, int cx, int y, int k, RGB c);
int  fitK(const String& s, int maxk, int w);
int  tw3(const String& s);
void text3(const String& s, int x, int y, RGB c);
void text3C(const String& s, int cx, int y, RGB c);
void textCW(const String& s, int w, int cx, int y, RGB c); void textL(const String& s, int w, int x, int y, RGB c);
void text3CW(const String& s, int w, int cx, int y, RGB c); void text3L(const String& s, int w, int x, int y, RGB c); void textM(const String* s, const RGB* c, int n, int w, int x, int y);   // textM: kilka słów, każde w swoim kolorze
void arrow(int x, int y, bool up, int n, RGB c);
String pad2(int v);
