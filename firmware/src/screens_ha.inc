// ======================= Dom: Home Assistant (encje wybrane w panelu) =======================
static bool haReady(const char* what, int n) { if (!cfg.haUrl.length()) { textC("HOME ASSISTANT", W / 2, 18, 1, GRY); text3C(T("PODŁĄCZ: CZUJNIKI → HOME ASSISTANT","CONNECT: SENSORS → HOME ASSISTANT"), W / 2, 34, SOFT); return false; }
  if (!n) { textC(what, W / 2, 18, 1, GRY); text3C(T("WYBIERZ ENCJE W PANELU","PICK ENTITIES IN PANEL"), W / 2, 34, SOFT); return false; } return true; }
static bool isOpen(const String& s) { return s == "on" || s == "open" || s == "opening" || s == "unlocked" || s == "unlocking"; }
static String nm8(const String& s, int w) { return fit3(s, w); }
static void hHeat() { int n = home.heatN; if (!haReady(T("OGRZEWANIE","HEATING"), n)) return; RGB H{255,120,60};
  if (one()) { text3C(T("OGRZEWANIE","HEATING"), 32, 2, H); for (int i = 0; i < min(n, 4); i++) { HaE& e = home.heat[i]; int y = 12 + i * 12; text3(nm8(e.name, 40), 2, y, GRY); text3(isnan(e.a) ? String("--") : nf(e.a, 1) + "\xC2\xB0", 44, y, e.b > 999 ? H : WHT); } return; }
  textC(T("OGRZEWANIE","HEATING"), W / 2, 2, 1, H);
  for (int i = 0; i < min(n, 4); i++) { HaE& e = home.heat[i]; int y = 14 + i * 12; bool heating = e.b > 999; float set = heating ? e.b - 1000 : e.b; text3(nm8(e.name, W / 2 - 8), 4, y, GRY);
    String v = (isnan(e.a) ? String("--") : nf(e.a, 1) + "\xC2\xB0") + (isnan(set) ? String("") : " > " + nf(set, 1) + "\xC2\xB0"); if (e.st == "off") v = T("WYŁ.","OFF"); text3(v, W - tw3(v) - 12, y, WHT);
    if (heating) for (int k = 0; k < 3; k++) px(W - 8 + k * 2, y + (t / 300 + k) % 5, H); } }
static void hLights() { int n = home.lightN; if (!haReady(T("ŚWIATŁA","LIGHTS"), n)) return; int on = 0; for (int i = 0; i < n; i++) on += home.light[i].st == "on";
  auto bulb = [](int x, int y, RGB c) { disc(x, y, 3, c); rect(x - 1, y + 4, 3, 2, GRY); };
  if (one()) { textC(String(on), 20, 8, 2, YEL); text3(T("ŚWIATŁA","LIGHTS"), 34, 10, GRY); text3(T("WŁĄCZONE","ON"), 34, 18, GRY); for (int i = 0; i < min(n, 4); i++) { HaE& e = home.light[i]; text3(nm8(e.name, 60), 2, 32 + i * 8, e.st == "on" ? YEL : DIM); } return; }
  textC(String(on) + T(" ŚWIATŁA WŁĄCZONE"," LIGHTS ON"), W / 2, 2, 1, YEL); int per = cfg.panels == 3 ? 6 : 3, cw = (W - 8) / per;
  for (int i = 0; i < min(n, per * 2); i++) { HaE& e = home.light[i]; int c = i % per, r = i / per, cx = 4 + c * cw + cw / 2, y = 18 + r * 22; bool o = e.st == "on"; bulb(cx, y, o ? YEL : RGB{50,50,56}); text3C(nm8(e.name, cw - 2), cx, y + 8, o ? WHT : DIM); } }
static void hDoors() { int n = home.doorN; if (!haReady(T("DRZWI I OKNA","DOORS & WINDOWS"), n)) return; int open = 0; for (int i = 0; i < n; i++) open += isOpen(home.door[i].st);
  String h = open ? String(open) + T(" OTWARTE"," OPEN") : String(T("WSZYSTKO ZAMKNIĘTE","ALL CLOSED"));
  if (one()) { text3C(h, 32, 2, open ? AMB : GRN); for (int i = 0; i < min(n, 5); i++) { HaE& e = home.door[i]; bool o = isOpen(e.st); disc(4, 13 + i * 10, 2, o ? AMB : GRN); text3(nm8(e.name, 52), 9, 11 + i * 10, o ? WHT : GRY); } return; }
  textC(h, W / 2, 2, 1, open ? AMB : GRN); int per = cfg.panels == 3 ? 3 : 2, cw = (W - 8) / per;
  for (int i = 0; i < min(n, per * 3); i++) { HaE& e = home.door[i]; bool o = isOpen(e.st); int c = i % per, r = i / per, x = 4 + c * cw, y = 16 + r * 16; disc(x + 3, y + 3, 2, o ? AMB : GRN);
    text3(nm8(e.name, cw - 10), x + 8, y + 1, o ? WHT : GRY); text3(o ? T("OTWARTE","OPEN") : T("ZAMKN.","CLOSED"), x + 8, y + 8, o ? AMB : DIM); } }
