// DeskDots – wspólne definicje
#pragma once
#include <type_traits>
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <ArduinoJson.h>

#define FW_NAME    "DeskDots"
#define DEV_MODE   // tryb deweloperski (podgląd stylów na urządzeniu); usunięcie tej linii wyłącza go w całości
#define FW_VERSION "26.1231.041"   // rr.mmdd.nnn: rok, miesiąc i dzień, numer wydania w danym dniu (tools/wersja.py)

// ---------- ustawienia (NVS) ----------
struct Settings {
  String lang = "pl";          // pl / en
  uint8_t panels = 3;          // 1..3 panele 64x64 obok siebie
  uint8_t bri = 100;           // jasność 5..100 %
  uint8_t dur = 4;             // czas jednego ekranu [s]
  bool xmas = true;            // motyw świąteczny (śnieg)
  String on = "c_big,c_bar,c_ana,d_day,d_month,w_now,w_hour,w_fc,f_fx,o_xmas,s_conn"; // ekrany w rotacji
  String goff = "";            // wyłączone grupy
  String city = "Gdynia";      // główne miejsce pogody
  String locs = "";            // dodatkowe miejsca: "Warszawa;52.2297;21.0122|Zakopane;49.30;19.95"
  bool wxCycle = true;         // ekrany pogody pokazują po kolei wszystkie miejsca
  bool autoLoc = false;        // główne miejsce wykrywane z adresu IP
  float lat = 54.5189f, lon = 18.5305f;
  bool reverse = false;        // odwrotna kolejność paneli
  bool rot180 = false;         // obrót o 180°
  bool fm6126 = false;         // panele z układem FM6126A
  bool night = true;           // tryb nocny
  uint8_t nightBri = 15, nightFrom = 22, nightTo = 6;
  bool gar = false;            // moduł garażowy (domyślnie wyłączony)
  uint8_t garStop = 40;        // punkt STOP [cm]
  String ssid, pass;           // WiFi
  String host = "deskdots";    // nazwa w sieci (deskdots.local)
  // czas z serwera NTP przez WiFi
  String tz = "CET-1CEST,M3.5.0,M10.5.0/3"; // reguła strefy (POSIX) – Polska, z czasem letnim
  String tzName = "Europe/Warsaw";
  String ntp = "pl.pool.ntp.org", ntp2 = "time.google.com";
  uint16_t ntpEvery = 60;      // co ile minut synchronizować
  bool h12 = false;            // format 12 h
  // panel w przeglądarce
  String pin;                  // hasło do panelu (puste = bez logowania)
  // czujniki
  bool i2cOn = true;           // szukaj czujników na złączu STEMMA QT
  String motion = "none";      // none / pir / ld2410 (wyjście OUT) / ld2410u (UART, pełne dane)
  uint8_t motionPin = 12;      // pin A0 na Matrix Portal S3
  uint8_t offAfter = 0;        // wygaś po N min bez obecności (0 = nigdy)
  bool autoBri = false;        // jasność z czujnika światła
  float tOff = 0;              // korekta temperatury [°C]
  // treści ekranów
  String fxList = "EUR,USD,CHF,GBP";
  String stk = "CDR,PKN,PZU,AAPL.US";
  String zones = "America/Los_Angeles,America/New_York";
  uint8_t workS = 7, workE = 15;
  String boot = "dots";
  String events = "[]";
  String extra = "{}";         // pozostałe ustawienia panelu (motyw, krypto, garaż…) – JSON        // JSON: [{"n":"MAMA","d":"1966-03-21","k":"bday","y":true}]
};
extern Settings cfg;
class HTTPClient;
extern volatile uint8_t fpsNow; extern volatile uint16_t lagMax; int devState(const char* src); const char* devBad(uint32_t ms); const char* sensorGone(); extern volatile int loginBad; extern const char* ntWhy; extern volatile bool uniSeNow; bool spotLinked(); void netWorker(); bool netBusy(); String hiddenJson(); bool netRun(void (*f)(void*), const char* name, uint8_t q = 0);   // pobieranie w tle: jedna stała kolejka zamiast osobnego zadania na każde źródło
void devLog(uint8_t lv, const char* src, const String& msg);   // lv: 0 info, 1 uwaga, 2 błąd
DeserializationError hJson(HTTPClient& h, JsonDocument& d, JsonDocument* f = nullptr); int hGET(HTTPClient& h, const char* src); void logSave(); void logLoop(); int hrIn(const char* s, int m); int workM(bool end); bool workNow(); void devNetResult(const char* src, int code); String devLogJson(); void devLogClear(); int devErrCount();
bool nightActive();
extern bool noSave;   // po wczytaniu kopii nic nie nadpisuje historii
struct PresDay { int min = 0, breaks = 0, longest = 0, first = -1, last = -1; bool any = false; };   // obecność w ciągu dnia, w minutach
void presLoop(); void presSave(); void presClear(); PresDay presDay(int ago); void presBand(int fromMin, int stepMin, uint8_t* o, int n); String presJson(int h);
extern uint8_t ldGM[9], ldGS[9]; void ldWatch();
extern bool sleepNow; bool standbyActive(); bool standbyDark(); int standbyBri(); void standbyDraw(const String& force = ""); void histLoop(); String histJson(const String& metricId, int hours); int histSpan(int m); int histPoints(int hours); void histBins(int m, int hours, float* out, int n); void histSave(); void histClear(); size_t histCsv(int hours, char** out); bool inputTest(const String& k); int roomDark(int th); bool luxTest(); String ldLightJson(); uint8_t ldThr(int g, bool mv); void ldLightSave(); void ldLightLoad(); void ldLightClear(); bool rotPaused();             // tryb nocny teraz (godziny / słońce / czujnik światła)
extern String ntCfgStr;        // harmonogram powiadomień (JSON z panelu)
extern uint32_t cfgRev;        // rośnie przy każdej zmianie ustawień (bufor cfg.extra)
void loadSettings();
void saveSettings();
String settingsJson(bool withSecrets = false);
bool applySettingsJson(const String& body, bool& needRestart);

