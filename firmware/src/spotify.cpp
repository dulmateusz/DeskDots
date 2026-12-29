// Spotify „teraz gra”: logowanie PKCE (bez sekretu aplikacji), token odświeżany sam, okładka 64×64 dekodowana przez TJpgDec z ROM.
// Spotify nie pozwala na adres http://deskdots.local jako powrót z logowania, więc używamy http://127.0.0.1:8888/callback:
// po zalogowaniu przeglądarka pokaże błąd strony – wystarczy skopiować adres z paska do panelu.
#include "app.h"
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "rom/tjpgd.h"

Spot PSVAR(Spot, , spot);
// pobieranie działa w osobnym zadaniu i wypełnia nx; pętla główna podmienia dane, więc obraz się nie zacina
#define nx (*nx_p)
static Spot PSVAR(Spot, , nx); static volatile bool rdy = false, busyJ = false; static bool nxArt = false; static volatile bool wantNx = false;
static const char* REDIR = "http://127.0.0.1:8888/callback";
static String cid, verifier, accTok, refresh; static uint32_t accUntil = 0; static String lastImg;

static void loadCreds() { Preferences p; p.begin("sp", true); cid = p.getString("cid", ""); refresh = p.getString("rt", ""); verifier = p.getString("v", ""); p.end(); }
static void saveCreds() { Preferences p; p.begin("sp", false); p.putString("cid", cid); p.putString("rt", refresh); p.putString("v", verifier); p.end(); }
bool spotLinked() { if (!cid.length()) loadCreds(); return refresh.length() > 0; }
// SHA-256 (do PKCE) – mała własna implementacja
static void sha256(const uint8_t* msg, size_t len, uint8_t out[32]) {
  static const uint32_t K[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t H[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  size_t total = ((len + 9 + 63) / 64) * 64; uint8_t* m = (uint8_t*)calloc(total, 1); memcpy(m, msg, len); m[len] = 0x80; uint64_t bits = (uint64_t)len * 8;
  for (int i = 0; i < 8; i++) m[total - 1 - i] = bits >> (8 * i);
  auto R = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
  for (size_t o = 0; o < total; o += 64) { uint32_t w[64]; for (int i = 0; i < 16; i++) w[i] = m[o + i * 4] << 24 | m[o + i * 4 + 1] << 16 | m[o + i * 4 + 2] << 8 | m[o + i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (R(w[i - 15], 7) ^ R(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (R(w[i - 2], 17) ^ R(w[i - 2], 19) ^ (w[i - 2] >> 10));
    uint32_t a = H[0], b = H[1], c = H[2], d = H[3], e = H[4], f = H[5], g = H[6], h = H[7];
    for (int i = 0; i < 64; i++) { uint32_t t1 = h + (R(e, 6) ^ R(e, 11) ^ R(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i], t2 = (R(a, 2) ^ R(a, 13) ^ R(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
      h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2; }
    H[0] += a; H[1] += b; H[2] += c; H[3] += d; H[4] += e; H[5] += f; H[6] += g; H[7] += h; }
  free(m); for (int i = 0; i < 8; i++) { out[i * 4] = H[i] >> 24; out[i * 4 + 1] = H[i] >> 16; out[i * 4 + 2] = H[i] >> 8; out[i * 4 + 3] = H[i]; } }
static String b64url(const uint8_t* d, size_t n) { const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"; String s;
  for (size_t i = 0; i < n; i += 3) { uint32_t v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    s += A[v >> 18 & 63]; s += A[v >> 12 & 63]; if (i + 1 < n) s += A[v >> 6 & 63]; if (i + 2 < n) s += A[v & 63]; } return s; }
static String urlE(const String& s) { String o; const char* h = "0123456789ABCDEF"; for (size_t i = 0; i < s.length(); i++) { uint8_t c = s[i];
  if (isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~') o += (char)c; else { o += '%'; o += h[c >> 4]; o += h[c & 15]; } } return o; }

String spotStart(const String& clientId) {   // zwraca adres logowania do Spotify
  cid = clientId; cid.trim(); const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~"; verifier = "";
  for (int i = 0; i < 64; i++) verifier += A[esp_random() % 66];
  uint8_t h[32]; sha256((const uint8_t*)verifier.c_str(), verifier.length(), h); saveCreds();
  return "https://accounts.spotify.com/authorize?client_id=" + urlE(cid) + "&response_type=code&redirect_uri=" + urlE(REDIR) +
    "&code_challenge_method=S256&code_challenge=" + b64url(h, 32) + "&scope=" + urlE("user-read-currently-playing user-read-playback-state"); }

static void poll(); static String pend; static volatile bool pendB = false;   // wymiana kodu na token – w pętli głównej, nie w serwerze WWW
static volatile bool credW = false;   // zapis do pamięci flash robi pętla główna (zadanie w tle ma stos w PSRAM i nie może)
static bool tokenReq(const String& body) {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://accounts.spotify.com/api/token"); h.addHeader("Content-Type", "application/x-www-form-urlencoded"); h.setTimeout(10000);
  h.useHTTP10(true); int c = h.POST(body); bool ok = false;
  if (c == 200) { JsonDocument d; if (!hJson(h, d)) { accTok = d["access_token"] | ""; String r = d["refresh_token"] | ""; if (r.length()) refresh = r;
      accUntil = millis() + ((int)(d["expires_in"] | 3600) - 60) * 1000UL; ok = accTok.length() > 0; if (ok) credW = true; } }
  else { JsonDocument e; String m; if (c > 0 && !hJson(h, e)) m = e["error_description"] | (const char*)(e["error"] | "");
    nx.err = c < 0 ? String("CONN") : m.length() ? m : "HTTP " + String(c); devLog(2, "Spotify", "Logowanie: " + nx.err); if (c == 400) { refresh = ""; credW = true; } }   // unieważniony – trzeba się zalogować ponownie
  h.end(); return ok; }
bool spotCode(String urlOrCode) {            // adres z paska przeglądarki albo sam kod
  int p = urlOrCode.indexOf("code="); String code = p >= 0 ? urlOrCode.substring(p + 5) : urlOrCode; int e = code.indexOf('&'); if (e >= 0) code = code.substring(0, e); code.trim();
  if (!code.length() || !cid.length()) loadCreds(); if (!code.length() || !cid.length()) return false;
  spot.err = nx.err = ""; pend = "grant_type=authorization_code&code=" + urlE(code) + "&redirect_uri=" + urlE(REDIR) + "&client_id=" + urlE(cid) + "&code_verifier=" + verifier; pendB = true; return true; }
void spotUnlink() { refresh = ""; accTok = ""; saveCreds(); lastImg = ""; uint8_t* a = spot.art; spot = Spot(); spot.art = a; }   // bufor okładki zostaje do ponownego użycia

// ---- okładka: JPEG 64×64 → spot.art (RGB888) ----
struct JIn { const uint8_t* d; size_t n, pos; };
static UINT jin(JDEC* j, BYTE* buf, UINT n) { JIn* s = (JIn*)j->device; if (s->pos + n > s->n) n = s->n - s->pos; if (buf) memcpy(buf, s->d + s->pos, n); s->pos += n; return n; }
static UINT jout(JDEC* j, void* bmp, JRECT* r) { uint8_t* src = (uint8_t*)bmp; for (int y = r->top; y <= r->bottom; y++) for (int x = r->left; x <= r->right; x++) {
    if (x < 64 && y < 64) { uint8_t* d = nx.art + (y * 64 + x) * 3; d[0] = src[0]; d[1] = src[1]; d[2] = src[2]; } src += 3; } return 1; }
// przewodni kolor okładki: średnia ważona nasyceniem, rozjaśniona tak, żeby była czytelna na LED
static void artCol() { float r = 0, g = 0, b = 0, w = 0; for (int i = 0; i < 4096; i++) { const uint8_t* p = nx.art + i * 3; int mx = max(p[0], max(p[1], p[2])), mn = min(p[0], min(p[1], p[2])); float q = (mx - mn) * (mx - mn) / 65025.0f * (mx / 255.0f) + 0.0005f; r += p[0] * q; g += p[1] * q; b += p[2] * q; w += q; }
  r /= w; g /= w; b /= w; float m = max(r, max(g, b)), k = m > 1 ? 235 / m : 1; nx.cr = min(255.0f, r * k); nx.cg = min(255.0f, g * k); nx.cb = min(255.0f, b * k); }
static void fetchArt(const String& url) {
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, url); h.setTimeout(8000); if (hGET(h, "Spotify") != 200) { h.end(); return; }
  int len = h.getSize(); if (len <= 0 || len > 60000) { h.end(); return; } uint8_t* buf = (uint8_t*)ps_malloc(len); WiFiClient* s = h.getStreamPtr(); int k = 0; uint32_t t0 = millis();
  while (k < len && millis() - t0 < 8000) { int a = s->available(); if (a > 0) k += s->read(buf + k, min(a, len - k)); else delay(2); } h.end();
  if (k == len) { if (!nx.art) nx.art = (uint8_t*)ps_malloc(64 * 64 * 3); if (!nx.art) { free(buf); return; } JDEC jd; JIn in{buf, (size_t)len, 0}; void* work = malloc(3100);
    if (jd_prepare(&jd, jin, work, 3100, &in) == JDR_OK) { uint8_t sc2 = 0; while ((jd.width >> sc2) > 64 && sc2 < 3) sc2++; memset(nx.art, 0, 64 * 64 * 3); nx.artOk = jd_decomp(&jd, jout, sc2) == JDR_OK; if (nx.artOk) { artCol(); nx.artN++; } }
    free(work); }
  free(buf); }

static void fetchNext() {   // następny utwór z kolejki
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://api.spotify.com/v1/me/player/queue"); h.addHeader("Authorization", "Bearer " + accTok); h.setTimeout(8000); nx.next = ""; nx.nextA = "";
  if (hGET(h, "Spotify") == 200) { JsonDocument f; f["queue"][0]["name"] = true; f["queue"][0]["artists"][0]["name"] = true; f["queue"][0]["show"]["name"] = true; JsonDocument d;
    if (!hJson(h, d, &f)) { nx.next = d["queue"][0]["name"] | ""; nx.nextA = d["queue"][0]["artists"][0]["name"] | (const char*)(d["queue"][0]["show"]["name"] | ""); } }
  h.end(); }
static void poll() {
  if (!accTok.length() || millis() > accUntil) { if (!tokenReq("grant_type=refresh_token&refresh_token=" + urlE(refresh) + "&client_id=" + urlE(cid))) return; }
  WiFiClientSecure sc; HTTPClient h; sc.setInsecure(); sc.setHandshakeTimeout(12); h.begin(sc, "https://api.spotify.com/v1/me/player?additional_types=episode"); h.addHeader("Authorization", "Bearer " + accTok); h.setTimeout(8000);
  int c = hGET(h, "Spotify");
  if (c == 204) { nx.playing = false; nx.has = false; nx.err = ""; }
  else if (c == 200) { JsonDocument f; f["is_playing"] = true; f["progress_ms"] = true; f["shuffle_state"] = true; f["repeat_state"] = true; f["device"]["name"] = true; f["device"]["volume_percent"] = true; JsonObject it = f["item"].to<JsonObject>(); it["id"] = true; it["name"] = true; it["duration_ms"] = true; it["artists"][0]["name"] = true; it["show"]["name"] = true;
    it["album"]["images"] = true; it["images"] = true; JsonDocument d;
    if (!hJson(h, d, &f)) { h.end(); nx.has = !d["item"].isNull(); nx.playing = d["is_playing"] | false; nx.pos = (d["progress_ms"] | 0) / 1000; nx.len = (d["item"]["duration_ms"] | 0) / 1000; nx.at = millis(); nx.err = "";
      nx.title = d["item"]["name"] | ""; nx.artist = d["item"]["artists"][0]["name"] | (const char*)(d["item"]["show"]["name"] | ""); nx.dev = d["device"]["name"] | ""; nx.vol = d["device"]["volume_percent"] | -1; nx.shuffle = d["shuffle_state"] | false; nx.repeat = strcmp(d["repeat_state"] | "off", "off") != 0;
      JsonArray im = d["item"]["album"]["images"]; if (im.isNull() || !im.size()) im = d["item"]["images"]; String url = im.size() ? String((const char*)(im[im.size() - 1]["url"] | "")) : "", id = d["item"]["id"] | "";
      if (url.length() && url != lastImg) { nxArt = true; nx.artOk = false; nx.art = nullptr; fetchArt(url); if (nx.artOk) lastImg = url; }
      static uint32_t qAt = 0; if (id != nx.id || millis() - qAt > 30000 || (wantNx && !nx.next.length() && millis() - qAt > 9000)) { nx.id = id; qAt = millis(); if (wantNx) fetchNext(); } return; } }
  else if (c == 401) accUntil = 0; else if (c > 0) nx.err = "SPOTIFY " + String(c);
  h.end(); }
static void job(void*) {
  if (pendB) { if (tokenReq(pend)) { devLog(0, "Spotify", "Połączono z kontem"); poll(); } pend = ""; pendB = false; } else poll();
  rdy = true; }
void spotLoop() {
  static uint32_t last = 0;
  if (credW && rdy) { credW = false; saveCreds(); }
  if (rdy) { uint8_t* old = spot.art; bool ok = spot.artOk, na = nxArt; if (!na) { nx.art = old; nx.artOk = ok; } if (refresh.length()) spot = nx; else if (na && nx.art) { free(nx.art); nx.art = nullptr; } if (na && old && refresh.length()) free(old); nxArt = false; rdy = false; busyJ = false; }
  if (busyJ || WiFi.status() != WL_CONNECTED) return; bool go = pendB;
  if (!go) { if (!spotLinked()) return; JsonDocument x; static uint32_t rev = 0xFFFFFFFF; static bool want = true; if (rev != cfgRev) { rev = cfgRev; deserializeJson(x, cfg.extra); want = !(x["spDis"] | false) && ((cfg.on.indexOf("m_spot") >= 0 || cfg.on.indexOf("sp_") >= 0) || (x["spAuto"] | true)); if (x["spDis"] | false) spot.playing = false; }
    if (!want) return; uint32_t every = standbyActive() ? 60000 : spot.playing ? 5000 : 15000; bool end = spot.playing && spot.len && spot.pos + (int)((millis() - spot.at) / 1000) >= spot.len && millis() - last > 1500; go = !last || millis() - last >= every || end; }   // koniec utworu – sprawdź od razu
  if (!go) return; last = millis(); wantNx = cfg.on.indexOf("sp_next") >= 0 || currentId == "sp_next"; busyJ = true; if (!netRun(job, "spot", 1)) busyJ = false; }
String spotStatusJson() { JsonDocument d; d["linked"] = spotLinked(); d["busy"] = (bool)pendB; d["cid"] = cid.length() ? cid.substring(0, 6) + "…" : ""; d["playing"] = spot.playing; d["title"] = spot.title; d["artist"] = spot.artist; d["pos"] = min(spot.len, spot.pos + (spot.playing ? (int)((millis() - spot.at) / 1000) : 0)); d["len"] = spot.len; d["dev"] = spot.dev; d["vol"] = spot.vol; if (spot.art && spot.artOk) d["art"] = spot.artN; d["err"] = spot.err;
  String s; serializeJson(d, s); return s; }