static void shieldI(int cx, int y, RGB c) { for (int j = 0; j < 16; j++) { int w = j < 10 ? 14 : 14 - (int)((j - 10) * 2.3f); rect(cx - w / 2, y + j, w, 1, c); } }
static void hAlarm() { HaE& e = home.alarm; if (!haReady("ALARM", e.id.length())) return; bool armed = e.st.startsWith("armed"), trig = e.st == "triggered", pend = e.st == "arming" || e.st == "pending";
  RGB c = trig ? RED : armed ? GRN : pend ? AMB : RGB{200,200,210}; String s = trig ? T("ALARM!","ALARM!") : armed ? T("UZBROJONY","ARMED") : pend ? T("UZBRAJANIE","ARMING") : T("ROZBROJONY","DISARMED");
  String mode = e.st == "armed_night" ? T("NOC","NIGHT") : e.st == "armed_away" ? T("POZA DOMEM","AWAY") : e.st == "armed_home" ? T("W DOMU","HOME") : e.st == "armed_vacation" ? T("URLOP","VACATION") : "";
  if (trig && (t / 300) % 2) rect(0, 0, W, H, RGB{90,0,0});
  if (one()) { shieldI(32, 4, c); textC(s, 32, 26, 1, c); if (mode.length()) text3C(String(T("TRYB ","MODE ")) + mode, 32, 38, GRY); text3C(nm8(e.name, 62), 32, 50, SOFT); return; }
  shieldI(32, 14, c); int cx = RF(), w = rwF(); text3C(nm8(e.name, w), cx, 2, GRY); textC(s, cx, 12, fitK(s, 2, w), c); if (mode.length()) text3C(String(T("TRYB ","MODE ")) + mode, cx, 34, WHT);
  int open = 0; for (int i = 0; i < home.doorN; i++) open += isOpen(home.door[i].st); if (home.doorN) text3C(open ? String(open) + T(" OTWARTE"," OPEN") : String(T("DRZWI I OKNA OK","DOORS & WINDOWS OK")), cx, 46, open ? AMB : GRN); }
static void hVac() { HaE& e = home.vac; if (!haReady(T("ODKURZACZ","VACUUM"), e.id.length())) return; String st = e.st;
  const char* s = st == "cleaning" ? T("SPRZĄTA","CLEANING") : st == "docked" ? T("W STACJI","DOCKED") : st == "returning" ? T("WRACA","RETURNING") : st == "paused" ? T("PAUZA","PAUSED") : st == "error" ? T("BŁĄD","ERROR") : T("CZEKA","IDLE");
  RGB c = st == "cleaning" ? CY : st == "error" ? RED : st == "docked" ? GRN : AMB; float bat = e.a;
  if (one()) { disc(32, 16, 10, RGB{190,190,200}); disc(32, 16, 4, RGB{60,60,66}); textC(s, 32, 32, 1, c); if (!isnan(bat)) { text3C(String(T("BATERIA ","BATTERY ")) + (int)bat + "%", 32, 44, WHT); rect(4, 55, 56, 3, DIM); rect(4, 55, lroundf(56 * bat / 100), 3, c); } return; }
  disc(32, 24, 13, RGB{190,190,200}); disc(32, 24, 5, RGB{60,60,66}); if (st == "cleaning") { float a = t / 400.0f; px(32 + lroundf(cosf(a) * 10), 24 + lroundf(sinf(a) * 10), CY); }
  int cx = RF(), w = rwF(); text3C(nm8(e.name, w), cx, 2, GRY); textC(s, cx, 12, fitK(s, 2, w), c); if (!isnan(bat)) { rect(cx - w / 2, 40, w, 3, DIM); rect(cx - w / 2, 40, lroundf(w * bat / 100), 3, c); text3C(String(T("BATERIA ","BATTERY ")) + (int)bat + "%", cx, 48, GRY); } }
static String kw(const HaE& e) { float v = e.st.toFloat(); if (v > 50) v /= 1000; return nf(v, v < 10 ? 1 : 0) + " KW"; }   // W albo kW → kW
static void hSolar() { if (!haReady(T("FOTOWOLTAIKA","SOLAR"), home.pv[0].id.length())) return; String p = kw(home.pv[0]), d = home.pv[1].id.length() ? nf(home.pv[1].st.toFloat(), 1) + " KWH" : String("");
  if (one()) { sunI(32, 14, 5); textC(p, 32, 28, 1, YEL); if (d.length()) text3C(String(T("DZIŚ ","TODAY ")) + d, 32, 42, WHT); return; }
  sunI(32, 20, 7); for (int i = 0; i < 5; i++) rect(17 + i * 6, 38, 5, 10, RGB{40,80,160}); int c = RF(), w = rwF(); text3C(T("FOTOWOLTAIKA","SOLAR"), c, 2, GRY); textC(p, c, 12, fitK(p, 2, w), YEL);
  if (d.length()) text3C(String(T("DZIŚ ","TODAY ")) + d, c, 38, WHT); }
static void hPower() { if (!haReady(T("PRĄD W DOMU","POWER"), home.pow[0].id.length())) return; float v = home.pow[0].st.toFloat(); String p = kw(home.pow[0]), d = home.pow[1].id.length() ? nf(home.pow[1].st.toFloat(), 1) + " KWH" : String("");
  float k = v > 50 ? v / 1000 : v; RGB c = k > 5 ? RED : k > 2 ? AMB : GRN;
  info(T("PRĄD W DOMU","POWER NOW"), GRY, icBulb, p, c, d.length() ? String(T("DZIŚ ","TODAY ")) + d : String(""), WHT, T("Z HOME ASSISTANT","FROM HOME ASSISTANT"), GRY, constrain(k / 8, 0.0f, 1.0f)); }