// ---------- wyświetlacz ----------
constexpr int H = 64;
extern int W;                  // 64 * liczba paneli
constexpr size_t FB_SIZE = 192 * 64 * 3;
extern uint8_t* fb;            // bufor obrazu (PSRAM)
void statusLed(uint8_t r, uint8_t g, uint8_t b);   // dioda RGB na płytce
// stany diody (led.cpp); ta sama kolejność co LEDS w panelu
enum { LED_BOOT, LED_WORK, LED_UPD, LED_CONN, LED_OK, LED_DONE, LED_AP, LED_LOST, LED_SENS, LED_FAIL, LED_ERR, LED_RESET, LED_SAVE, LED_BTN, LED_N };
void ledLoop(); void ledEvent(int s); void ledTest(int s); void ledDone(); void ledBoot(bool on);
void memLog(const char* gdzie);
size_t frameRle(uint8_t* out, size_t cap); extern uint32_t frameSeq;   // podgląd: obraz skompresowany (liczba, R, G, B)
extern String wifiList; String wifiCollect(int n);
void displayBegin();
void displayFlush();
void displaySetBrightness(uint8_t pct); void displayMeter(float amps); extern volatile bool briLimited;   // ograniczenie jasności do największego poboru

// ---------- dane z internetu ----------
struct Weather {
  bool ok = false, met = false; uint32_t at = 0;   // met = zapasowe źródło (MET Norway)
  float t = 0, feel = 0, uv = 0, tmin = 0, tmax = 0, dew = 0, press = 0, wind = 0, gust = 0;
  int hum = 0, wdir = 0, code = 0; bool day = true;
  float hourly[13] = {0}, hpress[13] = {0}, hsnow[13] = {0}; int rain[13] = {0}; int hour0 = 0;
  float h24[25] = {0}; uint8_t r24[25] = {0}, c24[25] = {0}; bool d24[25] = {false};   // 24 h: temperatura, szansa opadów, kod pogody, dzień
  float nc[12] = {0}; bool ncSnow = false, ncOk = false; uint32_t ncAt = 0; time_t ncT0 = 0;             // opad co 15 min na 3 h
  int dcode[7] = {0}, dpp[7] = {0}; float dmax[7] = {0}, dmin[7] = {0}, dsnow[7] = {0}, dwind[7] = {0};
  String sunrise, sunset; int daylen = 0;
};
struct Air { bool ok = false; int aqi = 0; float pm25 = 0, pm10 = 0; };
struct Fx { bool ok = false; int n = 0; String code[4]; float val[4] = {0}, prev[4] = {0}; };
// pogoda dla kilku miejsc: [0] = główne (cfg.city), [1..2] = dodatkowe z cfg.locs
constexpr int MAX_LOC = 3;
struct Loc { String name; float lat = 0, lon = 0; };
extern Loc LOCS[MAX_LOC]; extern int locN;
extern Weather* WX; void memBegin();   // duże tablice w PSRAM (memBegin na samym początku setup)
template<class T> T* psArr(int n) { void* p = heap_caps_calloc(n, sizeof(T), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); if (!p) p = calloc(n, sizeof(T)); T* a = (T*)p; for (int i = 0; i < n; i++) new (a + i) T(); return a; }
// jak zwykła zmienna globalna albo tablica (sizeof działa), ale dane leżą w PSRAM, a nie w szybkiej pamięci wewnętrznej
template<class T> T& psNew() { using E = std::remove_all_extents_t<T>; return *reinterpret_cast<T*>(psArr<E>(sizeof(T) / sizeof(E))); }
// Zmienne globalne w PSRAM: dodatkowa pamięć włącza się dopiero w initArduino, czyli po konstruktorach globalnych – dlatego przydziela je memBegin()
struct PsReg { void (*f)(); PsReg* nx; static PsReg* head; PsReg(void (*g)()) : f(g), nx(head) { head = this; } };
#define PSVAR(T, D, n) (*n##_p)D = nullptr; static PsReg n##_r([] { n##_p = &psNew<T D>(); })
extern int wxi;   // wxi = miejsce pokazywane teraz
#define wx (WX[wxi])
void parseLocs();
extern Air AIR[MAX_LOC]; extern Fx fx;
#define air (AIR[wxi])
// rynki: Yahoo Finance (akcje, WIG20, krypto, metale), NBP (złoto, kursy 30 dni, stopy)
struct Quote { String sym; bool ok = false; float v = 0, prev = 0; float h[40]; uint8_t hn = 0; float chg() const { return prev > 0 ? (v - prev) / prev * 100 : 0; } };
struct Mkt { Quote wig, stk[6], cr[3], met[4], heat[12], wld[4]; int wldN = 0, stkN = 0, crN = 0, metN = 0, heatN = 0; float usd = 0, wk = 0;   // wk = zmiana BTC/1. krypto w 7 dni
  float fxH[4][30]; uint8_t fxHN[4] = {0}; float ref = 0, lom = 0, dep = 0; float infl = 0; String refFrom, inflM; bool ratesOk = false; uint32_t at = 0; };
