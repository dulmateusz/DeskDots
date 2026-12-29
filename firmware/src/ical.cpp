// Kalendarze iCal (Google, Apple, Outlook…). Plik .ics czytamy strumieniowo w osobnym zadaniu (potrafi mieć kilka MB),
// zostają tylko wydarzenia, które mogą wypaść w najbliższych dniach. Obsługa: godziny i strefy (VTIMEZONE), wydarzenia
// całodniowe i kilkudniowe, powtarzanie (RRULE: dzień/tydzień/miesiąc/rok, INTERVAL, COUNT, UNTIL, BYDAY, BYMONTHDAY, BYSETPOS),
// wyjątki (EXDATE), przeniesione i odwołane wystąpienia (RECURRENCE-ID, STATUS). Treść wydarzeń nie jest zapisywana w pamięci flash.
#include "gfx.h"
#include "kal_ikony.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <algorithm>
#include <functional>

CalEv PSVAR(CalEv, [24], calEv); int calN = 0;                       // odliczanie: 120 dni (urodziny, rocznice, wyjazdy…)
CalItem* calIt = nullptr; int calItN = 0;            // kalendarz: wystąpienia na 32 dni, posortowane
CalSrc PSVAR(CalSrc, [CAL_MAX], calSrc); int calSrcN = 0; CalWho PSVAR(CalWho, [6], calWho); int calWhoN = 0; volatile bool calBusy = false; uint32_t calAt = 0;
static const int SPAN = 32, CDN = 120, RAWN = 400, ITN = 240;

static long dnum(int y, int m, int d) { if (m <= 2) { y--; m += 12; } return 365L * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 719469; }
static void civ(long z, int& y, int& m, int& d) { z += 719468; long e = z / 146097; unsigned o = z - e * 146097, yo = (o - o / 1460 + o / 36524 - o / 146096) / 365, q = o - (365 * yo + yo / 4 - yo / 100), p = (5 * q + 2) / 153; d = q - (153 * p + 2) / 5 + 1; m = p < 10 ? p + 3 : p - 9; y = yo + e * 400 + (m <= 2); }
static int wdOf(long dn) { return (dn + 4) % 7; }   // 0 = niedziela
static long dayOf(time_t s) { struct tm a; localtime_r(&s, &a); return dnum(a.tm_year + 1900, a.tm_mon + 1, a.tm_mday); }
static uint32_t hsh(const char* s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h ? h : 1; }

// ---------- czas: v = sekundy „na zegarze”, k: 0 data, 1 UTC, 2 strefa z pliku, 3 lokalny ----------
struct TV { int64_t v = 0; uint8_t k = 0; uint32_t tz = 0; };
struct Zn { uint32_t id = 0; int so = 0, dof = 0; int sm = 0, sn = 0, sw = 0, st = 0, dm = 0, dn = 0, dw = 0, dt = 0; bool dst = false; long sSeen = -1, dSeen = -1; };   // s* = zimowy, d* = letni
#define zn (*zn_p)
static Zn PSVAR(Zn, [12], zn); static int znN = 0; static uint32_t homeTz = 0;
static int64_t sw(int y, int m, int n, int w, int t) { if (n > 0) { long a = dnum(y, m, 1); return (int64_t)(a + (w - wdOf(a) + 7) % 7 + (n - 1) * 7) * 86400 + t; } long b = (m == 12 ? dnum(y + 1, 1, 1) : dnum(y, m + 1, 1)) - 1; return (int64_t)(b - (wdOf(b) - w + 7) % 7 + (n + 1) * 7) * 86400 + t; }
static time_t ep(const TV& a) {
  if (a.k == 1) return a.v; const Zn* z = nullptr; if (a.k == 2 && a.tz != homeTz) for (int i = 0; i < znN; i++) if (zn[i].id == a.tz) z = &zn[i];
  int y, m, d; civ(a.v / 86400, y, m, d); int s = a.v % 86400;
  if (!z) { struct tm q = {}; q.tm_year = y - 1900; q.tm_mon = m - 1; q.tm_mday = d; q.tm_hour = s / 3600; q.tm_min = s / 60 % 60; q.tm_sec = s % 60; q.tm_isdst = -1; return mktime(&q); }
  int off = z->so; if (z->dst) { int64_t A = sw(y, z->dm, z->dn, z->dw, z->dt), B = sw(y, z->sm, z->sn, z->sw, z->st); bool sum = A < B ? a.v >= A && a.v < B : !(a.v >= B && a.v < A); if (sum) off = z->dof; }
  return a.v - off; }

