// Zapasowa prognoza: MET Norway (api.met.no, bez klucza, dane na licencji CC BY 4.0) – gdy Open-Meteo nie odpowiada.
// Wypełnia tę samą strukturę Weather. Nie ma w niej opadów co 15 minut, więc ncOk = false.
#include "app.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
struct PsM : ArduinoJson::Allocator { void* allocate(size_t n) override { return ps_malloc(n); } void deallocate(void* p) override { free(p); } void* reallocate(void* p, size_t n) override { return ps_realloc(p, n); } };
static PsM psM;
static volatile bool run = false, rdy = false; static bool good = false; static Weather* R = nullptr; static int li = 0; static float la = 0, lo = 0;

static long dnum(int y, int m, int d) { y -= m <= 2; long e = y / 400; unsigned yo = y - e * 400, dy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return e * 146097L + yo * 365 + yo / 4 - yo / 100 + dy - 719468L; }
static time_t isoT(const char* s) { return !s || strlen(s) < 19 ? 0 : (time_t)dnum(atoi(s), atoi(s + 5), atoi(s + 8)) * 86400 + atoi(s + 11) * 3600 + atoi(s + 14) * 60; }
static int code(const char* s0) { String s = s0 ? s0 : "cloudy"; auto has = [&](const char* k) { return s.indexOf(k) >= 0; }; bool li = s.startsWith("light"), hv = s.startsWith("heavy"), sh = has("showers");
  if (has("thunder")) return 95; if (has("sleet")) return li ? 66 : 67; if (has("snow")) return sh ? (hv ? 86 : 85) : li ? 71 : hv ? 75 : 73; if (has("rain")) return sh ? (li ? 80 : hv ? 82 : 81) : li ? 61 : hv ? 65 : 63;
  if (s.startsWith("clearsky")) return 0; if (s.startsWith("fair")) return 1; if (s.startsWith("partlycloudy")) return 2; if (s.startsWith("fog")) return 45; return 3; }
// wschód i zachód słońca (algorytm NOAA, ok. 1 min) dla dnia dn; zwraca czas uniksowy
static void sunT(long dn, float lat, float lon, time_t& a, time_t& b) { const double r = PI / 180, T = (dn + 0.5 + 2440587.5 - 2451545) / 36525, L = fmod(280.46646 + T * 36000.76983, 360), M = (357.52911 + 35999.05029 * T) * r, e = 0.016708634 - 0.000042037 * T;
  double C = (1.914602 - 0.004817 * T) * sin(M) + 0.019993 * sin(2 * M) + 0.000289 * sin(3 * M), lam = (L + C - 0.00569) * r, ep = (23.4393 - 0.0130042 * T) * r, de = asin(sin(ep) * sin(lam)), y = tan(ep / 2) * tan(ep / 2), L2 = L * r;
  double eq = 4 / r * (y * sin(2 * L2) - 2 * e * sin(M) + 4 * e * y * sin(M) * cos(2 * L2) - 0.5 * y * y * sin(4 * L2) - 1.25 * e * e * sin(2 * M)), q = cos(90.833 * r) / (cos(lat * r) * cos(de)) - tan(lat * r) * tan(de), ha = acos(constrain(q, -1.0, 1.0)) / r, noon = 720 - 4 * lon - eq;
  a = (time_t)dn * 86400 + (time_t)((noon - 4 * ha) * 60); b = (time_t)dn * 86400 + (time_t)((noon + 4 * ha) * 60); }
static String hm(time_t t) { struct tm q; localtime_r(&t, &q); char b[6]; snprintf(b, 6, "%02d:%02d", q.tm_hour, q.tm_min); return b; }

