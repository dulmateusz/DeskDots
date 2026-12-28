// ======================= UniFi Network (Integration API) + WiFi dla gości =======================
static void uniWait() { eF = true; String e = uni.err; bool nk = !(X()["uniKey"] | "")[0] || (!(X()["uniUrl"] | "")[0] && strcmp(X()["uniMode"] | "local", "cloud")); textC("UNIFI", W / 2, 16, 2, AMB); text3C(nk ? T("PODŁĄCZ W PANELU: CZUJNIKI → UNIFI","CONNECT IN PANEL: SENSORS → UNIFI") : e.length() ? String(T("BŁĄD ","ERROR ")) + e : String(T("ŁĄCZĘ...","CONNECTING...")), W / 2, 40, GRY); }
static void houseB(int cx, int by) { for (int j = 0; j < 10; j++) rect(cx - j - 1, by - 26 + j, 2 * j + 3, 1, RGB{90,140,200}); rect(cx - 9, by - 16, 19, 14, RGB{70,110,160}); rect(cx - 2, by - 9, 5, 7, BLK); }
static void scrollText(const String& s, int x0, int x1, int y, int k, RGB c) {   // przewija, gdy się nie mieści
  int w = tw(s, k), room = x1 - x0; if (w <= room) { textC(s, (x0 + x1) / 2, y, k, c); return; }
  int span = w + 20, off = (int)(t / 40) % span;
  static uint8_t* keep = (uint8_t*)ps_malloc(14 * 192 * 3); if (!keep) return; int hh = min(14, 7 * k);   // zapamiętaj wiersze poza polem, potem przywróć (QR obok zostaje)
  for (int r = 0; r < hh && y + r < H; r++) memcpy(keep + r * W * 3, fb + (y + r) * W * 3, W * 3);
  for (int rep = 0; rep < 2; rep++) { int x = x0 - off + rep * span; if (x > x1 || x + w < x0) continue; text(s, x, y, k, c); }
  for (int r = 0; r < hh && y + r < H; r++) { memcpy(fb + (y + r) * W * 3, keep + r * W * 3, x0 * 3); memcpy(fb + ((y + r) * W + x1) * 3, keep + (r * W + x1) * 3, (W - x1) * 3); } }
static void uNet() { if (!uni.ok) { uniWait(); return; } String cl = String(uni.clients), wl = "WIFI " + String(uni.wifi) + " · LAN " + String(uni.wired), dv = String(uni.devOn) + "/" + String(uni.dev);
  if (one()) { textC("UNIFI", 32, 3, 1, AMB); textC(cl, 32, 17, 2, WHT); text3C(T("URZĄDZEŃ","DEVICES"), 32, 37, GRY); text3C(wl, 32, 47, AMB); text3C(dv + " UNIFI", 32, 56, uni.devOn == uni.dev ? GRN : RED); return; }
  textC("UNIFI", 24, 25, 2, AMB); text3C(T("SIEĆ","NETWORK"), 24, 43, GRY); int c = RF(), w = rwF(); textC(T("W SIECI","ONLINE"), c, 3, 1, GRY); textC(cl, c, 13, cfg.panels == 3 ? 3 : 2, WHT);
  text3C(wl, c, cfg.panels == 3 ? 38 : 34, AMB); String s = String(cfg.panels == 2 ? "UNIFI " : T("SPRZĘT UNIFI ","UNIFI DEVICES ")) + dv; textC(s, c, 50, fitK(s, 1, w), uni.devOn == uni.dev ? GRN : RED); }
static void uAps() { if (!uni.ok) { uniWait(); return; } if (!uni.apN) { eF = true; textC(T("BRAK PUNKTÓW WIFI","NO ACCESS POINTS"), W / 2, 28, 1, GRY); return; }
  int per = one() ? 2 : 3, rh = one() ? 30 : 20, pages, pg = pageOf(uni.apN, per, &pages); pgDots(pages, pg, 62);
  for (int r = 0; r < per && pg * per + r < uni.apN; r++) { UniAp& a = uni.ap[pg * per + r]; int y = 2 + r * rh; disc(5, y + 4, 2, a.on ? GRN : RED);
    if (one()) { text3(fit3(a.name, 40), 10, y + 1, WHT); String c = String(a.cl); text3(c, 62 - tw3(c), y + 1, AMB); text3(a.model, 10, y + 10, RGB{100,100,108}); continue; }
    String s = String(a.cl) + T(" KL"," CL"); text(s, W - tw(s, 1) - 3, y, 1, AMB); text3(a.model, W - 70, y + 1, RGB{100,100,108});
    if (tw(a.name, 1) <= W - 90) text(a.name, 12, y, 1, WHT); else text3(fit3(a.name, W - 90), 12, y + 1, WHT); if (r) for (int x = 4; x < W - 4; x += 3) px(x, y - 3, DIM); } }
