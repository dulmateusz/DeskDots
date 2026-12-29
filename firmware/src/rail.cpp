// Odjazdy pociągów SKM / PKM / PolRegio z rozkładu GTFS (mkuran.pl/gtfs/polish_trains.zip – dane PKP PLK, licencja w pliku)
// Plik ma ~32 MB, ale pobieramy tylko potrzebne części ZIP-a (zapytania Range) i rozpakowujemy je strumieniowo (miniz z ROM).
// Rozkład dla wybranej stacji liczymy raz na dobę (dziś + jutro), potem odjazdy bierzemy z pamięci – bez sieci.
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <miniz.h>

static const char* GTFS_URL = "https://mkuran.pl/gtfs/polish_trains.zip";
struct RailDep { time_t t; char line[8]; char dest[32]; };
static RailDep* RD = nullptr; static int rdN = 0; static String rdStation; static long rdDay = 0;
static volatile int rState = 0; static String rWant;   // 0 nic, 1 trwa, 2 gotowe, 3 błąd

struct ZE { char name[24]; uint32_t off, comp; uint16_t method; };
#define ent (*ent_p)
static ZE PSVAR(ZE, [4], ent); static const char* NEED[] = {"stop_times.txt", "trips.txt", "calendar_dates.txt", "routes.txt"};

static int rangeGet(HTTPClient& h, WiFiClientSecure& sc, const String& range) {
  h.begin(sc, GTFS_URL); h.setTimeout(20000); h.addHeader("Range", "bytes=" + range); const char* hk[] = {"Content-Range"}; h.collectHeaders(hk, 1); return hGET(h, "Rozkład PKP"); }
static bool readN(WiFiClient* s, uint8_t* b, size_t n) { uint32_t t0 = millis(); size_t k = 0; while (k < n && millis() - t0 < 20000) { int a = s->available(); if (a <= 0) { if (!s->connected()) break; delay(2); continue; } int r = s->read(b + k, min((size_t)a, n - k)); if (r > 0) { k += r; t0 = millis(); } } return k == n; }
static uint32_t U32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t U16(const uint8_t* p) { return p[0] | p[1] << 8; }

static bool zipDir() {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); const int TL = 65536;
  int c = rangeGet(h, sc, "-" + String(TL)); if (c != 206) { h.end(); return false; }
  int len = h.getSize(); if (len <= 0 || len > TL) len = TL; uint8_t* b = (uint8_t*)ps_malloc(len); bool ok = readN(h.getStreamPtr(), b, len);
  String cr = h.header("Content-Range"); h.end(); uint32_t total = cr.substring(cr.indexOf('/') + 1).toInt(); if (!ok || !total) { free(b); return false; }
  int e = -1; for (int i = len - 22; i >= 0; i--) if (U32(b + i) == 0x06054b50) { e = i; break; } if (e < 0) { free(b); return false; }
  uint32_t cdOff = U32(b + e + 16), base = total - len; int n = U16(b + e + 10); for (auto& x : ent) x.comp = 0;
  if (cdOff < base) { free(b); return false; } int p = cdOff - base;
  for (int i = 0; i < n && p + 46 < len; i++) { if (U32(b + p) != 0x02014b50) break; int nl = U16(b + p + 28), el = U16(b + p + 30), cl = U16(b + p + 32);
    for (int k = 0; k < 4; k++) if (nl == (int)strlen(NEED[k]) && !memcmp(b + p + 46, NEED[k], nl)) { strcpy(ent[k].name, NEED[k]); ent[k].method = U16(b + p + 10); ent[k].comp = U32(b + p + 20); ent[k].off = U32(b + p + 42); }
    p += 46 + nl + el + cl; }
  free(b); for (auto& x : ent) if (!x.comp || x.method != 8) return false; return true; }

