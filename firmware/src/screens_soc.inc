// ======================= Social: Twitch, Steam, podcast =======================
static void needKey(const char* nm, const char* where) { eF = true; textC(nm, W / 2, 16, 2, GRY); text3C(where, W / 2, 40, SOFT); }
static void icTwitch(int cx, int cy) { RGB c{145,70,255}; rect(cx - 9, cy - 9, 18, 15, c); rect(cx - 6, cy - 6, 12, 9, BLK); rect(cx - 3, cy - 4, 2, 4, c); rect(cx + 2, cy - 4, 2, 4, c); rect(cx - 4, cy + 6, 4, 4, c); }
static void icPad(int cx, int cy) { RGB c{102,192,244}; rect(cx - 12, cy - 6, 24, 13, c); rect(cx - 8, cy - 3, 2, 7, BLK); rect(cx - 10, cy - 1, 6, 2, BLK); disc(cx + 6, cy - 2, 1, BLK); disc(cx + 9, cy + 1, 1, BLK); }
static void icMic(int cx, int cy) { RGB c{180,90,255}; rect(cx - 3, cy - 10, 7, 12, c); disc(cx, cy - 10, 3, c); disc(cx, cy + 2, 3, c); rect(cx, cy + 4, 1, 5, GRY); rect(cx - 4, cy + 9, 9, 1, GRY); }
static void mTw() { String lg = X()["twUser"] | ""; lg.toUpperCase(); if (!lg.length()) { needKey("TWITCH", T("MEDIA → TWITCH W PANELU","MEDIA → TWITCH IN PANEL")); return; }
  if (!soc.twOk) { needKey("TWITCH", soc.twErr.length() ? soc.twErr.c_str() : T("ŁĄCZĘ...","CONNECTING...")); return; }
  RGB pu{145,70,255}; String fol = soc.twFol >= 0 ? nf(soc.twFol, 0) + T(" OBSERWUJE"," FOLLOWERS") : String("");
  if (soc.twLive) { info(lg, pu, icLive, nf(soc.twView, 0), WHT, String(T("NA ŻYWO · ","LIVE · ")) + soc.twGame, RED, fol, GRY); if (!one() && bl5()) disc(10, 52, 3, RED); }
  else info(lg, pu, icLive, soc.twFol >= 0 ? nf(soc.twFol, 0) : String("OFFLINE"), WHT, T("OBSERWUJĄCY","FOLLOWERS"), GRY, T("TERAZ OFFLINE","OFFLINE NOW"), GRY); }
static void mGame() { if (!(X()["steamId"] | "")[0]) { needKey("STEAM", T("MEDIA → STEAM W PANELU","MEDIA → STEAM IN PANEL")); return; } if (!soc.stOk) { needKey("STEAM", soc.stErr.length() ? soc.stErr.c_str() : T("ŁĄCZĘ...","CONNECTING...")); return; }
  RGB sb{102,192,244}; if (soc.stGame.length()) { uint32_t mins = soc.stSince ? (millis() - soc.stSince) / 60000 : 0;
    info(String("STEAM · ") + soc.stName, sb, icPad, soc.stGame, WHT, T("GRASZ TERAZ","PLAYING NOW"), GRN, mins ? String(mins / 60) + " H " + String(mins % 60) + " MIN" : String(""), GRY); return; }
  const char* st = soc.stState == 0 ? T("OFFLINE","OFFLINE") : soc.stState == 1 ? T("ONLINE","ONLINE") : soc.stState == 3 ? T("ZARAZ WRACAM","AWAY") : T("ONLINE","ONLINE");
  info("STEAM", sb, icPad, soc.stName, WHT, st, soc.stState ? GRN : GRY, T("NIE GRASZ","NOT PLAYING"), GRY); }
// wiadomości z kanału RSS: źródło, godzina i cały nagłówek; za każdym razem następny z pięciu
static void mNews() { static int i = 0; static uint32_t la = 0, t0 = 0; if (!la || t - la > 600) { i++; t0 = t; } la = t; if (t - t0 > max(8000UL, (unsigned long)cfg.dur * 1000)) { i++; t0 = t; } int k = i % soc.newsN; const RGB C{242,184,0};
  text3L(soc.podShow, W - 34, 4, 3, C); text3(soc.newsT[k], W - 4 - tw3(soc.newsT[k]), 3, WHT); if (!one()) for (int j = 0; j < soc.newsN; j++) rect(4 + j * 7, 61, 5, 1, j == k ? C : RGB{52,52,60});
  String s = soc.news[k], L[7]; int n = 0, w = W - 8; bool big = !one(); auto wid = [&](const String& q) { return big ? tw(q, 1) : tw3(q); }; int mx = big ? 4 : 6;
  for (int pass = 0; pass < 2; pass++) { n = 0; String ln; int a = 0, len = s.length(); bool over_ = false; while (a < len) { int b = s.indexOf(' ', a); if (b < 0) b = len; String wd = s.substring(a, b), z = ln.length() ? ln + " " + wd : wd; if (wid(z) > w && ln.length()) { if (n < mx) L[n++] = ln; else over_ = true; ln = wd; } else ln = z; a = b + 1; } if (ln.length()) { if (n < mx) L[n++] = ln; else over_ = true; } if (!over_ || !big) break; big = false; mx = 6; }
  int st = big ? 11 : 8, y = 12 + (47 - (n * st - (big ? 4 : 2))) / 2; for (int j = 0; j < n; j++) { if (big) text(L[j], 4, y + j * st, 1, WHT); else text3(L[j], 4, y + j * st, WHT); } }
static void mPod() { if (!(X()["podRss"] | "")[0]) { needKey("PODCAST", T("MEDIA → PODCAST W PANELU","MEDIA → PODCAST IN PANEL")); return; } if (!soc.podOk) { needKey("RSS", soc.podErr.length() ? soc.podErr.c_str() : T("CZYTAM KANAŁ RSS...","READING RSS...")); return; }
  if (soc.newsN) { mNews(); return; }
  info(soc.podShow, RGB{180,90,255}, icMic, T("NOWY ODCINEK","LATEST EPISODE"), WHT, soc.podTitle, CY, soc.podDate + (soc.podMin ? " · " + String(soc.podMin) + " MIN" : String("")), GRY); }