extern Mkt* mktP;
#define mkt (*mktP)
 void finLoop();
// samoloty nad domem: adsb.lol (bez klucza)
enum { PL_MAX = 12 };
struct Plane { String cs, type, reg, route, fr, to; int alt = 0, spd = 0, trk = 0, vs = 0; float dist = 0, brg = 0, la = 0, lo = 0, prog = -1, togo = -1, adist = 999, tx[6] = {0}, ty[6] = {0}; uint8_t tn = 0; char st = 0; };   // vs: 0,1 m/s; st: a przylot, f na podejściu, d odlot; tx/ty: ślad w km od domu
struct PlMove { String cs, rt; bool arr = false; time_t at = 0; };
struct Planes { bool ok = false; int n = 0, an = 0, ln = 0, mvA = 0, mvD = 0; Plane *p = nullptr, *ap = nullptr; PlMove lg[4]; const char* src = ""; uint32_t at = 0; float prog = -1; int today = 0, day = -1; uint16_t hr[24] = {0}; String rc[3]; float rv[3] = {0}; };   // prog: część trasy najbliższego za nim; today/hr: ile różnych dziś i w każdej godzinie; ap: ruch przy lotnisku
struct PDay { int32_t dn = 0; uint16_t n = 0, arr = 0, dep = 0, hr[24] = {0}, ac[8] = {0}; char al[8][4] = {{0}}; float rv[3] = {0}; char rc[3][12] = {{0}}; };   // jeden dzień lotów: razem, przyloty, odloty, godziny, linie, rekordy
extern PDay* plD; extern int plDN; enum { PL_DAYS = 90 }; void plDaySync(bool save); String plDaysJson(); void plAirline(const char* cs);
struct Metar { bool ok = false; int wd = -1, ws = 0, wg = 0, vis = -1, ceil = -1, t = 0, q = 0; String sky; uint32_t at = 0; }; extern Metar metar;
struct Apt { const char *c, *ic, *n; float la, lo; int el, rw; }; extern const Apt* apt; void plHome(float& la, float& lo); float plHav(float a, float b, float c, float d); float plBrg(float a, float b, float c, float d);
void crumbJob(int q, const char* n); void crumbFrame(); String crumbText(); void wdtRelax();   // crash.cpp
extern Planes planes; void planesLoop(); enum { PL_SEEN = 2000 }; extern uint32_t* plSeen; void dayLoop(); void daySave();   // liczniki dnia w pliku (daystore.cpp)
// pomiar płynności (tylko tryb deweloperski): średni i najdłuższy czas części pętli, w /api/status jako „pf”
enum { PF_NET, PF_DATA, PF_SENS, PF_UNI, PF_BG, PF_DRAW, PF_NT, PF_LIST, PF_FLUSH, PF_N };
#if defined(DEV_MODE) && !defined(HOST)
extern uint32_t pfSum[PF_N], pfMax[PF_N]; struct PfT { int i; uint32_t t0; PfT(int k) : i(k), t0(micros()) {} ~PfT() { uint32_t d = micros() - t0; pfSum[i] += d; if (d > pfMax[i]) pfMax[i] = d; } };
#else
struct PfT { PfT(int) {} };
#endif
String onList();   // ",ekrany w rotacji,ekran z podglądu,"
struct Dep { String line, dest; time_t at = 0; bool rt = false; int delay = 0; };   // delay [s] – tylko ZTM Gdańsk
struct Deps { bool ok = false; int n = 0; Dep d[12]; String stop, note; uint32_t updated = 0; };

