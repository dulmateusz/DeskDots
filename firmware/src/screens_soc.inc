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
// nagłówek w kilku wierszach, wyśrodkowany w pionie; za długi przechodzi na mniejszą czcionkę
static void headline(const String& s) {
  String L[7]; int n = 0, w = W - 8; bool big = !one(); auto wid = [&](const String& q) { return big ? tw(q, 1) : tw3(q); }; int mx = big ? 4 : 6;
  for (int pass = 0; pass < 2; pass++) { n = 0; String ln; int a = 0, len = s.length(); bool over_ = false; while (a < len) { int b = s.indexOf(' ', a); if (b < 0) b = len; String wd = s.substring(a, b), z = ln.length() ? ln + " " + wd : wd; if (wid(z) > w && ln.length()) { if (n < mx) L[n++] = ln; else over_ = true; ln = wd; } else ln = z; a = b + 1; } if (ln.length()) { if (n < mx) L[n++] = ln; else over_ = true; } if (!over_ || !big) break; big = false; mx = 6; }
  int st = big ? 11 : 8, y = 12 + (47 - (n * st - (big ? 4 : 2))) / 2; for (int j = 0; j < n; j++) { if (big) text(L[j], 4, y + j * st, 1, WHT); else text3(L[j], 4, y + j * st, WHT); } }
// źródła wybrane dla tego ekranu (bez wyboru: wszystkie), które mają już nagłówki; 0 = ekran pokazał, czego brakuje
static int newsSel(int* S) { if (!newsN) { needKey("RSS", T("DODAJ ŹRÓDŁO W INTEGRACJACH","ADD A SOURCE IN INTEGRATIONS")); return 0; } int sn = 0; const char* er = ""; JsonArrayConst z = X()["scrP"][curKey]["z"].as<JsonArrayConst>();
  for (int i = 0; i < newsN; i++) { bool on = !z.size(); for (JsonVariantConst v : z) on |= news[i].url == (v | ""); if (!on) continue; if (news[i].ok && news[i].n) S[sn++] = i; else if (news[i].err.length()) er = news[i].err.c_str(); }
  if (!sn) needKey("RSS", er[0] ? er : T("CZYTAM WIADOMOŚCI...","READING NEWS...")); return sn; }
static void mNews();
// kolejne pozycje w czasie jednego pokazania ekranu: n pozycji po ms; następne pokazanie zaczyna od dalszych albo znów od najnowszych (nwNew)
// ustawienie tej pozycji w pętli (scrP), a bez niego wspólne
static int nwVal(const String& key, const char* own, const char* com, int def, int lo, int hi) { int v = X()["scrP"][key][own] | 0; if (v <= 0) v = X()[com] | def; return constrain(v, lo, hi); }
static int nwRun(uint32_t ms, int n, int& show) { static struct { uint32_t h, la, t0; uint16_t i; } K[8]; uint32_t hk = 5381; for (char c : curKey) hk = hk * 33 + c; int e = 0; for (int i = 0; i < 8; i++) { if (K[i].h == hk) { e = i; break; } if (K[i].la < K[e].la) e = i; } auto& c = K[e]; if (c.h != hk) c = {hk, 0, t, 0};
  if (c.la && t - c.la > 600) { c.i++; c.t0 = t; } else if (!c.la) c.t0 = t; c.la = t | 1; n = max(1, n); int k = (t - c.t0) / ms; show = c.i + k / n; return k % n; }   // które to pokazanie ekranu i która pozycja w nim; dłużej wyświetlany ekran przechodzi do następnego pokazania
// ile trwa ekran wiadomości w pętli; pozostałe ekrany mają wspólny czas
static uint32_t scrMs(const Screen* s, const String& key) { uint32_t d = max(1, (int)cfg.dur) * 1000UL; bool a = !strcmp(s->id, "m_news"), b = !strcmp(s->id, "m_newsl"); if ((!a && !b) || !newsN) return d; int sn = 0, tot = 0; const int nr = nwVal(key,"n","nwN",3,1,5); JsonArrayConst z = X()["scrP"][key]["z"].as<JsonArrayConst>(); for (int i = 0; i < newsN; i++) { bool on = !z.size(); for (JsonVariantConst v : z) on |= news[i].url == (v | ""); if (on && news[i].ok && news[i].n) { sn++; tot += min((int)news[i].n, nr); } } if (!sn) return d;
  return a ? tot * nwVal(key,"s","nwS",5,2,30) * 1000UL : ((X()["nwLa"] | true) ? sn : 1) * nwVal(key,"s","nwLs",10,3,60) * 1000UL; }