static void uWho() { if (!uni.ok) { uniWait(); return; } if (!uni.whoN) { eF = true; textC(T("DODAJ OSOBY W PANELU","ADD PEOPLE IN PANEL"), W / 2, 28, 1, GRY); return; } int n = 0; for (int i = 0; i < uni.whoN; i++) n += uni.home[i];
  if (one()) { text3C(T("W DOMU","AT HOME"), 32, 3, GRY); for (int i = 0; i < min(3, uni.whoN); i++) { disc(6, 17 + i * 14, 2, uni.home[i] ? GRN : RGB{60,60,66}); text(uni.who[i].substring(0, 8), 12, 14 + i * 14, 1, uni.home[i] ? WHT : RGB{90,90,96}); } return; }
  houseB(32, 46); textC(String(n) + "/" + String(uni.whoN), 32, 50, 1, GRN); int c = RF(), w = rwF(); textC(T("KTO JEST W DOMU","WHO IS HOME"), c, 3, 1, GRY);
  for (int i = 0; i < min(3, uni.whoN); i++) { int y = 16 + i * 15, x0 = c - w / 2 + 6; disc(x0 + 2, y + 3, 3, uni.home[i] ? GRN : RGB{60,60,66}); text(uni.who[i], x0 + 10, y, 1, uni.home[i] ? WHT : RGB{90,90,96});
    if (cfg.panels > 2) text3(uni.home[i] ? T("JEST","HOME") : T("POZA","OUT"), c + w / 2 - 20, y + 1, uni.home[i] ? GRN : RGB{90,90,96}); } }
static void uNew() { if (!uni.ok) { uniWait(); return; } bool any = uni.newAt && millis() - uni.newAt < 86400000UL;
  info(T("NOWE URZĄDZENIE","NEW DEVICE"), GRY, icWifi, any ? uni.newName : String(T("BRAK","NONE")), any ? AMB : GRN, any ? String((millis() - uni.newAt) / 60000) + T(" MIN TEMU"," MIN AGO") : String(T("OD URUCHOMIENIA","SINCE BOOT")), WHT, String(uni.clients) + T(" W SIECI"," ONLINE"), GRY); }
static void uGuest() { String ss = X()["guestSsid"] | "", pw = X()["guestPass"] | ""; if (!ss.length()) { eF = true; info(T("WIFI DLA GOŚCI","GUEST WIFI"), GRY, icWifi, "--", GRY, T("WPISZ SIEĆ W PANELU","SET IT IN THE PANEL"), WHT, T("CZUJNIKI → UNIFI","SENSORS → UNIFI"), GRY); return; }
  String url = "WIFI:T:" + String(pw.length() ? "WPA" : "nopass") + ";S:" + ss + ";" + (pw.length() ? "P:" + pw + ";" : "") + ";"; qrDraw(url, one() ? 8 : 7, one() ? 6 : 7, 2); if (one()) return;
  int c = RF(), w = rwF(), x0 = c - w / 2, x1 = c + w / 2; String su = ss, pu = pw; su.toUpperCase();
  textC(T("WIFI DLA GOŚCI","GUEST WIFI"), c, 4, cfg.panels == 3 ? 2 : 1, AMB); scrollText(su, x0, x1, cfg.panels == 3 ? 24 : 18, 1, WHT);
  if (pw.length()) { String p = String(T("HASŁO ","PASSWORD ")) + pu; if (tw3(p) <= w) text3C(p, c, cfg.panels == 3 ? 37 : 31, GRY); else scrollText(pu, x0, x1, cfg.panels == 3 ? 36 : 30, 1, GRY); }
  text3C(cfg.panels == 2 ? T("ZESKANUJ","SCAN") : T("ZESKANUJ TELEFONEM","SCAN WITH PHONE"), c, 50, AMB); }