// ---------- zapamiętane wpisy z pliku ----------
struct Raw { uint32_t uid; char t[72], p[40]; TV s, e, rid; int32_t dur; uint8_t cal, freq, wm; int8_t nth, setp, mday; uint16_t mon; int16_t intv, cnt; int64_t until; bool untilDay, hasEnd, isEx, canc; int64_t ex[24]; uint8_t exN; };   // freq: 0 brak, 1 dzień, 2 tydzień, 3 miesiąc, 4 rok; ex: czas*2 + (1 gdy UTC)
static Raw* raw = nullptr; static int rawN = 0;
struct Cd { char t[72]; long dn; }; static Cd* cd = nullptr; static int cdN = 0;
static CalItem* buf[2] = {nullptr, nullptr}; static int bi = 0, outN = 0; static volatile bool rdy = false;
#define jS (*jS_p)
#define jW (*jW_p)
static String jEv; static String jUrl[CAL_MAX]; static int jN = 0; static CalSrc PSVAR(CalSrc, [CAL_MAX], jS); static CalWho PSVAR(CalWho, [6], jW); static int jWN = 0; static uint32_t lastKey = 0;

static String unesc(const char* s, bool first) {   // bez \n, emoji i podwójnych spacji
  String o; for (size_t i = 0; s[i]; i++) { uint8_t c = s[i]; if (c == '\\') { char n = s[++i]; if (!n) break; if (n == 'n' || n == 'N') { if (first) break; c = ' '; } else { if (first && n == ',') break; c = n; } }
    if (c >= 0xF0) { i += 3; if (strlen(s) <= i) break; continue; } if (c == 0xE2 || c == 0xEF || c == 0xE3) { if (!s[i + 1] || !s[i + 2]) break; uint8_t a = s[i + 1], b = s[i + 2]; i += 2; if (c == 0xE2 && a == 0x80 && (b == 0x93 || b == 0x94)) c = '-'; else if (c == 0xE2 && a == 0x80 && b == 0x99) c = '\''; else continue; }
    if (c == 0xC2 && (uint8_t)s[i + 1] == 0xA0) { i++; c = ' '; } if (c < 32 || c == '"') c = ' '; if (c == ' ' && (!o.length() || o[o.length() - 1] == ' ')) continue; o += (char)c; }
  o.trim(); return o; }
static void put(char* d, size_t n, const String& s) { size_t l = min(n - 1, (size_t)s.length()); while (l && l < s.length() && ((uint8_t)s[l] & 0xC0) == 0x80) l--; memcpy(d, s.c_str(), l); d[l] = 0; }
static String foldK(const String& in) {   // małe litery bez polskich znaków, znaki przestankowe → spacja (kropki, myślnik zostają)
  static const char* A[] = {"ą","ć","ę","ł","ń","ó","ś","ź","ż","Ą","Ć","Ę","Ł","Ń","Ó","Ś","Ź","Ż"}; static const char B[] = "acelnoszzacelnoszz"; String s = in; for (int i = 0; i < 18; i++) s.replace(A[i], String(B[i])); s.toLowerCase(); for (size_t i = 0; i < s.length(); i++) if (strchr("()[]/,;:!?+&", s[i])) s[i] = ' '; return s; }
uint8_t calIcon(const String& title) { String s = " " + foldK(title) + " "; s.replace(".", " "); for (int i = 1; i < KAL_N; i++) { const char* p = KAL[i].words; while (*p) { const char* e = strchr(p, '|'); if (!e) e = p + strlen(p); String w = " "; for (const char* q = p; q < e; q++) w += *q == '$' ? ' ' : *q; if (s.indexOf(w) >= 0) return i; p = *e ? e + 1 : e; } } return 0; }
const char* calIconId(int i) { return KAL[i >= 0 && i < KAL_N ? i : 0].id; }
void kIcon(int i, int cx, int cy, int k) { const char* p = KAL[i >= 0 && i < KAL_N ? i : 0].px; int x0 = cx - 11 * k / 2, y0 = cy - 11 * k / 2; for (int j = 0; j < 121; j++) if (p[j] != '.') rect(x0 + j % 11 * k, y0 + j / 11 * k, k, k, kalCol(p[j])); }

// „M: basen”, „MA: …”, „A+K: …”, „Ania, Kuba: …” → osoby (bity) i sam tytuł
static uint8_t people(String& title) { int c = title.indexOf(':'); if (c < 1 || c > 40 || c + 1 >= (int)title.length()) return 0; String h = title.substring(0, c); h.replace("+", ","); h.replace("&", ","); h.replace("/", ","); h = foldK(h); h.replace(" i ", " "); h.replace(" oraz ", " "); h.replace("-", " "); h += " "; uint8_t m = 0; bool any = false;
  while (h.length()) { int p = h.indexOf(' '); if (p < 0) break; String w = h.substring(0, p); h = h.substring(p + 1); if (!w.length()) continue; any = true; uint8_t f = 0; for (int i = 0; i < jWN; i++) if (foldK(jW[i].l) == w || (jW[i].n.length() && foldK(jW[i].n) == w)) f |= 1 << i;
    if (!f) { for (size_t k = 0; k < w.length(); k++) { int g = -1; for (int i = 0; i < jWN; i++) { String l = foldK(jW[i].l); if (l.length() == 1 && l[0] == w[k]) g = i; } if (g < 0 || (f & (1 << g))) return 0; f |= 1 << g; } }
    m |= f; }
  if (!any || !m) return 0; title = title.substring(c + 1); title.trim(); return m; }