extern Deps (*deps_p);
#define deps (*deps_p)
 

extern Deps (*deps2_p);
#define deps2 (*deps2_p)
               // najbliższe odjazdy z pierwszego przystanku (ZTM Gdańsk / ZKM Gdynia)
// ---------- czas ----------
struct TimeState { bool synced = false; time_t last = 0; uint32_t count = 0; };
extern TimeState ts;
void timeBegin();              // NTP + strefa z ustawień
void timeSyncNow();
// getLocalTime(&t, 0) z rdzenia Arduino czasem zwraca false, gdy akurat przeskoczy milisekunda – stąd pojedyncze jasne klatki w czuwaniu
inline bool nowTm(struct tm* t) { time_t n = time(nullptr); localtime_r(&n, t); return n > 1600000000; }
// ---------- czujniki ----------
struct Sensors {
  bool sht = false, bh = false, scd = false, mot = false;   // co wykryto / skonfigurowano
  bool tsl = false, bme = false, apds = false, lis = false;  // TSL2591, BME688, APDS9960, LIS3DH (wbudowany)
  float press = NAN, gas = NAN; int iaq = -1;               // BME688: hPa, opór gazu [kΩ], przybliżony indeks jakości powietrza 0–500
  float t = NAN, h = NAN, lux = NAN; int co2 = 0;
  bool present = false; uint32_t lastMove = 0;
  int ldDist = 0, ldMove = 0, ldStill = 0; uint8_t ldState = 0; bool ldOk = false; bool ldAck = false; uint32_t ldAt = 0;
  int ldMDist = 0, ldSDist = 0, rl = -1;   // osobno odległość do ruchu i do osoby bez ruchu; rl = światło z radaru 0–255 (nie luksy)
  uint8_t tapKind = 0; String actSrc, act; uint32_t actAt = 0; float accPk = 0; const char* gone = nullptr; bool vLow = false;   // ostatnia akcja (stuknięcie, gest, test), najmocniejszy ruch od ostatniego odczytu, czujnik bez odpowiedzi
  uint32_t rd[8] = {0};   // czas ostatniego odczytu: 0 SHT, 1 SCD, 2 TSL/BH, 3 BME, 4 APDS, 5 LIS, 6 LD, 7 INA
  int ldCal = -1; uint32_t ldCalStart = 0; uint8_t ldMaxM[9] = {0}, ldMaxS[9] = {0};   // kalibracja: -1 brak, 0–99 w toku (%), 100 gotowe   // LD2410C przez UART: cm, energia 0–100, 0=pusto 1=ruch 2=bezruch 3=oba
  float shtT = NAN, shtH = NAN, scdT = NAN, scdH = NAN, bmeT = NAN, bmeH = NAN; int ir = -1, full = -1;               // osobne odczyty każdego czujnika
  int cr = -1, cg = -1, cb = -1, cc = -1, cct = -1, clux = -1; uint32_t shakeAt = 0;          // APDS9960: kolor światła
  float ax = NAN, ay = NAN, az = NAN; int prox = -1; String gest; uint32_t gestAt = 0, tapAt = 0;   // LIS3DH [m/s²], APDS9960
  const char* inaChip = "INA228"; bool noVbus = false;   // miernik prądu: INA228, INA237, INA238 albo INA260; noVbus = brak połączenia Vin+ z VBus
  bool ina = false; float pw = NAN, vbus = NAN, cur = NAN; double whDay = 0; int whYday = -1;   // pobór prądu
};
extern Sensors sens;
void sensorsBegin();
void sensorsLoop();
String sensorsJson(); String ldLive();
void ldCalibrate();            // LD2410C: kalibracja pustego pokoju (10 s)
int offSecs(); int ldHoldS(); extern volatile bool ldPend;
void ldApplyConfig();          // LD2410C: zasięg, czułość, czas „pusto” z ustawień
void dataLoop();               // cykliczne pobieranie
void dataRefreshNow();

