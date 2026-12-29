static void pLastW(SportT& s); static void pNextW(SportT& s, long dd, const struct tm& lt); static void pLiveW(SportT& s, const String& sc, const String& st, bool ht, bool ns, int minute, RGB rc, bool home);
// ======================= Sport (TheSportsDB) =======================
static void ballI(int cx, int cy, int r) { disc(cx, cy, r, WHT); disc(cx, cy, r / 3 + 1, BLK); for (int a = 0; a < 5; a++) { float q = -PI / 2 + a * 2 * PI / 5; disc(cx + lroundf(cosf(q) * r * 0.78f), cy + lroundf(sinf(q) * r * 0.78f), max(1, r / 5), BLK); } }
static void noSport() { eF = true; ballI(W / 2, 18, 9); textC(T("DODAJ DRUŻYNY W PANELU","ADD TEAMS IN THE PANEL"), W / 2, 34, 1, GRY); text3C(T("EKRANY → SPORT","SCREENS → SPORT"), W / 2, 48, SOFT); }
static bool mine(const SportT& s, const String& team) { String a = s.name, b = team; return a.length() && (b.startsWith(a.substring(0, min(6, (int)a.length()))) || a.startsWith(b.substring(0, min(6, (int)b.length())))); }
static void pLast() { int ok[3], n = 0; for (int i = 0; i < sportN; i++) if (sport[i].ok && sport[i].hs >= 0) ok[n++] = i; if (!n) { if (!sportN) noSport(); else noMkt("WYNIKI · THESPORTSDB","RESULTS · THESPORTSDB"); return; }
  int pages, pg = pageOf(n, 1, &pages); SportT& s = sport[ok[pg]]; bool home = mine(s, s.lh); int my = home ? s.hs : s.as, op = home ? s.as : s.hs; RGB rc = my > op ? GRN : my < op ? RED : AMB;
  String sc = String(s.hs) + ":" + String(s.as); int y, m, d, wd; dateOf(s.ld, y, m, d, wd);
  const char* res = my > op ? T("WYGRANA","WIN") : my < op ? T("PORAŻKA","LOSS") : T("REMIS","DRAW");
  if (one()) { text3CW(s.lh, 62, 32, 3, home ? WHT : GRY); textC(sc, 32, 13, 2, rc); text3CW(s.la, 62, 32, 33, home ? GRY : WHT); text3C(res, 32, 45, rc); text3C(pad2(d) + "." + pad2(m), 32, 55, GRY); pgDots(pages, pg, 62); return; }
  if (W > 128) { pLastW(s); pgDots(pages, pg, 62); return; }
  int hw = (W - 50) / 2; text3C(fit3(s.lg, W - 8) + " · " + pad2(d) + "." + pad2(m), W / 2, 2, GRY); textC(sc, W / 2, 14, cfg.panels > 2 ? 4 : 3, rc);
  String a = s.lh, b = s.la; if (cfg.panels > 2) { textC(a, W / 4, 44, fitK(a, 1, W / 2 - 8), home ? WHT : GRY); textC(b, 3 * W / 4, 44, fitK(b, 1, W / 2 - 8), home ? GRY : WHT); }
  else { text3CW(a, W / 2 - 4, W / 4, 46, home ? WHT : GRY); text3CW(b, W / 2 - 4, 3 * W / 4, 46, home ? GRY : WHT); }
  text3C(res, W / 2, 56, rc); (void)hw; pgDots(pages, pg, 62); }