// ---------- czytanie pliku ----------
static TV tval(const char* par, const char* v) { TV r; if (strlen(v) < 8) return r; auto n = [&](int a, int l) { int x = 0; for (int i = 0; i < l; i++) x = x * 10 + (v[a + i] - '0'); return x; }; r.v = (int64_t)dnum(n(0, 4), n(4, 2), n(6, 2)) * 86400;
  if (v[8] != 'T' || strlen(v) < 15) return r; r.v += n(9, 2) * 3600 + n(11, 2) * 60 + n(13, 2); if (v[15] == 'Z') { r.k = 1; return r; } const char* z = strstr(par, "TZID="); if (!z) { r.k = 3; return r; } z += 5; char b[64]; int i = 0; for (; *z && *z != ';' && *z != ':' && i < 63; z++) if (*z != '"') b[i++] = *z; b[i] = 0; r.k = 2; r.tz = hsh(b); return r; }
static int32_t durOf(const char* v) { int32_t s = 0; int n = 0; for (; *v; v++) { if (isdigit(*v)) n = n * 10 + *v - '0'; else { s += *v == 'W' ? n * 604800 : *v == 'D' ? n * 86400 : *v == 'H' ? n * 3600 : *v == 'M' ? n * 60 : *v == 'S' ? n : 0; n = 0; } } return s; }
static int wdc(const char* p) { static const char* D = "SUMOTUWETHFRSA"; for (int i = 0; i < 7; i++) if (p[0] == D[i * 2] && p[1] == D[i * 2 + 1]) return i; return -1; }
static bool rp(const char* v, const char* k, char* o, size_t n) { String s = String(";") + v + ";"; int a = s.indexOf(String(";") + k + "="); if (a < 0) return false; a += strlen(k) + 2; strlcpy(o, s.substring(a, s.indexOf(';', a)).c_str(), n); return true; }
static void rrule(Raw& r, const char* v) { char b[64]; if (!rp(v, "FREQ", b, 64)) return; r.freq = !strcmp(b, "DAILY") ? 1 : !strcmp(b, "WEEKLY") ? 2 : !strcmp(b, "MONTHLY") ? 3 : !strcmp(b, "YEARLY") ? 4 : 0;
  if (rp(v, "INTERVAL", b, 64)) r.intv = max(1, atoi(b)); if (rp(v, "COUNT", b, 64)) r.cnt = atoi(b); if (rp(v, "UNTIL", b, 64)) { TV u = tval("", b); r.until = u.v; r.untilDay = u.k == 0; }
  if (rp(v, "BYSETPOS", b, 64)) r.setp = atoi(b); if (rp(v, "BYMONTHDAY", b, 64)) r.mday = atoi(b); if (rp(v, "BYMONTH", b, 64)) for (char* p = strtok(b, ","); p; p = strtok(nullptr, ",")) r.mon |= 1 << atoi(p);
  if (rp(v, "BYDAY", b, 64)) { int n = 0; for (char* p = strtok(b, ","); p; p = strtok(nullptr, ",")) { int l = strlen(p); if (l < 2) continue; int w = wdc(p + l - 2); if (w >= 0) { r.wm |= 1 << w; n++; } if (l > 2) r.nth = atoi(p); } if (n == 1 && r.setp && !r.nth) r.nth = r.setp; } }
