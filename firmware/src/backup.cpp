// DeskDots: pełna kopia urządzenia. Zwykłe ustawienia zapisuje panel; tutaj są klucze i hasła (zawsze zaszyfrowane hasłem kopii i podpisane,
// klucz z PBKDF2-HMAC-SHA256) oraz pliki historii. Klucze nigdy nie trafiają do przeglądarki otwartym tekstem.
#include "app.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <esp_random.h>
#include <vector>
bool noSave = false;   // po wczytaniu kopii: do restartu nic nie nadpisuje przywróconych plików
extern const char* const BK_FILES[]; extern const int BK_N; const char* const BK_FILES[] = {"hist.bin", "hist2.bin", "loty.bin", "ruch.bin", "day.bin", "pres.bin", "swiatlo.bin"}; const int BK_N = 7;
static const int ITER = 20000;

// ---------- SHA-256, HMAC, PBKDF2 ----------
struct Sha { uint32_t H[8]; };
static const uint32_t K_[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
static inline uint32_t R_(uint32_t x, int n) { return x >> n | x << (32 - n); }
static void shaInit(Sha& s) { static const uint32_t I[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}; memcpy(s.H, I, 32); }
static void shaBlock(Sha& s, const uint32_t in[16]) { uint32_t w[64]; memcpy(w, in, 64); for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (R_(w[i - 15], 7) ^ R_(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (R_(w[i - 2], 17) ^ R_(w[i - 2], 19) ^ w[i - 2] >> 10);
  uint32_t a = s.H[0], b = s.H[1], c = s.H[2], d = s.H[3], e = s.H[4], f = s.H[5], g = s.H[6], h = s.H[7];
  for (int i = 0; i < 64; i++) { uint32_t t1 = h + (R_(e, 6) ^ R_(e, 11) ^ R_(e, 25)) + ((e & f) ^ (~e & g)) + K_[i] + w[i], t2 = (R_(a, 2) ^ R_(a, 13) ^ R_(a, 22)) + ((a & b) ^ (a & c) ^ (b & c)); h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2; }
  s.H[0] += a; s.H[1] += b; s.H[2] += c; s.H[3] += d; s.H[4] += e; s.H[5] += f; s.H[6] += g; s.H[7] += h; }
static void shaBytes(const uint8_t* m, size_t len, uint32_t out[8]) { Sha s; shaInit(s); size_t total = (len + 9 + 63) / 64 * 64; for (size_t o = 0; o < total; o += 64) { uint32_t w[16]; for (int i = 0; i < 16; i++) { uint32_t v = 0; for (int k = 0; k < 4; k++) { size_t p = o + i * 4 + k; uint8_t c = p < len ? m[p] : p == len ? 0x80 : p >= total - 8 ? (uint8_t)((uint64_t)len * 8 >> (8 * (total - 1 - p))) : 0; v = v << 8 | c; } w[i] = v; } shaBlock(s, w); } memcpy(out, s.H, 32); }
void bkKdf(const String& pw, const uint8_t* salt, size_t sl, int iter, uint8_t key[32]) {
  uint32_t k[16] = {0}; if (pw.length() > 64) shaBytes((const uint8_t*)pw.c_str(), pw.length(), k); else for (size_t i = 0; i < pw.length(); i++) k[i / 4] |= (uint32_t)(uint8_t)pw[i] << (24 - i % 4 * 8);
  Sha in, ou; uint32_t w[16]; shaInit(in); for (int i = 0; i < 16; i++) w[i] = k[i] ^ 0x36363636; shaBlock(in, w); shaInit(ou); for (int i = 0; i < 16; i++) w[i] = k[i] ^ 0x5c5c5c5c; shaBlock(ou, w);
  auto fin = [&](Sha a, uint32_t u[8]) { uint32_t m[16] = {0}; memcpy(m, a.H, 32); m[8] = 0x80000000; m[15] = (64 + 32) * 8; Sha b = ou; shaBlock(b, m); memcpy(u, b.H, 32); };
  uint8_t s1[64] = {0}; memcpy(s1, salt, sl); s1[sl + 3] = 1; s1[sl + 4] = 0x80; uint32_t m[16]; for (int i = 0; i < 16; i++) m[i] = (uint32_t)s1[i * 4] << 24 | s1[i * 4 + 1] << 16 | s1[i * 4 + 2] << 8 | s1[i * 4 + 3]; m[15] = (64 + sl + 4) * 8;   // sól ≤ 50 bajtów mieści się w jednym bloku
  Sha a = in; shaBlock(a, m); uint32_t u[8], t[8]; fin(a, u); memcpy(t, u, 32);
  for (int i = 1; i < iter; i++) { uint32_t b[16] = {0}; memcpy(b, u, 32); b[8] = 0x80000000; b[15] = (64 + 32) * 8; Sha q = in; shaBlock(q, b); fin(q, u); for (int j = 0; j < 8; j++) t[j] ^= u[j]; }
  for (int i = 0; i < 32; i++) key[i] = t[i / 4] >> (24 - i % 4 * 8); }
// ---------- szyfrowanie ----------
// Strumień z HMAC-SHA256 w trybie licznika + osobny podpis całości (najpierw szyfr, potem podpis). Bez sprzętowego AES, więc działa tak samo na płytce i w teście.
static void hmac(const uint8_t key[32], const uint8_t* m, size_t n, uint8_t out[32]) { std::vector<uint8_t> b(64 + n); for (int i = 0; i < 64; i++) b[i] = (i < 32 ? key[i] : 0) ^ 0x36; memcpy(b.data() + 64, m, n); uint32_t h[8]; shaBytes(b.data(), b.size(), h);
  uint8_t o[96]; for (int i = 0; i < 64; i++) o[i] = (i < 32 ? key[i] : 0) ^ 0x5c; for (int i = 0; i < 32; i++) o[64 + i] = h[i / 4] >> (24 - i % 4 * 8); shaBytes(o, 96, h); for (int i = 0; i < 32; i++) out[i] = h[i / 4] >> (24 - i % 4 * 8); }
static void stream(const uint8_t ke[32], const uint8_t iv[12], const uint8_t* in, size_t n, uint8_t* out) { uint8_t c[16], k[32]; memcpy(c, iv, 12); for (size_t i = 0; i < n; i++) { if (i % 32 == 0) { uint32_t q = i / 32; c[12] = q >> 24; c[13] = q >> 16; c[14] = q >> 8; c[15] = q; hmac(ke, c, 16, k); } out[i] = in[i] ^ k[i % 32]; } }
static bool gcm(bool enc, const uint8_t key[32], const uint8_t* iv, const uint8_t* in, size_t n, uint8_t* out, size_t cap, size_t& on) {
  uint8_t ke[32], km[32], t[32]; hmac(key, (const uint8_t*)"szyfr", 5, ke); hmac(key, (const uint8_t*)"podpis", 6, km); auto tag = [&](const uint8_t* c, size_t l) { std::vector<uint8_t> b(12 + l); memcpy(b.data(), iv, 12); memcpy(b.data() + 12, c, l); hmac(km, b.data(), b.size(), t); };
  if (enc) { if (cap < n + 32) return false; stream(ke, iv, in, n, out); tag(out, n); memcpy(out + n, t, 32); on = n + 32; return true; }
  if (n < 33) return false; tag(in, n - 32); uint8_t d = 0; for (int i = 0; i < 32; i++) d |= t[i] ^ in[n - 32 + i]; if (d) return false; stream(ke, iv, in, n - 32, out); on = n - 32; return true; }
static String hex(const uint8_t* d, size_t n) { const char* H_ = "0123456789abcdef"; String s; s.reserve(n * 2 + 1); for (size_t i = 0; i < n; i++) { s += H_[d[i] >> 4]; s += H_[d[i] & 15]; } return s; }
static size_t unhex(const String& s, uint8_t* o, size_t cap) { auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }; size_t n = s.length() / 2; if (n > cap || s.length() % 2) return 0; for (size_t i = 0; i < n; i++) { int a = v(s[2 * i]), b = v(s[2 * i + 1]); if (a < 0 || b < 0) return 0; o[i] = a << 4 | b; } return n; }
// ---------- klucze i hasła ----------
static const char* const NS[][3] = {{"tt","k","tt"},{"pl","k","fi"},{"yt","k","yt"},{"sp","cid","spc"},{"sp","rt","spr"},{"hook","t","tok"}};   // przestrzeń NVS, klucz, nazwa w kopii
static const char* const XK[] = {"uniKey","steamKey","twSec"};
String hookTok() { static String t; if (!t.length()) { Preferences p; p.begin("hook", true); t = p.getString("t", ""); p.end(); if (!t.length()) { uint8_t m[6]; WiFi.macAddress(m); char b[8]; snprintf(b, sizeof b, "%02x%02x%02x", m[3], m[4], m[5]); t = b; } } return t; }   // kod w adresie powiadomień: po wczytaniu kopii ten sam co na starej płytce
static String secretsJson() { JsonDocument d, x; deserializeJson(x, cfg.extra); for (auto k : XK) if (strlen(x[k] | "")) d[k] = x[k]; if (cfg.pin.length()) d["pin"] = cfg.pin;
  for (auto& n : NS) { Preferences p; p.begin(n[0], true); String v = p.getString(n[1], ""); p.end(); if (v.length()) d[n[2]] = v; } d["tok"] = hookTok(); String s; serializeJson(d, s); return s; }
int bkKeys() { JsonDocument d; deserializeJson(d, secretsJson()); int n = 0; for (JsonPair k : d.as<JsonObject>()) if (k.key() != "tok" && k.key() != "pin" && k.key() != "spc") n++; return n; }
static bool secretsApply(const String& js) { JsonDocument d; if (deserializeJson(d, js) || !d.is<JsonObject>()) return false; JsonDocument x; deserializeJson(x, cfg.extra); if (!x.is<JsonObject>()) x.to<JsonObject>(); for (auto k : XK) if (strlen(d[k] | "")) x[k] = d[k]; cfg.extra = ""; serializeJson(x, cfg.extra); cfg.pin = d["pin"] | "";
  for (auto& n : NS) { const char* v = d[n[2]] | ""; if (strlen(v)) { Preferences p; p.begin(n[0], false); p.putString(n[1], v); p.end(); } } saveSettings(); return true; }
String bkSeal(const String& pw) { String js = secretsJson(); uint8_t salt[16], iv[12], key[32]; esp_fill_random(salt, 16); esp_fill_random(iv, 12); bkKdf(pw, salt, 16, ITER, key); size_t cap = js.length() + 32, on = 0; uint8_t* o = (uint8_t*)malloc(cap); String r; if (o && gcm(true, key, iv, (const uint8_t*)js.c_str(), js.length(), o, cap, on)) r = "1:" + String(ITER) + ":" + hex(salt, 16) + ":" + hex(iv, 12) + ":" + hex(o, on); free(o); memset(key, 0, 32); return r; }
static bool bkOpen(const String& pw, const String& b, String& js) { int p1 = b.indexOf(':'), p2 = b.indexOf(':', p1 + 1), p3 = b.indexOf(':', p2 + 1), p4 = b.indexOf(':', p3 + 1); if (p4 < 0 || b.substring(0, p1) != "1") return false; int it = b.substring(p1 + 1, p2).toInt(); if (it < 1000 || it > 200000) return false; uint8_t salt[16], iv[12], key[32]; if (unhex(b.substring(p2 + 1, p3), salt, 16) != 16 || unhex(b.substring(p3 + 1, p4), iv, 12) != 12) return false;
  String h = b.substring(p4 + 1); size_t n = h.length() / 2, on = 0; if (n < 33 || n > 8000) return false; uint8_t* c = (uint8_t*)malloc(n); uint8_t* o = (uint8_t*)malloc(n + 1); bool ok = c && o && unhex(h, c, n) == n; if (ok) { bkKdf(pw, salt, 16, it, key); ok = gcm(false, key, iv, c, n, o, n, on); if (ok) { o[on] = 0; js = (const char*)o; } } free(c); free(o); return ok; }
// Wczytanie kopii: najpierw sprawdzenie hasła, dopiero potem zmiany. 0 = dobrze, 1 = złe hasło, 2 = zły plik
int bkRestore(JsonDocument& d, bool checkOnly) { String js, sec = d["secure"] | ""; if (sec.length() && !bkOpen(d["pw"] | "", sec, js)) return 1; if (!d["settings"].is<JsonObject>()) return 2; if (checkOnly) return 0;
  JsonDocument old, x; deserializeJson(old, cfg.extra); x.to<JsonObject>(); for (auto k : XK) if (strlen(old[k] | "")) x[k] = old[k]; cfg.extra = ""; serializeJson(x, cfg.extra);   // stan jak w pliku, bez resztek starych ustawień
  String s; serializeJson(d["settings"], s); bool rs; if (!applySettingsJson(s, rs)) return 2; if (js.length() && !secretsApply(js)) return 2; return 0; }
// ---------- pliki historii ----------
const char* bkPath(const String& n) { for (int i = 0; i < BK_N; i++) if (n == BK_FILES[i]) return BK_FILES[i]; return nullptr; }
bool bkWrite(const String& n, const uint8_t* b, size_t len, size_t at, size_t total) { static File f; static bool bad = false; if (!bkPath(n)) return false;
  if (!at) { noSave = true; bad = total > 400000; f = LittleFS.open("/kopia.tmp", "w"); if (!f) bad = true; } if (!bad && f.write(b, len) != len) bad = true;
  if (at + len >= total) { f.close(); size_t z = 0; { File q = LittleFS.open("/kopia.tmp", "r"); if (q) { z = q.size(); q.close(); } } if (bad || z != total) { LittleFS.remove("/kopia.tmp"); return false; } LittleFS.remove("/" + n); return LittleFS.rename("/kopia.tmp", "/" + n); } return !bad; }
#ifdef BK_TEST
#include <nvs_flash.h>
#include "bk_test.h"
#endif