static void pNext() { int ok[3], n = 0; for (int i = 0; i < sportN; i++) if (sport[i].nt) ok[n++] = i; if (!n) { if (!sportN) noSport(); else noMkt("TERMINARZ · THESPORTSDB","FIXTURES · THESPORTSDB"); return; }
  int pages, pg = pageOf(n, 1, &pages); SportT& s = sport[ok[pg]]; struct tm lt; localtime_r(&s.nt, &lt); long dd = dayNum(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) - today();
  String when = dd == 0 ? String(T("DZIŚ ","TODAY ")) + pad2(lt.tm_hour) + ":" + pad2(lt.tm_min) : dd == 1 ? String(T("JUTRO ","TOMORROW ")) + pad2(lt.tm_hour) + ":" + pad2(lt.tm_min) : inDays(dd);
  String dt = DS(lt.tm_wday) + " " + pad2(lt.tm_mday) + "." + pad2(lt.tm_mon + 1) + " " + pad2(lt.tm_hour) + ":" + pad2(lt.tm_min);
  if (one()) { text3C(T("NASTĘPNY MECZ","NEXT MATCH"), 32, 2, GRY); text3CW(s.nh, 62, 32, 14, WHT); text3C("VS", 32, 22, GRY); text3CW(s.na, 62, 32, 30, WHT); textC(dd < 2 ? when.substring(when.length() - 5) : String(dd), 32, 40, 1, AMB); text3C(dt.substring(0, 8), 32, 54, GRY); pgDots(pages, pg, 62); return; }
  if (W > 128) { pNextW(s, dd, lt); pgDots(pages, pg, 62); return; }
  ballI(32, 30, 12); int c = RF(), w = rwF(); text3C(T("NASTĘPNY MECZ","NEXT MATCH"), c, 2, GRY); String vs = s.nh + " - " + s.na;
  if (tw(vs, 1) <= w) textC(vs, c, 14, 1, WHT); else { text3CW(s.nh, w, c, 12, WHT); text3CW("- " + s.na, w, c, 20, WHT); }
  textC(when, c, 30, fitK(when, 2, w), dd <= 1 ? AMB : CY); text3C(dt, c, 54, GRY); pgDots(pages, pg, 62); }
static void pLive() { int li = -1; for (int i = 0; i < sportN; i++) if (sport[i].live) { li = i; break; }
  if (li < 0) { int ni = -1; for (int i = 0; i < sportN; i++) if (sport[i].nt && (ni < 0 || sport[i].nt < sport[ni].nt)) ni = i; if (!sportN) { noSport(); return; }
    eF = true; ballI(W / 2, 16, 8); textC(T("TERAZ NIC NIE GRA","NO MATCH NOW"), W / 2, 30, 1, GRY);
    if (ni >= 0) { long dd = (sport[ni].nt - time(nullptr)) / 86400; text3C(String(T("NASTĘPNY: ","NEXT: ")) + sport[ni].name + " · " + (dd < 1 ? String(T("DZIŚ","TODAY")) : inDays(dd)), W / 2, 44, SOFT); } return; }
  SportT& s = sport[li]; bool ht = s.lst == "HT", ns = s.lst == "NS"; String sc = ns ? String("-:-") : String(s.lhs) + ":" + String(s.las);
  int minute = s.lprog.toInt(); if (!minute && !ns && !ht) { minute = (time(nullptr) - s.nt) / 60; if (s.lst == "2H") minute -= 15; minute = constrain(minute, 1, 90); }
  String st = ns ? String(T("ZARAZ START","KICK-OFF SOON")) : ht ? String(T("PRZERWA","HALF-TIME")) : String(minute) + "'";
  bool home = mine(s, s.nh); int my = home ? s.lhs : s.las, op = home ? s.las : s.lhs; RGB rc = ns ? WHT : my > op ? GRN : my < op ? RED : AMB;
  if (one()) { text3CW(s.nh, 62, 32, 4, home ? WHT : GRY); textC(sc, 32, 14, 2, rc); text3CW(s.na, 62, 32, 34, home ? GRY : WHT); text3C(st, 32, 46, ht ? AMB : RED); if (!ns && !ht && (t / 500) % 2) disc(32, 57, 2, RED); return; }
  if (W > 128) { pLiveW(s, sc, st, ht, ns, minute, rc, home); return; }
  if ((t / 500) % 2 && !ht && !ns) disc(6, 6, 2, RED); text3(T("NA ŻYWO","LIVE"), 11, 4, RED); text3C(st, W / 2, 4, ht ? AMB : WHT);
  textC(sc, W / 2, 14, cfg.panels > 2 ? 4 : 3, rc);
  if (cfg.panels > 2) { int k = min(fitK(s.nh, 2, W / 2 - 8), fitK(s.na, 2, W / 2 - 8)); textC(s.nh, W / 4, 46, k, home ? WHT : GRY); textC(s.na, 3 * W / 4, 46, k, home ? GRY : WHT); }
  else { text3CW(s.nh, W / 2 - 4, W / 4, 48, home ? WHT : GRY); text3CW(s.na, W / 2 - 4, 3 * W / 4, 48, home ? GRY : WHT); } }