struct Rd { Raw r; bool ev = false, sub = false, seen = false, done = false; int tz = 0; Zn z; int zk = 0, zo = 0, zm = 0, zn_ = 0, zw = 0, zt = 0; long zd = 0; bool zr = false; uint8_t cal; int kept = 0, all = 0; long td; char name[48] = ""; };
static void lineIn(Rd& R, char* l) {
  if (!strncmp(l, "BEGIN:", 6)) { const char* w = l + 6; if (!strcmp(w, "VCALENDAR")) R.seen = true; else if (!strcmp(w, "VEVENT")) { R.ev = true; memset((void*)&R.r, 0, sizeof(Raw)); R.r.intv = 1; R.r.cal = R.cal; } else if (R.ev) R.sub = true; else if (!strcmp(w, "VTIMEZONE")) { R.tz = 1; R.z = Zn(); } else if (R.tz) { R.zk = !strcmp(w, "DAYLIGHT") ? 2 : 1; R.zr = false; R.zd = 0; R.zt = 0; } return; }
  if (!strncmp(l, "END:", 4)) { const char* w = l + 4; if (!strcmp(w, "VCALENDAR")) { R.done = true; return; }
    if (R.tz) { if (!strcmp(w, "VTIMEZONE")) { R.tz = 0; bool h = false; for (int i = 0; i < znN; i++) if (zn[i].id == R.z.id) h = true; if (!h && znN < 12) zn[znN++] = R.z; }
      else if (R.zk == 1 && R.zd >= R.z.sSeen) { R.z.sSeen = R.zd; R.z.so = R.zo; R.z.sm = R.zm; R.z.sn = R.zn_; R.z.sw = R.zw; R.z.st = R.zt; if (!R.zr) R.z.dst = false; } else if (R.zk == 2 && R.zd >= R.z.dSeen) { R.z.dSeen = R.zd; R.z.dof = R.zo; R.z.dm = R.zm; R.z.dn = R.zn_; R.z.dw = R.zw; R.z.dt = R.zt; R.z.dst = R.zr; } if (R.tz) R.zk = 0; return; }
    if (R.sub) { R.sub = false; return; } if (!R.ev || strcmp(w, "VEVENT")) return; R.ev = false; R.all++; Raw& r = R.r; if (!r.s.v) return; if (r.canc && !r.isEx) return; long a = r.s.v / 86400; if (!r.t[0]) strcpy(r.t, cfg.lang == "en" ? "No title" : "Bez nazwy");
    if (!r.hasEnd && !r.dur) r.dur = r.s.k ? 0 : 86400; long len = r.hasEnd ? (r.e.v - r.s.v) / 86400 + 1 : r.dur / 86400 + 1; bool keep;
    if (r.isEx) { long q = r.rid.v / 86400; keep = (a <= R.td + CDN && a + len >= R.td - 1) || (q <= R.td + CDN && q + len >= R.td - 1); } else if (!r.freq) keep = a <= R.td + CDN + 1 && a + len >= R.td - 1; else keep = a <= R.td + CDN + 1 && (!r.until || r.until / 86400 + len >= R.td - 1);
    if (keep && rawN < RAWN) { raw[rawN++] = r; R.kept++; } return; }
  char* v = nullptr; bool q = false; for (char* p = l; *p; p++) { if (*p == '"') q = !q; if (*p == ':' && !q) { v = p; break; } } if (!v) return; *v++ = 0; char* par = strchr(l, ';'); if (par) *par++ = 0; else par = (char*)"";
  if (R.tz) { if (!strcmp(l, "TZID")) R.z.id = hsh(v); else if (!strcmp(l, "TZOFFSETTO")) { int x = atoi(v + 1), s = (x / 100) * 3600 + (x % 100) * 60; if (strlen(v) > 5) s = (x / 10000) * 3600 + (x / 100 % 100) * 60; R.zo = v[0] == '-' ? -s : s; } else if (!strcmp(l, "DTSTART")) { TV t = tval("", v); R.zd = t.v / 86400; R.zt = t.v % 86400; }
    else if (!strcmp(l, "RRULE")) { Raw x; memset((void*)&x, 0, sizeof x); rrule(x, v); if (x.freq == 4 && x.nth && (!x.until || x.until / 86400 > R.td)) { R.zr = true; R.zn_ = x.nth; for (int i = 1; i < 13; i++) if (x.mon & (1 << i)) R.zm = i; for (int i = 0; i < 7; i++) if (x.wm & (1 << i)) R.zw = i; } } return; }
  if (!R.ev) { if (!strcmp(l, "X-WR-CALNAME")) put(R.name, sizeof R.name, unesc(v, false)); return; } if (R.sub) return; Raw& r = R.r;
  if (!strcmp(l, "SUMMARY")) put(r.t, sizeof r.t, unesc(v, false)); else if (!strcmp(l, "LOCATION")) { String p = unesc(v, true); if (p.startsWith("http")) p = p.indexOf("teams") > 0 ? "Teams" : p.indexOf("zoom") > 0 ? "Zoom" : p.indexOf("meet.google") > 0 ? "Google Meet" : "online"; put(r.p, sizeof r.p, p); }
  else if (!strcmp(l, "UID")) r.uid = hsh(v); else if (!strcmp(l, "DTSTART")) r.s = tval(par, v); else if (!strcmp(l, "DTEND")) { r.e = tval(par, v); r.hasEnd = true; } else if (!strcmp(l, "DURATION")) r.dur = durOf(v); else if (!strcmp(l, "RRULE")) rrule(r, v);
  else if (!strcmp(l, "EXDATE")) { for (char* p = strtok(v, ","); p; p = strtok(nullptr, ",")) { TV t = tval(par, p); if (t.v / 86400 < R.td - 40) continue; if (r.exN < 24) r.ex[r.exN++] = t.v * 2 + (t.k == 1); } } else if (!strcmp(l, "RECURRENCE-ID")) { r.rid = tval(par, v); r.isEx = true; } else if (!strcmp(l, "STATUS") && !strcmp(v, "CANCELLED")) r.canc = true; }