bool metParse(JsonDocument& d, Weather& w, float lat, float lon, time_t t0) {
  JsonArray S = d["properties"]["timeseries"]; if (S.isNull()) return false; float alt = d["geometry"]["coordinates"][2] | 0.0f, pf = expf(-alt / 8430.0f);   // ciśnienie na wysokości miejsca, jak w Open-Meteo
  struct tm q; localtime_r(&t0, &q); long td = dnum(q.tm_year + 1900, q.tm_mon + 1, q.tm_mday); time_t sa, sb; sunT(td, lat, lon, sa, sb); int skip = 0, i = 0, nh = 0; for (JsonObject x : S) { if (isoT(x["time"]) <= t0) skip = i; i++; }
  bool got[7] = {false}; int worst[7] = {0}, nd = 0; float mm[7] = {0}; i = 0;
  for (JsonObject x : S) { if (i++ < skip) continue; time_t t = isoT(x["time"]); JsonObject c = x["data"]["instant"]["details"], h1 = x["data"]["next_1_hours"], h6 = x["data"]["next_6_hours"], p = h1.isNull() ? h6 : h1; if (c["air_temperature"].isNull() || p.isNull()) continue;
    float T_ = c["air_temperature"], ws = c["wind_speed"] | 0.0f; int cd = code(p["summary"]["symbol_code"]), pr = lroundf(p["details"]["probability_of_precipitation"] | 0.0f), hu = lroundf(c["relative_humidity"] | 0.0f); float ps = (c["air_pressure_at_sea_level"] | 1013.0f) * pf, am = p["details"]["precipitation_amount"] | 0.0f; bool sn = (cd >= 71 && cd <= 77) || cd == 85 || cd == 86;
    if (nh == 0) { w.t = T_; w.hum = hu; w.code = cd; w.wind = ws * 3.6f; w.gust = (c["wind_speed_of_gust"] | ws) * 3.6f; w.wdir = lroundf(c["wind_from_direction"] | 0.0f); w.press = ps; w.dew = c["dew_point_temperature"] | 0.0f; w.uv = c["ultraviolet_index_clear_sky"] | 0.0f; w.day = t0 >= sa && t0 < sb;
      w.feel = T_ + 0.33f * (hu / 100.0f * 6.105f * expf(17.27f * T_ / (237.7f + T_))) - 0.7f * ws - 4; struct tm z; localtime_r(&t, &z); w.hour0 = z.tm_hour; }
    if (!h1.isNull() && nh < 25) { time_t a, b; struct tm z; localtime_r(&t, &z); sunT(dnum(z.tm_year + 1900, z.tm_mon + 1, z.tm_mday), lat, lon, a, b); w.h24[nh] = T_; w.r24[nh] = constrain(pr, 0, 100); w.c24[nh] = cd; w.d24[nh] = t >= a && t < b; if (nh < 13) { w.hourly[nh] = T_; w.rain[nh] = constrain(pr, 0, 100); w.hpress[nh] = ps; w.hsnow[nh] = sn ? am * .7f : 0; } nh++; }
    struct tm z; localtime_r(&t, &z); int k = dnum(z.tm_year + 1900, z.tm_mon + 1, z.tm_mday) - td; if (k < 0 || k > 6) continue; float hi = T_, lw = T_; if (h1.isNull()) { hi = max(hi, h6["details"]["air_temperature_max"] | T_); lw = min(lw, h6["details"]["air_temperature_min"] | T_); }
    if (!got[k]) { got[k] = true; w.dmax[k] = hi; w.dmin[k] = lw; w.dpp[k] = pr; w.dwind[k] = ws * 3.6f; w.dsnow[k] = 0; worst[k] = cd; nd = max(nd, k + 1); } else { w.dmax[k] = max(w.dmax[k], hi); w.dmin[k] = min(w.dmin[k], lw); w.dpp[k] = max(w.dpp[k], pr); w.dwind[k] = max(w.dwind[k], ws * 3.6f); worst[k] = max(worst[k], cd); } if (sn) mm[k] += am; }   // najgorsza pogoda dnia decyduje o ikonie
  if (nh < 25 || nd < 5) return false; for (int k = 0; k < 7; k++) if (got[k]) { w.dcode[k] = worst[k]; w.dsnow[k] = mm[k] * .7f; } else if (k) { w.dcode[k] = w.dcode[k - 1]; w.dmax[k] = w.dmax[k - 1]; w.dmin[k] = w.dmin[k - 1]; w.dpp[k] = w.dpp[k - 1]; w.dwind[k] = w.dwind[k - 1]; }
  w.tmin = w.dmin[0]; w.tmax = w.dmax[0]; w.sunrise = hm(sa); w.sunset = hm(sb); w.daylen = sb - sa; w.ncOk = false; w.ok = true; w.met = true; return true; }

void metFilter(JsonDocument& f) { f["geometry"]["coordinates"] = true; JsonObject d = f["properties"]["timeseries"][0].to<JsonObject>(); d["time"] = true; d["data"]["instant"]["details"] = true; for (const char* k : {"next_1_hours","next_6_hours"}) { d["data"][k]["summary"]["symbol_code"] = true; for (const char* q : {"probability_of_precipitation","precipitation_amount","air_temperature_max","air_temperature_min"}) d["data"][k]["details"][q] = true; } }
static void job(void*) {
  { HTTPClient h; WiFiClientSecure sc; sc.setInsecure(); h.setUserAgent("DeskDots/1.0 github.com/dulmateusz/DeskDots"); h.begin(sc, "https://api.met.no/weatherapi/locationforecast/2.0/complete?lat=" + String(la, 4) + "&lon=" + String(lo, 4)); h.setTimeout(12000);
    int c = hGET(h, "MET Norway"); if (c == 200 || c == 203) { JsonDocument f; metFilter(f); JsonDocument d(&psM); good = !hJson(h, d, &f) && metParse(d, *R, la, lo, time(nullptr)); } h.end(); }
  rdy = true; run = false; vTaskDelete(nullptr); }
// wywoływane, gdy Open-Meteo zawiodło: pobiera tylko, gdy nie ma danych albo są starsze niż 20 min
void metStart(int i) { Weather& w = WX[i]; if (run || rdy || !ts.synced || (w.ok && millis() - w.at < 1200000UL)) return; li = i; la = LOCS[i].lat; lo = LOCS[i].lon; good = false; delete R; R = new Weather(); run = true; if (xTaskCreatePinnedToCore(job, "met", 12288, nullptr, 1, nullptr, 0) != pdPASS) run = false; }
void metLoop() { if (!rdy || run) return; rdy = false; if (good && li < locN && fabsf(LOCS[li].lat - la) < .001f && fabsf(LOCS[li].lon - lo) < .001f && !(WX[li].ok && !WX[li].met && millis() - WX[li].at < 1200000UL)) { WX[li] = *R; WX[li].at = millis(); devLog(1, "Pogoda", "Open-Meteo nie odpowiada – prognoza z MET Norway"); } delete R; R = nullptr; }
