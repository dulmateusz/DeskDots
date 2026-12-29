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
static void uGuestW(const String& ss, const String& pw);
static void uGuest() { String ss = X()["guestSsid"] | "", pw = X()["guestPass"] | ""; if (!ss.length()) { eF = true; info(T("WIFI DLA GOŚCI","GUEST WIFI"), GRY, icWifi, "--", GRY, T("WPISZ SIEĆ W PANELU","SET IT IN THE PANEL"), WHT, T("USTAWIENIA EKRANÓW → UNIFI","SCREEN SETTINGS → UNIFI"), GRY); return; }
  if (W > 128) { uGuestW(ss, pw); return; }
  String url = "WIFI:T:" + String(pw.length() ? "WPA" : "nopass") + ";S:" + ss + ";" + (pw.length() ? "P:" + pw + ";" : "") + ";"; int qz = max(0, (64 - qrSize(url) * 2) / 2); qrDraw(url, qz, qz, 2); if (one()) return;
  int c = RF(), w = rwF(), x0 = c - w / 2, x1 = c + w / 2; String su = ss, pu = pw; su.toUpperCase();
  textC(T("WIFI DLA GOŚCI","GUEST WIFI"), c, 4, cfg.panels == 3 ? 2 : 1, AMB); scrollText(su, x0, x1, cfg.panels == 3 ? 24 : 18, 1, WHT);
  if (pw.length()) { String p = String(T("HASŁO ","PASSWORD ")) + pu; if (tw3(p) <= w) text3C(p, c, cfg.panels == 3 ? 37 : 31, GRY); else scrollText(pu, x0, x1, cfg.panels == 3 ? 36 : 30, 1, GRY); }
  text3C(cfg.panels == 2 ? T("ZESKANUJ","SCAN") : T("ZESKANUJ TELEFONEM","SCAN WITH PHONE"), c, 50, AMB); }