static size_t rdBytes = 0;
int calRead(std::function<int(uint8_t*, size_t)> rd, std::function<bool()> more, uint8_t cal, long td, String& name, bool& seen, bool& done) {   // zwraca liczbę zachowanych wpisów
  Rd* R = new Rd(); R->cal = cal; R->td = td; const int LN = 600; char* ln = (char*)malloc(LN); int n = 0; bool nl = false; const int BN = 4096; uint8_t* b = (uint8_t*)ps_malloc(BN); uint32_t t0 = millis(), lastD = t0; rdBytes = 0;
  auto flush = [&]() { ln[n] = 0; if (n) lineIn(*R, ln); n = 0; };
  while (!R->done && millis() - t0 < 240000UL && millis() - lastD < 20000UL) { int g = rd(b, BN); if (g <= 0) { if (!more()) break; delay(5); continue; } lastD = millis(); rdBytes += g;
    for (int i = 0; i < g; i++) { char c = b[i]; if (c == '\r') continue; if (nl) { nl = false; if (c == ' ' || c == '\t') continue; flush(); } if (c == '\n') { nl = true; continue; } if (n < LN - 1) ln[n++] = c; }
    delay(1); }
  if (n) flush(); int k = R->kept; name = R->name; seen = R->seen; done = R->done; free(ln); free(b); delete R; return k; }

// ---------- wystąpienia ----------
static bool hit(const Raw& r, long d0, long dn) {   // czy w dniu dn wypada powtórzenie
  int y, m, d, y0, m0, dd0; civ(dn, y, m, d); civ(d0, y0, m0, dd0); int w = wdOf(dn);
  auto nthOk = [&]() { if (!(r.wm & (1 << w))) return false; if (!r.nth) return true; if (r.nth > 0) return (d - 1) / 7 + 1 == r.nth; int dim = (m == 12 ? dnum(y + 1, 1, 1) : dnum(y, m + 1, 1)) - dnum(y, m, 1); return (dim - d) / 7 + 1 == -r.nth; };
  auto mdOk = [&]() { if (r.mday > 0) return d == r.mday; if (r.mday < 0) { int dim = (m == 12 ? dnum(y + 1, 1, 1) : dnum(y, m + 1, 1)) - dnum(y, m, 1); return d == dim + 1 + r.mday; } return d == dd0; };
  if (r.mon && !(r.mon & (1 << m))) return false;
  switch (r.freq) { case 1: return (dn - d0) % r.intv == 0 && (!r.wm || (r.wm & (1 << w)));
    case 2: { long a = d0 - (wdOf(d0) + 6) % 7, b = dn - (w + 6) % 7; return (b - a) / 7 % r.intv == 0 && (r.wm ? (r.wm & (1 << w)) != 0 : w == wdOf(d0)); }
    case 3: if (((y - y0) * 12 + m - m0) % r.intv) return false; return r.wm ? nthOk() : mdOk();
    case 4: if ((y - y0) % r.intv || (!r.mon && m != m0)) return false; return r.wm ? nthOk() : mdOk(); }
  return false; }
static void emit(const Raw& r, const TV& s, int32_t dur, long td, bool cdOk) {
  time_t a = ep(s), b = a + dur; long d0, d1; if (s.k == 0) { d0 = s.v / 86400; d1 = d0 + max(1, (int)(dur / 86400)) - 1; } else { d0 = dayOf(a); d1 = max(d0, dayOf(dur ? b - 1 : b)); } if (d1 < td) return;
  if (cdOk && d0 >= td && d0 <= td + CDN && cdN < 80) { strcpy(cd[cdN].t, r.t); cd[cdN++].dn = d0; }
  if (d0 > td + SPAN || outN >= ITN) return; { static uint8_t yl = 0; if (++yl % 4 == 0) delay(1); } CalItem& o = buf[bi][outN]; String t = r.t; o.who = people(t); put(o.t, sizeof o.t, t); strlcpy(o.p, r.p, sizeof o.p); o.s = a; o.e = b; o.d0 = d0; o.d1 = d1; o.all = s.k == 0; o.cal = r.cal; o.ic = calIcon(t); o.han = foldK(t).startsWith("niedziela handlowa"); outN++; }