// lista: cztery nagłówki naraz, każdy w dwóch wierszach; kilka źródeł – kolejne strony
static void mNewsL() { int S[NEWS_MAX], sn = newsSel(S); if (!sn) return; if (one()) { mNews(); return; } const bool la = X()["nwLa"] | true; int sh; const int k0 = nwRun(nwVal(curKey,"s","nwLs",10,3,60) * 1000UL, la ? sn : 1, sh), sc = la ? k0 : sh % sn, rm = sn > 1 && W > 128 ? 5 : 0; const NewsSrc& q = news[S[sc]];   // rm: miejsce na kropki źródeł
  text3L(q.name.length() ? q.name : q.show, W - 30 - rm, 3, 2, AMB); String hh = pad2(now.tm_hour) + ":" + pad2(now.tm_min); text3(hh, W - 3 - rm - tw3(hh), 2, GRY); int x0 = 27, w = W - x0 - 3 - rm;
  for (int i = 0; i < min(4, q.n); i++) { int y = 10 + i * 14; if (!(i % 2)) rect(0, y - 1, W, 14, RGB{14,14,18}); text3(q.h[i], 3, y + 3, i ? RGB{170,170,178} : CY); const String& s = q.t[i]; if (tw3(s) <= w) { text3(s, x0, y + 3, WHT); continue; }
    int p = -1; for (int k = s.indexOf(' '); k >= 0; k = s.indexOf(' ', k + 1)) { if (tw3(s.substring(0, k)) > w) break; p = k; } if (p < 0) { text3L(s, w, x0, y + 3, WHT); continue; } text3(s.substring(0, p), x0, y, WHT); text3L(s.substring(p + 1), w, x0, y + 7, WHT); } pgDots(sn, sc, 62); }
// wiadomości RSS: źródło, godzina i cały nagłówek; przy każdym pokazaniu następny, na zmianę ze źródeł wybranych dla tego ekranu
static void mNews() { int S[NEWS_MAX], sn = newsSel(S); if (!sn) return;
  // w jednym pokazaniu: tyle samo wiadomości z każdego źródła; „źródło po źródle” albo „na zmianę” (pierwsza z każdego, potem druga…); następne pokazanie bierze kolejne wiadomości
  const int nr = nwVal(curKey,"n","nwN",3,1,5); int tot = 0, len = 0, sh, si = 0, at = 0; for (int i = 0; i < sn; i++) { int l = min((int)news[S[i]].n, nr); tot += l; len = max(len, l); } if (!tot) return; int j = nwRun(nwVal(curKey,"s","nwS",5,2,30) * 1000UL, tot, sh);
  if (!strcmp(X()["nwOrd"] | "mix", "src")) { for (;; si++) { len = min((int)news[S[si]].n, nr); if (j < len) break; j -= len; } at = j; }
  else for (bool hit = false; !hit; at += !hit) for (int i = 0; i < sn; i++) if (at < min((int)news[S[i]].n, nr) && j-- == 0) { si = i; hit = true; break; }
  const int k = ((X()["nwNew"] | false ? 0 : sh * nr) + at) % news[S[si]].n;
  const NewsSrc& q = news[S[si]]; const String& nm = q.name.length() ? q.name : q.show;
  { int rm = sn > 1 && W > 128 ? 5 : 0; text3L(nm, W - 34 - rm, 4, 3, AMB); text3(q.h[k], W - 4 - rm - tw3(q.h[k]), 3, WHT); } if (!one() && len > 1) for (int j = 0; j < len; j++) rect(4 + j * 7, 61, 5, 1, j == at ? AMB : RGB{52,52,60});   // kreski na dole: która wiadomość
  headline(q.t[k]); if (!one()) pgDots(sn, si, 1); }   // kropki po prawej: ile źródeł i które teraz
static void mPod() { if (!(X()["podRss"] | "")[0]) { needKey("PODCAST", T("MEDIA → PODCAST W PANELU","MEDIA → PODCAST IN PANEL")); return; } if (!soc.podOk) { needKey("PODCAST", soc.podErr.length() ? soc.podErr.c_str() : T("CZYTAM KANAŁ RSS...","READING RSS...")); return; }
  String d = soc.podDate; { static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec"; if (d.length() >= 6) { const char* q = strstr(M, d.substring(3, 6).c_str()); if (q) d = String(d.toInt()) + "." + pad2((q - M) / 3 + 1); } } if (soc.podMin) d += " · " + String(soc.podMin) + " MIN";
  const RGB C{190,110,255}; if (one()) { text3L(soc.podShow, 60, 2, 3, C); headline(soc.podTitle); return; } rect(6, 1, 3, 5, C); rect(4, 3, 1, 3, C); rect(10, 3, 1, 3, C); rect(5, 6, 5, 1, C); rect(7, 7, 1, 2, C); text3L(soc.podShow, W - 24 - tw3(d), 15, 3, C); text3(d, W - 4 - tw3(d), 3, WHT); headline(soc.podTitle); }