// strumieniowe rozpakowanie jednego pliku z ZIP-a, linia po linii
typedef void (*LineFn)(char** f, int nf, bool header);
static bool zipLines(const ZE& z, LineFn fn) {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12);
  if (rangeGet(h, sc, String(z.off) + "-" + String(z.off + 30 + 600 + z.comp)) != 206) { h.end(); return false; }
  WiFiClient* s = h.getStreamPtr(); uint8_t lh[30]; if (!readN(s, lh, 30) || U32(lh) != 0x04034b50) { h.end(); return false; }
  { int skip = U16(lh + 26) + U16(lh + 28); uint8_t tmp[64]; while (skip > 0) { int k = min(skip, 64); if (!readN(s, tmp, k)) { h.end(); return false; } skip -= k; } }
  tinfl_decompressor* d = (tinfl_decompressor*)ps_malloc(sizeof(tinfl_decompressor)); uint8_t* dict = (uint8_t*)ps_malloc(TINFL_LZ_DICT_SIZE); uint8_t* in = (uint8_t*)malloc(4096);
  char* line = (char*)ps_malloc(1024); int ll = 0; bool header = true, ok = true; tinfl_init(d);
  uint32_t left = z.comp; size_t inPos = 0, inLen = 0, outPos = 0; uint32_t t0 = millis();
  while (true) {
    if (inPos >= inLen && left) { int a = s->available(); if (a <= 0) { if (!s->connected() || millis() - t0 > 30000) { ok = false; break; } delay(1); continue; }
      int r = s->read(in, min((uint32_t)min(a, 4096), left)); if (r <= 0) continue; inLen = r; inPos = 0; left -= r; t0 = millis(); }
    size_t inSz = inLen - inPos, outSz = TINFL_LZ_DICT_SIZE - outPos;
    tinfl_status st = tinfl_decompress(d, in + inPos, &inSz, dict, dict + outPos, &outSz, left ? TINFL_FLAG_HAS_MORE_INPUT : 0);
    inPos += inSz;
    for (size_t i = 0; i < outSz; i++) { char c = dict[outPos + i];
      if (c == '\n') { line[ll] = 0; if (ll && line[ll - 1] == '\r') line[--ll] = 0; char* F[16]; int nf = 0; F[nf++] = line; for (int k = 0; k < ll && nf < 16; k++) if (line[k] == ',') { line[k] = 0; F[nf++] = line + k + 1; }
        if (ll) { if (header && (uint8_t)F[0][0] == 0xEF) F[0] += 3; fn(F, nf, header); header = false; } ll = 0; }
      else if (ll < 1023) line[ll++] = c; }
    outPos = (outPos + outSz) & (TINFL_LZ_DICT_SIZE - 1);
    if (st == TINFL_STATUS_DONE) break; if (st < 0) { ok = false; break; }
    if (st == TINFL_STATUS_NEEDS_MORE_INPUT && !left && inPos >= inLen) { ok = false; break; }
    if ((millis() & 0x3FF) == 0) delay(1); }
  free(d); free(dict); free(in); free(line); h.end(); return ok; }

// ---- przetwarzanie ----
struct M { char trip[40]; char route[20]; char svc[40]; char head[32]; int32_t sec; bool cont, ok; };
static M* MM = nullptr; static int mN = 0; static const int M_MAX = 6000;
static int cTrip, cStop, cDep, cPick, cRoute, cSvc, cHead, cDate, cExc, cShort; static String sid; static int lastM = -1;
static char lastTrip[40];
static int col(char** f, int nf, const char* n) { for (int i = 0; i < nf; i++) if (!strcmp(f[i], n)) return i; return -1; }
static void onStopTimes(char** f, int nf, bool h) {
  if (h) { cTrip = col(f, nf, "trip_id"); cStop = col(f, nf, "stop_id"); cDep = col(f, nf, "departure_time"); cPick = col(f, nf, "pickup_type"); lastM = -1; return; }
  if (cTrip < 0 || nf <= max(cStop, cDep)) return;
  if (lastM >= 0 && !strcmp(f[cTrip], lastTrip)) MM[lastM].cont = true; lastM = -1;      // pociąg jedzie dalej (to nie stacja końcowa)
  const char* s = f[cStop]; size_t L = sid.length();
  if (strncmp(s, sid.c_str(), L) || (s[L] && s[L] != '_')) return;
  if (cPick >= 0 && cPick < nf && f[cPick][0] == '1') return;   // nie zabiera pasażerów
  if (mN >= M_MAX) return; M& m = MM[mN]; memset(&m, 0, sizeof m); strlcpy(m.trip, f[cTrip], sizeof m.trip);
  const char* t = f[cDep]; m.sec = atoi(t) * 3600 + atoi(t + 3) * 60 + atoi(t + 6); strlcpy(lastTrip, m.trip, sizeof lastTrip); lastM = mN; mN++; }