void calExpand(long td) { outN = cdN = 0;
  for (int i = 0; i < rawN; i++) { if (i % 16 == 15) delay(1); const Raw& r = raw[i]; if (r.canc) continue; int32_t dur = r.hasEnd ? (r.s.k ? ep(r.e) - ep(r.s) : r.e.v - r.s.v) : r.dur; if (dur < 0) dur = 0;
    if (!r.freq || r.isEx) { emit(r, r.s, dur, td, !r.isEx); continue; }
    long d0 = r.s.v / 86400, from = max(d0, td - 1 - dur / 86400), lim = td + (r.freq == 4 ? CDN : SPAN); int c = 0; if (r.cnt) from = d0;
    for (long dn = from; dn <= lim; dn++) { if (dn != d0 && !hit(r, d0, dn)) continue; if (r.cnt && ++c > r.cnt) break; TV s = r.s; s.v = (int64_t)dn * 86400 + r.s.v % 86400; if (r.until && (r.untilDay || !s.k ? dn > r.until / 86400 : ep(s) > r.until)) break; if (dn < td - 1 - dur / 86400) continue;
      bool skip = false; time_t e = 0; for (int k = 0; k < r.exN; k++) { if (r.ex[k] & 1) { if (!e) e = ep(s); if (r.ex[k] / 2 == e) skip = true; } else if (r.ex[k] / 2 == s.v || (r.ex[k] / 2 % 86400 == 0 && r.ex[k] / 2 / 86400 == dn)) skip = true; }
      if (!skip && r.uid) for (int k = 0; k < rawN; k++) if (raw[k].isEx && raw[k].uid == r.uid && raw[k].cal == r.cal) { const TV& q = raw[k].rid; if (q.k == s.k && q.k != 1 ? q.v == s.v : ep(q) == ep(s)) { skip = true; break; } }
      if (!skip) emit(r, s, dur, td, r.freq == 4); } }
  { JsonDocument d; deserializeJson(d, jEv); int ty, tm, td2; civ(td, ty, tm, td2); for (JsonObject e : d.as<JsonArray>()) { const char* ds = e["d"] | ""; String nm = e["n"] | ""; if (strlen(ds) < 10 || !nm.length()) continue; int y = atoi(ds), m = atoi(ds + 5), dd = atoi(ds + 8); bool yr = e["y"] | false; const char* k = e["k"] | "event";   // wydarzenia wpisane ręcznie w panelu
      for (int q = 0; q < (yr ? 2 : 1); q++) { static Raw (&r) = psNew<Raw>(); memset((void*)&r, 0, sizeof r); int yy = yr ? ty + q : y; String t = nm; if (yr && y > 1900 && yy > y && !strcmp(k, "bday")) t += " · " + String(yy - y); put(r.t, sizeof r.t, t); r.cal = 0; TV s; s.v = (int64_t)dnum(yy, m, dd) * 86400; int was = outN; emit(r, s, 86400, td, false); if (outN > was && !buf[bi][was].ic) buf[bi][was].ic = calIcon(!strcmp(k, "bday") ? "urodziny" : !strcmp(k, "anniv") ? "rocznica" : !strcmp(k, "trip") ? "wyjazd" : ""); } } }
  CalItem* B = buf[bi]; std::sort(B, B + outN, [](const CalItem& a, const CalItem& b) { if (a.d0 != b.d0) return a.d0 < b.d0; if (a.all != b.all) return a.all; if (a.s != b.s) return a.s < b.s; return strcmp(a.t, b.t) < 0; });
  int n = 0; for (int i = 0; i < outN; i++) { bool drop = false; for (int j = n - 1; j >= 0 && !drop; j--) { if (strcmp(B[j].t, B[i].t) || B[j].all != B[i].all || B[j].who != B[i].who) continue; if (!B[i].all) drop = B[j].s == B[i].s; else if (B[i].d0 <= B[j].d1 + 1) { B[j].d1 = max(B[j].d1, B[i].d1); drop = true; } } if (!drop) { if (n != i) B[n] = B[i]; n++; } }   // to samo w dwóch kalendarzach; całodniowe dzień po dniu → jedno „do …”
  outN = n; }
bool calAlloc() { if (!raw) raw = (Raw*)ps_malloc(sizeof(Raw) * RAWN); if (!cd) cd = (Cd*)ps_malloc(sizeof(Cd) * 80); for (auto& b : buf) if (!b) b = (CalItem*)ps_malloc(sizeof(CalItem) * ITN); return raw && cd && buf[0] && buf[1]; }
#ifdef CAL_TEST
void calTest(Stream& s, long td, const char* who) { calAlloc(); homeTz = hsh(cfg.tzName.c_str()); jWN = 0; for (const char* p = who; *p; p++) jW[jWN++].l = String(*p); rawN = znN = 0; String nm; bool a, b; int k = calRead([&](uint8_t* p, size_t n) { int a = s.available(); return a > 0 ? (int)s.readBytes((char*)p, min((size_t)a, n)) : 0; }, [] { return false; }, 0, td, nm, a, b); calExpand(td); Serial.printf("[CAL] %s wpisy %d wystapienia %d odliczanie %d ok %d%d\n", nm.c_str(), k, outN, cdN, a, b); calIt = buf[bi]; calItN = outN; }
#endif