// ---------- sieć ----------
enum NetState { NS_BOOT, NS_CONNECTING, NS_OK, NS_AP };
extern NetState netState;
extern String apSsid;
extern uint32_t netSince;
void netBegin();
void netLoop();
void webBegin();

// ---------- ekrany ----------
struct Screen { const char* id; const char* grp; const char* pl; const char* en; void (*fn)(); };
extern const Screen SCREENS[];
extern const int SCREEN_COUNT;
struct Group { const char* id; const char* pl; const char* en; };
extern const Group GROUPS[];
extern const int GROUP_COUNT;
void screensLoop();            // rysuje bieżący ekran do fb
void screenAction(const String& a);   // akcja z przycisku / gestu / stuknięcia: next prev bri+ bri- dash pause dismiss night off ip none
extern uint8_t forceDim;       // 0 normalnie, 1 wygaszony (off), 2 nocny
extern bool upsideDown;
void inputBegin();
void inputLoop();
void previewSet(const char* id, const char* boot, const char* theme, int sec = 30); void previewTick(); extern String previewId; extern char previewBoot[12], previewTheme[12]; extern uint32_t previewUntil;
extern String currentId;
void notifyShow(const String& title, const String& text);
void notifyShow(const String& title, const String& text, const String& kind, const String& src, bool important);
String notifyGuessKind(String s); String uniKind(char src, const String& name); String uniTitle(const String& k); bool uniImp(const String& k); String uniSignal(JsonDocument& d, String& kind, String& ti, String& tx, String& src);
extern bool introOn;          // trwa animacja startu – bez zapytań do sieci, żeby się nie zacinała
void factoryReset(); extern char pinCode[8]; extern uint32_t pinUntil; extern char testPat[10]; extern int testBri; extern uint32_t testUntil; bool testOn(); extern volatile int briLive; extern uint32_t briLiveAt; void garSimStart(); extern bool ntForce;
struct PingH { String host; int ms = 0; uint32_t at = 0; String name; }; 

extern PingH (*PNG_p)[8];
#define PNG (*PNG_p)
 extern int pngN; String pingJson(); void pingLoop();
 extern volatile bool updBusy; extern volatile int otaPct;    // postęp aktualizacji 0–100, -1 = brak
// YouTube (media.cpp)
struct YtStats { bool ok = false; long subs = 0, views = 0, videos = 0, subs0 = 0, views0 = 0; int day = -1; String title, err; };
extern YtStats yt; bool ytHasKey(); void mediaLoop();
// Spotify (spotify.cpp)
struct Spot { bool has = false, playing = false, artOk = false, shuffle = false, repeat = false; uint8_t cr = 30, cg = 215, cb = 96; int vol = -1; uint32_t artN = 0; String title, artist, err, dev, next, nextA, id; int pos = 0, len = 0; uint32_t at = 0; uint8_t* art = nullptr; };

extern Spot (*spot_p);
#define spot (*spot_p)
 bool spotLinked(); String spotStart(const String& clientId); bool spotCode(String urlOrCode); void spotUnlink(); void spotLoop(); String spotStatusJson();
// dojazd do pracy (commute.cpp)
struct Commute { String n, ic, mode, err, hr; int m = 0, norm = 1; bool wd = false, ok = false, active = false; uint32_t at = 0; };

extern Commute (*COM_p)[4];
#define COM (*COM_p)
 extern int comN; void commuteLoop(); bool commuteHasKey(); void commuteForce(); String commuteStatus(); bool comActive(const Commute& m); bool comAny();   // czy teraz jest w godzinach