static int cmpTrip(const void* a, const void* b) { return strcmp(((M*)a)->trip, ((M*)b)->trip); }
static M* findTrip(const char* t) { int lo = 0, hi = mN - 1; while (lo <= hi) { int mi = (lo + hi) / 2; int c = strcmp(MM[mi].trip, t); if (!c) { while (mi > 0 && !strcmp(MM[mi - 1].trip, t)) mi--; return &MM[mi]; } if (c < 0) lo = mi + 1; else hi = mi - 1; } return nullptr; }
static void onTrips(char** f, int nf, bool h) {
  if (h) { cTrip = col(f, nf, "trip_id"); cRoute = col(f, nf, "route_id"); cSvc = col(f, nf, "service_id"); cHead = col(f, nf, "trip_headsign"); return; }
  if (cTrip < 0 || nf <= max(cSvc, cHead)) return; M* m = findTrip(f[cTrip]); if (!m) return;
  for (; m < MM + mN && !strcmp(m->trip, f[cTrip]); m++) { strlcpy(m->route, f[cRoute], sizeof m->route); strlcpy(m->svc, f[cSvc], sizeof m->svc); strlcpy(m->head, f[cHead], sizeof m->head); } }
// usługi aktywne dziś (bit 1) i jutro (bit 2)
struct Svc { char id[40]; uint8_t on; }; static Svc* SV = nullptr; static int svN = 0; static char d0[9], d1[9];
static int cmpSvc(const void* a, const void* b) { return strcmp(((Svc*)a)->id, ((Svc*)b)->id); }
static Svc* findSvc(const char* s) { Svc k; strlcpy(k.id, s, sizeof k.id); return (Svc*)bsearch(&k, SV, svN, sizeof(Svc), cmpSvc); }
static void onCal(char** f, int nf, bool h) {
  if (h) { cDate = col(f, nf, "date"); cSvc = col(f, nf, "service_id"); cExc = col(f, nf, "exception_type"); return; }
  if (cDate < 0 || nf <= max(cSvc, cExc)) return; bool a = !strcmp(f[cDate], d0), b = !strcmp(f[cDate], d1); if (!a && !b) return;
  Svc* s = findSvc(f[cSvc]); if (!s) return; uint8_t bit = a ? 1 : 2; if (f[cExc][0] == '1') s->on |= bit; else s->on &= ~bit; }
struct Rt { char id[20]; char sh[8]; }; static Rt* RT = nullptr; static int rtN = 0;
static void onRoutes(char** f, int nf, bool h) {
  if (h) { cRoute = col(f, nf, "route_id"); cShort = col(f, nf, "route_short_name"); return; }
  if (cRoute < 0 || nf <= cShort) return; for (int i = 0; i < rtN; i++) if (!strcmp(RT[i].id, f[cRoute])) strlcpy(RT[i].sh, f[cShort], sizeof RT[i].sh); }