static long tagD[CAL_MAX];   // plik bez zmian (ETag) nie jest pobierany drugi raz tego samego dnia
static void job(void*) {
  long td = dayOf(time(nullptr)); homeTz = hsh(cfg.tzName.c_str()); znN = 0;
  for (int i = 0; i < jN; i++) { CalSrc& S = jS[i]; if (jUrl[i] == "!") { int n = 0; for (int q = 0; q < rawN; q++) if (raw[q].cal != i) { if (n != q) raw[n] = raw[q]; n++; } rawN = n; S.ok = true; S.n = 0; S.code = 0; S.err = "off"; continue; } int had = 0, keep0 = rawN; for (int k = 0; k < rawN; k++) if (raw[k].cal == i) had++; WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); String u = jUrl[i]; bool ok = u.startsWith("https") ? h.begin(sc, u) : h.begin(u); S.err = ""; S.code = 0; uint32_t c0 = millis(); static String tag[CAL_MAX], tagU[CAL_MAX]; if (tagU[i] != u || tagD[i] != td || !had) tag[i] = ""; bool same = false; bool seen = false, done = false; int k = 0;
    if (ok) { h.setUserAgent("DeskDots/1.0"); h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); h.setTimeout(15000); const char* HK[] = {"ETag"}; h.useHTTP10(true); h.collectHeaders(HK, 1); if (tag[i].length()) h.addHeader("If-None-Match", tag[i]); S.code = h.GET(); if (S.code != 304) devNetResult("Kalendarz", S.code); if (S.code == 304) { same = true; S.code = 200; } else if (S.code == 200) { String nt = h.header("ETag"); WiFiClient* st = h.getStreamPtr(); String nm; k = calRead([&](uint8_t* p, size_t n) { int a = st->available(); return a > 0 ? st->read(p, min((size_t)a, n)) : 0; }, [&]() { return (bool)st->connected(); }, i, td, nm, seen, done); if (nm.length()) S.name = nm; tag[i] = done ? nt : String(""); tagU[i] = u; tagD[i] = td; S.kb = rdBytes / 1024; S.sec = (millis() - c0) / 1000; } } h.end(); if (same) { S.ok = true; S.n = had; S.at = time(nullptr); continue; }
    S.ok = done; if (done) { int n = 0; for (int q = 0; q < rawN; q++) if (raw[q].cal != i || q >= keep0) { if (n != q) raw[n] = raw[q]; n++; } rawN = n; S.n = k; S.at = time(nullptr); }   // udało się: stare wpisy tego kalendarza znikają
    else { rawN = keep0; S.n = had; S.err = !ok ? "url" : S.code != 200 ? "http" : !seen ? "ical" : "cut"; } }
  { int n = 0; for (int q = 0; q < rawN; q++) if (raw[q].cal < jN) { if (n != q) raw[n] = raw[q]; n++; } rawN = n; }
  calExpand(td); rdy = true; }

// ---------- odliczanie (ekrany „Odliczanie”) ----------
static char kindOf(String s) { s = foldK(s); if (s.indexOf("urodzin") >= 0 || s.indexOf("birthday") >= 0 || s.startsWith("u ")) return 'b'; if (s.indexOf("rocznic") >= 0 || s.indexOf("annivers") >= 0) return 'a';
  if (s.indexOf("wakacje") >= 0 || s.indexOf("urlop") >= 0 || s.indexOf("wyjazd") >= 0 || s.indexOf("trip") >= 0 || s.startsWith("w ")) return 't'; return 'e'; }
static void add(const String& n, long dn, char k, JsonDocument& ov) { for (int i = 0; i < calN; i++) if (calEv[i].dn == dn && calEv[i].o == n) return;
  if (calN == 24 && dn >= calEv[23].dn) return; int i = calN < 24 ? calN++ : 23; calEv[i] = {n, dn, k, n, false};
  time_t s = (time_t)dn * 86400 + 43200; struct tm a; gmtime_r(&s, &a); char b[11]; strftime(b, sizeof b, "%Y-%m-%d", &a); JsonObject o = ov[n + "|" + b]; if (o.isNull()) o = ov[n + "|*"];   /* „*” = wszystkie terminy o tej nazwie */   // poprawki z panelu: nazwa, rodzaj, ukrycie
  if (!o.isNull()) { String nn = o["n"] | ""; nn.toUpperCase(); if (nn.length()) calEv[i].n = nn; const char* kk = o["k"] | ""; if (*kk) calEv[i].k = kk[0]; calEv[i].hid = o["h"] | false; }
  for (int j = i; j > 0 && calEv[j].dn < calEv[j - 1].dn; j--) { CalEv t = calEv[j]; calEv[j] = calEv[j - 1]; calEv[j - 1] = t; } }