// harmonogram śmieci (trash.cpp)
extern uint16_t* trD; extern uint8_t *trF, *trL; extern int trN; int trashLocCount(); String trashLocName(int i);
const char* trashCode(int i); void trashLoad(); void trashLoop(); void trashSetJson(JsonVariantConst v); String trashJson();
bool trashFetchStart(int only); String trashStatusJson(); bool railDeps(const String& station, Deps& out); long trashAgo(); void dataAges(JsonDocument& d);
inline const char* T(const char* pl, const char* en) { return cfg.lang == "en" ? en : pl; }
// UniFi Network – oficjalne Integration API (klucz z panelu, zostaje w urządzeniu)
struct UniAp { String name, model, id; bool on = false; int cl = 0; };
struct UniDev { String n, m, id; char t = 'o'; bool on = false; };   // t: g brama, s przełącznik, a punkt dostępowy, o inne
// szczegóły pobierane co 5 min, tylko gdy włączony jest ekran, który ich potrzebuje
struct UniRad { float f = 0; int ch = 0, w = 0; float rt = -1; };   // pasmo GHz, kanał, szerokość MHz, powtórzone transmisje %
struct UniDet { String n; char t = 'o'; bool on = false, upd = false; int cpu = -1, mem = -1, cl = 0; long upt = 0; uint8_t pn = 0, pf[52] = {0}; uint16_t sp[52] = {0}; UniRad r[4]; int rn = 0; };   // pf: 1 = podłączony, 2 = zasila PoE
struct UniSe { String n; char k = 'm'; bool on = false; float t = NAN; int h = -1, bat = -1; time_t at = 0; bool up = true; int lux = -1, aqi = -1, co2 = -1; float pm = NAN; String all; };   // k: d drzwi/okno, l zalanie, t temperatura, m ruch
struct UniMore { UniDet d[8]; int n = 0; uint32_t at = 0; bool wk = false; uint16_t wl[7] = {0}, wd[7] = {0}; long wDay = 0; uint32_t wAt = 0; UniSe se[6]; int sn = 0, seCode = 0; String nvr; int nvrCode = 0; uint32_t pAt = 0; };   // wl opóźnienie, wd minuty przerw; ostatni = dziś (wDay)
extern UniMore* umoreP;
#define umore (*umoreP)
struct UniCl { String n, via; bool wifi = false; time_t at = 0; };
struct Uni { bool ok = false; String err; int clients = 0, wifi = 0, wired = 0, guest = 0, vpn = 0, dev = 0, devOn = 0, apN = 0; UniAp ap[8]; UniDev dl[40]; int dlN = 0; UniCl rec[5]; int recN = 0; String who[6]; bool home[6] = {false}; int whoN = 0;
  String newName; uint32_t newAt = 0, at = 0; };
extern Uni* uniP;
#define uni (*uniP)
 void uniLoop(); void uniForce(); String uniStatus();   // pełny wynik sprawdzenia dla panelu (JSON)
// Sport: TheSportsDB (darmowy klucz testowy „123”) – ostatni wynik i następny mecz wybranych drużyn
struct SportT { String id, name, lh, la, nh, na, lg, nid, lst, lprog; int hs = -1, as = -1, lhs = -1, las = -1; long ld = 0; time_t nt = 0; bool ok = false, live = false; uint32_t lat = 0; };   // l* = mecz na żywo

extern SportT (*sport_p)[3];
#define sport (*sport_p)
 extern int sportN; void sportLoop();
// Ostrzeżenia pogodowe: k = r deszcz, s śnieg, b burza, w wiatr, f przymrozek, i IMGW; a tytuł, b opis, c dopisek, lv stopień
struct WxAl { char k = 'r'; String a, b, c; int lv = 0; }; 

extern WxAl (*wxAl_p)[6];
#define wxAl (*wxAl_p)
 extern int wxAlN; void alertsLoop();
void metStart(int i); void metLoop(); bool dayOff(time_t t);   // zapasowa pogoda; dayOff = weekend albo święto w Polsce
// Social: Twitch (na żywo, obserwujący – klucz aplikacji), Steam (w co grasz – klucz Web API), podcast (kanał RSS)
struct Social { bool twOk = false, twLive = false; long twFol = -1, twView = 0; String twGame, twTitle, twErr;
  bool stOk = false; String stName, stGame; int stState = 0; uint32_t stSince = 0; String stErr;
  bool podOk = false; String podShow, podTitle, podDate, podErr; int podMin = 0; };

