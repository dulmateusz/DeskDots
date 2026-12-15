// ======================= Sport (TheSportsDB) =======================
static void ballI(int cx, int cy, int r) { disc(cx, cy, r, WHT); disc(cx, cy, r / 3 + 1, BLK); for (int a = 0; a < 5; a++) { float q = -PI / 2 + a * 2 * PI / 5; disc(cx + lroundf(cosf(q) * r * 0.78f), cy + lroundf(sinf(q) * r * 0.78f), max(1, r / 5), BLK); } }
static void noSport() { ballI(W / 2, 18, 9); textC(T("DODAJ DRUŻYNY W PANELU","ADD TEAMS IN THE PANEL"), W / 2, 34, 1, GRY); text3C(T("EKRANY → SPORT","SCREENS → SPORT"), W / 2, 48, DIM); }
static bool mine(const SportT& s, const String& team) { String a = s.name, b = team; return a.length() && (b.startsWith(a.substring(0, min(6, (int)a.length()))) || a.startsWith(b.substring(0, min(6, (int)b.length())))); }
static void pLast() { int ok[3], n = 0; for (int i = 0; i < sportN; i++) if (sport[i].ok && sport[i].hs >= 0) ok[n++] = i; if (!n) { if (!sportN) noSport(); else noMkt("WYNIKI · THESPORTSDB","RESULTS · THESPORTSDB"); return; }
  int pages, pg = pageOf(n, 1, &pages); SportT& s = sport[ok[pg]]; bool home = mine(s, s.lh); int my = home ? s.hs : s.as, op = home ? s.as : s.hs; RGB rc = my > op ? GRN : my < op ? RED : AMB;
  String sc = String(s.hs) + ":" + String(s.as); int y, m, d, wd; dateOf(s.ld, y, m, d, wd);
  const char* res = my > op ? T("WYGRANA","WIN") : my < op ? T("PORAŻKA","LOSS") : T("REMIS","DRAW");
  if (one()) { text3C(fit3(s.lh, 62), 32, 3, home ? WHT : GRY); textC(sc, 32, 13, 2, rc); text3C(fit3(s.la, 62), 32, 33, home ? GRY : WHT); text3C(res, 32, 45, rc); text3C(pad2(d) + "." + pad2(m), 32, 55, GRY); pgDots(pages, pg, 62); return; }
  int hw = (W - 50) / 2; text3C(fit3(s.lg, W - 8) + " · " + pad2(d) + "." + pad2(m), W / 2, 2, GRY); textC(sc, W / 2, 14, cfg.panels > 2 ? 4 : 3, rc);
  String a = s.lh, b = s.la; if (cfg.panels > 2) { textC(a, W / 4, 44, fitK(a, 1, W / 2 - 8), home ? WHT : GRY); textC(b, 3 * W / 4, 44, fitK(b, 1, W / 2 - 8), home ? GRY : WHT); }
  else { text3C(fit3(a, W / 2 - 4), W / 4, 46, home ? WHT : GRY); text3C(fit3(b, W / 2 - 4), 3 * W / 4, 46, home ? GRY : WHT); }
  text3C(res, W / 2, 56, rc); (void)hw; pgDots(pages, pg, 62); }
static void pNext() { int ok[3], n = 0; for (int i = 0; i < sportN; i++) if (sport[i].nt) ok[n++] = i; if (!n) { if (!sportN) noSport(); else noMkt("TERMINARZ · THESPORTSDB","FIXTURES · THESPORTSDB"); return; }
  int pages, pg = pageOf(n, 1, &pages); SportT& s = sport[ok[pg]]; struct tm lt; localtime_r(&s.nt, &lt); long dd = dayNum(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) - today();
  String when = dd == 0 ? String(T("DZIŚ ","TODAY ")) + pad2(lt.tm_hour) + ":" + pad2(lt.tm_min) : dd == 1 ? String(T("JUTRO ","TOMORROW ")) + pad2(lt.tm_hour) + ":" + pad2(lt.tm_min) : inDays(dd);
  String dt = DS(lt.tm_wday) + " " + pad2(lt.tm_mday) + "." + pad2(lt.tm_mon + 1) + " " + pad2(lt.tm_hour) + ":" + pad2(lt.tm_min);
  if (one()) { text3C(T("NASTĘPNY MECZ","NEXT MATCH"), 32, 2, GRY); text3C(fit3(s.nh, 62), 32, 14, WHT); text3C("VS", 32, 22, GRY); text3C(fit3(s.na, 62), 32, 30, WHT); textC(dd < 2 ? when.substring(when.length() - 5) : String(dd), 32, 40, 1, AMB); text3C(dt.substring(0, 8), 32, 54, GRY); pgDots(pages, pg, 62); return; }
  ballI(24, 30, 12); int c = RF(), w = rwF(); text3C(T("NASTĘPNY MECZ","NEXT MATCH"), c, 2, GRY); String vs = s.nh + " - " + s.na;
  if (tw(vs, 1) <= w) textC(vs, c, 14, 1, WHT); else { text3C(fit3(s.nh, w), c, 12, WHT); text3C(fit3("- " + s.na, w), c, 20, WHT); }
  textC(when, c, 30, fitK(when, 2, w), dd <= 1 ? AMB : CY); text3C(dt, c, 54, GRY); pgDots(pages, pg, 62); }