static void countdown(JsonDocument& x) { calN = 0; if (!(x["cdCal"] | true)) return;   /* odliczanie wydarzeń z kalendarzy wyłączone w panelu */ JsonDocument ov; deserializeJson(ov, String(x["calOv"] | "{}"));
  String raw0 = x["calOnly"] | ""; for (int i = 0; i < cdN; i++) { String n = cd[i].t, f = foldK(n); if (raw0.length()) { bool hit = false; String o = raw0 + ","; while (o.length()) { int p = o.indexOf(','); String w = foldK(o.substring(0, p)); w.trim(); o = o.substring(p + 1); if (w.length() && f.indexOf(w) >= 0) hit = true; } if (!hit) continue; }
    char k = kindOf(n); if (n.length() > 2 && n[1] == ':') n = n.substring(2); n.trim(); n.toUpperCase(); add(n, cd[i].dn, k, ov); } }

void calForce() { lastKey = 0; }
static RGB hexC(const char* s, RGB d) { if (!s || *s != '#' || strlen(s) < 7) return d; long v = strtol(s + 1, nullptr, 16); return RGB{(uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v}; }
void calLoop() {
  static uint32_t rev = 0xFFFFFFFF, last = 0, key = 0; static long day = 0; static JsonDocument x; static int bad = 0;
  if (rev != cfgRev) { rev = cfgRev; x.clear(); deserializeJson(x, cfg.extra); String k = String((const char*)(x["icals"] | "")) + "|" + String((const char*)(x["calWho"] | "")) + cfg.tzName + cfg.events; key = hsh(k.c_str());
    static const RGB DC[6] = {CY, RGB{255,110,180}, GRN, YEL, RGB{190,120,255}, RGB{255,140,20}}; JsonDocument w; deserializeJson(w, String((const char*)(x["calWho"] | "[{\"l\":\"M\"},{\"l\":\"A\"},{\"l\":\"K\"}]"))); calWhoN = 0;
    for (JsonObject o : w.as<JsonArray>()) { String l = o["l"] | ""; l.trim(); if (!l.length() || calWhoN >= 6) continue; CalWho& q = calWho[calWhoN]; q.l = l; q.n = String((const char*)(o["n"] | "")); q.n.trim(); RGB c = hexC(o["c"] | "", DC[calWhoN]); q.r = c.r; q.g = c.g; q.b = c.b; calWhoN++; } countdown(x); }
  if (rdy) { rdy = false; calIt = buf[bi]; calItN = outN; bi ^= 1; for (int i = 0; i < jN; i++) calSrc[i] = jS[i]; calSrcN = jN; countdown(x); last = millis(); calAt = time(nullptr); bad = 0; for (int i = 0; i < jN; i++) if (!jS[i].ok) bad = 1; calBusy = false; }
  if (millis() < 45000UL) return;   // po starcie najpierw pogoda i UniFi, kalendarz na końcu
  if (calBusy || !ts.synced || WiFi.status() != WL_CONNECTED) return; String all = x["icals"] | "";
  if (!all.length() && cfg.events.length() < 5) { if (calSrcN || calItN) { calSrcN = calItN = calN = cdN = rawN = 0; } lastKey = key; return; }
  long td = dayOf(time(nullptr)); uint32_t gap = bad ? 180000UL : 900000UL; if (lastKey == key && td == day && last && millis() - last < gap) return;   // co 15 min, po błędzie co 3 min, o północy i po zmianie ustawień
  if (!calAlloc()) return; if (calSrcN == 0) rawN = 0; static String prev; String L[CAL_MAX]; int n = 0; String s = all + "|"; while (s.length() && n < CAL_MAX) { int p = s.indexOf('|'); String u = s.substring(0, p); u.trim(); s = s.substring(p + 1); if (u.startsWith("!")) { L[n++] = "!"; continue; } if (u.startsWith("webcals:")) u = "https:" + u.substring(8); else if (u.startsWith("webcal:")) u = "https:" + u.substring(7); if (u.length()) L[n++] = u; }
  if (prev != all) { rawN = 0; prev = all; for (auto& q : jS) q = CalSrc(); } jEv = cfg.events; jN = n; for (int i = 0; i < n; i++) jUrl[i] = L[i]; jWN = calWhoN; for (int i = 0; i < calWhoN; i++) jW[i] = calWho[i];
  lastKey = key; day = td; calBusy = true; if (!netRun(job, "ical", 2)) { calBusy = false; last = millis(); bad = 1; } }