extern Social (*soc_p);
#define soc (*soc_p)
 void socialLoop();
struct NewsSrc { String url, name, show, err, t[5], h[5]; int n = 0; bool ok = false; uint32_t at = 0, gap = 0; }; enum { NEWS_MAX = 6 }; extern NewsSrc* news; extern int newsN; void newsLoop(); void newsAdopt(const String& url);   // wiadomości RSS (news.cpp)
bool rssRead(const String& url, const char* lab, int want, String& x, bool& pod, String& err); String rssTag(const String& x, const char* t, int from = 0); String rssText(const String& x, const char* t);
// Kalendarze iCal (linki z panelu): najbliższe wydarzenia na 120 dni, co 30 min
struct CalEv { String n; long dn; char k; String o; bool hid; };   // o = nazwa z kalendarza, hid = ukryte w panelu

extern CalEv (*calEv_p)[24];
#define calEv (*calEv_p)
 extern int calN; void calLoop();
constexpr int CAL_MAX = 6;
struct CalItem { char t[72], p[40]; time_t s, e; long d0, d1; bool all, han; uint8_t who, ic, cal; };   // jedno wystąpienie: tytuł, miejsce, pierwszy i ostatni dzień, osoby (bity), ikona
struct CalSrc { bool ok = false; int code = 0, n = 0; String name, err; time_t at = 0;  int kb = 0, sec = 0; }; struct CalWho { String l, n; uint8_t r = 60, g = 190, b = 255; };
extern CalItem* calIt; extern int calItN; 

extern CalSrc (*calSrc_p)[CAL_MAX];
#define calSrc (*calSrc_p)
 extern int calSrcN; 

extern CalWho (*calWho_p)[6];
#define calWho (*calWho_p)
 extern int calWhoN; extern volatile bool calBusy; extern uint32_t calAt;
void calForce(); void kIcon(int i, int cx, int cy, int k); const char* calIconId(int i); uint8_t calIcon(const String& title); String calJson();
// Dodatki: imieniny (nameday.abalin.net), rowery MEVO (GBFS), komunikaty ZTM Gdańsk, aktualizacja z manifestu
struct Extras { struct Bike { String id, n, a; int bikes = -1, ebikes = 0, docks = 0; } bike[3]; int bikeN = 0; uint32_t bikeAt = 0;
  String alert[4]; int alertN = 0; String updVer, updUrl, updErr; bool updNew = false; uint32_t updAt = 0; };

extern Extras ext;
 void extrasLoop(); void updCheckNow(bool install); extern volatile int updReq;
// UniFi: łącze (z bramy) i kamery Protect
struct UniWan { bool ok = false; float rx = 0, tx = 0; String gw; float cpu = 0, mem = 0; long upt = 0; int prot = 0, camOn = 0, cam = 0; String camName[12]; bool camUp[12] = {false}; };   // prot: kod HTTP z Protect
struct UniIsp { bool ok = false; String name; uint16_t lat[96] = {0}; bool bad[96] = {false}; int last = 0, maxL = 0, down = 0; float avg = 0, loss = 0; uint16_t dn[288] = {0}, up[288] = {0}; bool sp = false; };   // 24 h: opóźnienie co 15 min, ruch co 5 min (jednostka 20 kbit/s)
struct UniTraf { float rx[60], tx[60]; uint32_t at[60]; int n = 0; };   // ostatnie próbki z czasem (millis)
// ruch w internecie z ostatniej doby, własne odczyty bramy: średnie co 5 min (jednostka 20 kbit/s, 65535 = brak); indeks = numer pięciominutówki % 288
struct UniDayT { uint16_t rx[288], tx[288]; uint32_t slot = 0; }; 

extern UniDayT (*uday_p);
#define uday (*uday_p)
 void udayAdd(float rx, float tx); void udaySave(); void udayLoad();
extern UniWan uwan; 

extern UniIsp (*uisp_p);
#define uisp (*uisp_p)
 

extern UniTraf (*utraf_p);
#define utraf (*utraf_p)
 

extern UniTraf (*ulive_p);
#define ulive (*ulive_p)
 extern uint32_t spdAt; extern volatile uint32_t lvN, lvCh; extern volatile uint16_t lvEv;
