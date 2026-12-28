// ======================= Social: Twitch, Steam, podcast =======================
static void needKey(const char* nm, const char* where) { eF = true; textC(nm, W / 2, 16, 2, GRY); text3C(where, W / 2, 40, SOFT); }
static void icTwitch(int cx, int cy) { RGB c{145,70,255}; rect(cx - 9, cy - 9, 18, 15, c); rect(cx - 6, cy - 6, 12, 9, BLK); rect(cx - 3, cy - 4, 2, 4, c); rect(cx + 2, cy - 4, 2, 4, c); rect(cx - 4, cy + 6, 4, 4, c); }
static void icPad(int cx, int cy) { RGB c{102,192,244}; rect(cx - 12, cy - 6, 24, 13, c); rect(cx - 8, cy - 3, 2, 7, BLK); rect(cx - 10, cy - 1, 6, 2, BLK); disc(cx + 6, cy - 2, 1, BLK); disc(cx + 9, cy + 1, 1, BLK); }
static void icMic(int cx, int cy) { RGB c{180,90,255}; rect(cx - 3, cy - 10, 7, 12, c); disc(cx, cy - 10, 3, c); disc(cx, cy + 2, 3, c); rect(cx, cy + 4, 1, 5, GRY); rect(cx - 4, cy + 9, 9, 1, GRY); }
static void mTw() { String lg = X()["twUser"] | ""; lg.toUpperCase(); if (!lg.length()) { needKey("TWITCH", T("MEDIA → TWITCH W PANELU","MEDIA → TWITCH IN PANEL")); return; }
  if (!soc.twOk) { needKey("TWITCH", soc.twErr.length() ? soc.twErr.c_str() : T("ŁĄCZĘ...","CONNECTING...")); return; }
  RGB pu{145,70,255}; String fol = soc.twFol >= 0 ? nf(soc.twFol, 0) + T(" OBSERWUJE"," FOLLOWERS") : String("");
  if (soc.twLive) { info(lg, pu, icTwitch, nf(soc.twView, 0), WHT, String(T("NA ŻYWO · ","LIVE · ")) + soc.twGame, RED, fol, GRY); if (!one() && (t / 500) % 2) disc(10, 52, 3, RED); }
  else info(lg, pu, icTwitch, soc.twFol >= 0 ? nf(soc.twFol, 0) : String("OFFLINE"), WHT, T("OBSERWUJĄCY","FOLLOWERS"), GRY, T("TERAZ OFFLINE","OFFLINE NOW"), GRY); }
static void mGame() { if (!(X()["steamId"] | "")[0]) { needKey("STEAM", T("MEDIA → STEAM W PANELU","MEDIA → STEAM IN PANEL")); return; } if (!soc.stOk) { needKey("STEAM", soc.stErr.length() ? soc.stErr.c_str() : T("ŁĄCZĘ...","CONNECTING...")); return; }
  RGB sb{102,192,244}; if (soc.stGame.length()) { uint32_t mins = soc.stSince ? (millis() - soc.stSince) / 60000 : 0;
    info(String("STEAM · ") + soc.stName, sb, icPad, soc.stGame, WHT, T("GRASZ TERAZ","PLAYING NOW"), GRN, mins ? String(mins / 60) + " H " + String(mins % 60) + " MIN" : String(""), GRY); return; }
  const char* st = soc.stState == 0 ? T("OFFLINE","OFFLINE") : soc.stState == 1 ? T("ONLINE","ONLINE") : soc.stState == 3 ? T("ZARAZ WRACAM","AWAY") : T("ONLINE","ONLINE");
  info("STEAM", sb, icPad, soc.stName, WHT, st, soc.stState ? GRN : GRY, T("NIE GRASZ","NOT PLAYING"), GRY); }
static void mPod() { if (!(X()["podRss"] | "")[0]) { needKey("PODCAST", T("MEDIA → PODCAST W PANELU","MEDIA → PODCAST IN PANEL")); return; } if (!soc.podOk) { needKey("PODCAST", T("CZYTAM KANAŁ RSS...","READING RSS...")); return; }
  info(soc.podShow, RGB{180,90,255}, icMic, T("NOWY ODCINEK","LATEST EPISODE"), WHT, soc.podTitle, CY, soc.podDate + (soc.podMin ? " · " + String(soc.podMin) + " MIN" : String("")), GRY); }