static void railJob(void*) {
  String err; time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt);
  struct tm a = lt; a.tm_hour = 0; a.tm_min = 0; a.tm_sec = 0; a.tm_isdst = -1; time_t mid0 = mktime(&a); a.tm_mday++; a.tm_isdst = -1; time_t mid1 = mktime(&a);
  strftime(d0, 9, "%Y%m%d", &lt); { struct tm b; localtime_r(&mid1, &b); strftime(d1, 9, "%Y%m%d", &b); }
  if (!MM) MM = (M*)ps_malloc(sizeof(M) * M_MAX); mN = 0;
  if (!zipDir()) err = "GTFS: brak katalogu ZIP";
  else if (!zipLines(ent[0], onStopTimes)) err = "GTFS: stop_times";
  else if (!mN) err = "Brak odjazdów z tej stacji";
  else { qsort(MM, mN, sizeof(M), cmpTrip);
    if (!zipLines(ent[1], onTrips)) err = "GTFS: trips";
    else { SV = (Svc*)ps_malloc(sizeof(Svc) * mN); svN = 0; RT = (Rt*)ps_malloc(sizeof(Rt) * 64); rtN = 0;
      for (int i = 0; i < mN; i++) { if (!MM[i].svc[0]) continue; bool f2 = false; for (int k = 0; k < svN && !f2; k++) f2 = !strcmp(SV[k].id, MM[i].svc); if (!f2) { strlcpy(SV[svN].id, MM[i].svc, 40); SV[svN].on = 0; svN++; }
        bool fr = false; for (int k = 0; k < rtN && !fr; k++) fr = !strcmp(RT[k].id, MM[i].route); if (!fr && rtN < 64) { strlcpy(RT[rtN].id, MM[i].route, 20); RT[rtN].sh[0] = 0; rtN++; } }
      qsort(SV, svN, sizeof(Svc), cmpSvc);
      if (!zipLines(ent[2], onCal)) err = "GTFS: calendar"; else zipLines(ent[3], onRoutes);
      if (!err.length()) { RailDep* out = (RailDep*)ps_malloc(sizeof(RailDep) * 700); int n = 0;
        for (int i = 0; i < mN && n < 700; i++) { M& m = MM[i]; if (!m.cont || !m.svc[0]) continue; Svc* s = findSvc(m.svc); if (!s) continue;
          for (int dd = 0; dd < 2 && n < 700; dd++) if (s->on & (1 << dd)) { RailDep& r = out[n++]; r.t = (dd ? mid1 : mid0) + m.sec; strlcpy(r.dest, m.head, sizeof r.dest);
            const char* sh = ""; for (int k = 0; k < rtN; k++) if (!strcmp(RT[k].id, m.route)) sh = RT[k].sh; strlcpy(r.line, *sh ? sh : "R", sizeof r.line); } }
        for (int i = 1; i < n; i++) { RailDep x = out[i]; int j = i - 1; while (j >= 0 && out[j].t > x.t) { out[j + 1] = out[j]; j--; } out[j + 1] = x; }
        RailDep* old = RD; RD = out; rdN = n; rdStation = rWant; rdDay = mid0 / 86400; if (old) free(old); }
      free(SV); SV = nullptr; free(RT); RT = nullptr; } }
  if (err.length()) Serial.println("[rail] " + err); else Serial.printf("[rail] %s: %d odjazdów\n", rWant.c_str(), rdN);
  rState = err.length() ? 3 : 2; }

// wywoływane z fetchDeps(): station = id stacji PLK (bez „R”)
bool railDeps(const String& station, Deps& out) {
  time_t now = time(nullptr); long day = 0; { struct tm lt; localtime_r(&now, &lt); lt.tm_hour = 0; lt.tm_min = 0; lt.tm_sec = 0; lt.tm_isdst = -1; day = mktime(&lt) / 86400; }
  static uint32_t lastTry = 0;
  if ((rdStation != station || rdDay != day) && rState != 1 && (!lastTry || millis() - lastTry > (rState == 3 ? 600000UL : 60000UL))) {
    lastTry = millis(); rWant = station; rState = 1; if (!netRun(railJob, "rail")) rState = 3; }
  if (rdStation != station || !RD) return false;
  out.n = 0; for (int i = 0; i < rdN && out.n < 12; i++) { if (RD[i].t < now - 30 || RD[i].t > now + 3 * 3600) continue;
    Dep& d = out.d[out.n++]; d.line = RD[i].line; d.dest = RD[i].dest; d.dest.toUpperCase(); d.at = RD[i].t; d.rt = false; }
  return true; }
bool railBusy() { return rState == 1; }
