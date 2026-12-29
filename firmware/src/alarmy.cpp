// DeskDots: sygnały z UniFi Alarm Managera → rodzaj powiadomienia, napis i szczegóły.
// Protect wysyła {"alarm":{"name","triggers":[{"key","device"}]}}, Network {"app":"network","name":"New WiFi Client Connected","message","parameters":{"UNIFI…"}} albo starsze {"events":[{"alert_key","id"}]}.
#include "app.h"
#include "nt_unifi.h"
struct Rule { const char *w, *k; };   // wszystkie słowa muszą wystąpić (od początku słowa); pierwsza pasująca reguła wygrywa
static const Rule NET[] = {
  {"matter batter","mon.mbat"},{"matter disconnect","mon.mdis"},{"matter connect","mon.mcon"},
  {"site vpn","sysn.s2s"},{"vpn tunnel","sysn.s2s"},{"vpn disconnect","sysn.vdis"},{"teleport disconnect","sysn.vdis"},{"vpn","sysn.vcon"},{"teleport","sysn.vcon"},
  {"new client","mon.new"},{"roam","mon.roam"},{"client disconnect","mon.dis"},{"client connect","mon.con"},
  {"port drop","sysn.pdrop"},{"ap drop","sysn.drop"},{"high traffic","mon.traf"},{"endpoint","mon.rep"},{"port anomal","mon.port"},
  {"internet restor","inet.back"},{"wan restor","inet.back"},{"internet online","inet.back"},{"internet connect","inet.back"},{"internet back","inet.back"},{"internet recover","inet.back"},
  {"latency","inet.lat"},{"packet loss","inet.loss"},{"5g","inet.sim"},{"sim status","inet.sim"},{"public ip","inet.ip"},{"data limit","inet.cap"},{"data usage","inet.cap"},{"subnet","inet.sub"},
  {"internet","inet.down"},{"wan","inet.down"},{"failover","inet.down"},
  {"poe","pow.poe"},{"po insufficient","pow.poe"},{"ups capacity","pow.upsx"},{"ups exceed","pow.upsx"},{"ups overload","pow.upsx"},{"ups","pow.ups"},{"multiple cycled","pow.cycm"},{"power cycle","pow.cyc"},{"reboot","pow.cyc"},{"restarted","pow.cyc"},{"relay","pow.rel"},{"power supply","pow.psu"},
  {"firewall","sec.fw"},{"guard quarantine","sysn.quar"},{"quarantine","sysn.quar"},{"guard","sec.guard"},{"impersonat","sysn.imp"},{"rogue","sysn.imp"},{"threat","sec.thr"},{"intrusion","sec.thr"},{"honeypot","sec.thr"},
  {"gateway config","sysn.gwf"},{"accessed","sysn.acc"},{"admin access","sysn.acc"},{"admin login","sysn.acc"},{"signed in","sysn.acc"},{"config","sysn.cfg"},{"settings","sysn.cfg"},
  {"fan","sysn.fan"},{"mac critical","sysn.macf"},{"mac full","sysn.macf"},{"mac table","sysn.mac"},{"adopt","sysn.adopt"},{"port profile","sysn.prof"},{"stack creat","sysn.vsc"},{"stack exten","sysn.vse"},{"stacking","sysn.ring"},{"ring incomplete","sysn.ring"},{"chassis","sysn.mclag"},{"mclag","sysn.mclag"},
  {"radius","sysn.rad"},{"ip conflict","sysn.ipc"},{"network list","sysn.lst"},{"vlan","sysn.vlan"},{"dhcp","sysn.dhcp"},{"routing start","sysn.pbs"},{"routing finish","sysn.pbf"},{"routing end","sysn.pbf"},{"port transmission","sysn.perr"},{"port error","sysn.perr"},{"loop","sysn.loop"},{"stp","sysn.stp"},
  {"dfs","sysn.dfs"},{"radar","sysn.dfs"},{"afc","sysn.afc"},{"channel","sysn.chan"},{"mesh","sysn.mesh"},
  {"device online","sysn.back"},{"device reconnect","sysn.back"},{"device connect","sysn.back"},{"device disconnect","sysn.off"},{"offline","sysn.off"},{"device lost","sysn.off"},{"device update","sysn.upd"},{"firmware","sysn.upd"},{"network updat","sysn.nup"},{"application updat","sysn.nup"}};
static const Rule PRO[] = {
  {"doorbell","pdoor.ring"},{"ring","pdoor.ring"},{"dzwon","pdoor.ring"},{"emergency","pdoor.emerg"},
  {"open for","pdoor.openl"},{"opened for","pdoor.openl"},{"open long","pdoor.openl"},{"open too","pdoor.openl"},{"held open","pdoor.openl"},{"left open","pdoor.openl"},{"closed for","pdoor.closel"},{"close for","pdoor.closel"},
  {"smoke","psen.smoke"},{"carbon","psen.co"},{"cmonx","psen.co"},{"co detect","psen.co"},{"audio glass","psen.glass"},{"glass","psen.glass"},{"audio alarm detect","psen.audio"},{"sensor audio","psen.audio"},{"water","psen.leak"},{"leak","psen.leak"},{"vape","psen.vape"},{"extreme","psen.ext"},{"temperature","psen.ext"},{"humidity","psen.ext"},{"button","psen.btn"},{"relay","psen.relay"},{"batter","psen.bat"},{"sensor tamper","psen.tamp"},{"tamper","pcam.tamp"},
  {"scan","pdoor.scan"},{"nfc","pdoor.scan"},{"fingerprint","pdoor.scan"},{"access granted","pdoor.scan"},{"open","pdoor.open"},{"clos","pdoor.close"},{"drzwi zamk","pdoor.close"},{"drzwi","pdoor.open"},{"door","pdoor.open"},
  {"ai trigger","pcam.ai"},{"person","pcam.person"},{"face","pcam.person"},{"osob","pcam.person"},{"vehicle","pcam.car"},{"license","pcam.car"},{"package","pcam.pkg"},{"paczk","pcam.pkg"},{"animal","pcam.animal"},{"line","pcam.line"},{"loiter","pcam.loit"},{"idle","pcam.idle"},{"sound","pcam.sound"},{"audio","pcam.sound"},{"digital","pcam.din"},{"input","pcam.din"},{"motion","pcam.motion"},
  {"geofence","psite.geo"},{"recording","psite.rec"},{"setting","psite.set"},{"admin","psite.adm"},{"disarm","psite.disarm"},{"arm","psite.arm"},{"application","psite.app"},{"schedule","psite.sched"},{"device","psite.dev"},{"camera","psite.dev"}};
static const Rule UOS[] = {{"shadow","uos.shadow"},{"backup","uos.bak"},{"critical","uos.crit"},{"admin","uos.adm"},{"login","uos.adm"},{"update","uos.upd"}};
static bool has(const String& s, const char* w) { char b[64]; strlcpy(b, w, sizeof b); for (char* p = strtok(b, " "); p; p = strtok(nullptr, " ")) if (s.indexOf(String(" ") + p) < 0) return false; return true; }
template <size_t N> static const char* find(const Rule (&T)[N], const String& s) { for (const Rule& r : T) if (has(s, r.w)) return r.k; return nullptr; }
static String words(const String& t) { String o = " "; for (size_t i = 0; i < t.length(); i++) { char c = t[i]; if (isupper((uint8_t)c) && i && islower((uint8_t)t[i - 1])) o += ' '; o += c == '_' || c == '-' || c == '.' || c == '/' || c == '(' ? ' ' : (char)tolower((uint8_t)c); } return o + " "; }   // sensor_opened, babyCry → osobne słowa
// src: 'n' Network, 'p' Protect, 'o' UniFi OS, 0 nieznane
String uniKind(char src, const String& name) { if (!name.length()) return ""; String s = words(name); const char* k = src == 'o' ? find(UOS, s) : src == 'n' ? find(NET, s) : find(PRO, s); if (!k) k = find(UOS, s); if (!k && src != 'n') k = find(NET, s); if (!k && src != 'p') k = find(PRO, s); return k ? k : ""; }
String notifyGuessKind(String s) { String k = uniKind(0, s); return k.length() ? k : String("uni.other"); }
bool uniImp(const String& k) { for (const NtU& q : NTU) if (k == q.k) return q.imp; return false; }
String uniTitle(const String& k) { if (k == "inet.back") return T("INTERNET WRÓCIŁ","INTERNET IS BACK"); if (k == "sysn.back") return T("SPRZĘT DZIAŁA","DEVICE ONLINE"); for (const NtU& q : NTU) if (k == q.k) return T(q.pl, q.en); return ""; }
static String par(JsonObject p, std::initializer_list<const char*> L) { for (const char* k : L) { String v = p[k] | ""; v.trim(); if (v.length()) return v; } return ""; }
// uzupełnia rodzaj, napis, szczegóły i źródło; zwraca nazwę zdarzenia z sygnału
String uniSignal(JsonDocument& d, String& kind, String& ti, String& tx, String& src) {
  String app = d["app"] | "", name = d["name"] | "", nm = d["alarm"]["name"] | "", key = d["alarm"]["triggers"][0]["key"] | ""; JsonObject p = d["parameters"]; app.toLowerCase();
  if (!key.length() && d["events"][0].is<JsonObject>()) key = String(d["events"][0]["alert_key"] | "") + " " + (d["events"][0]["id"] | ""); key.trim();
  char s = app.indexOf("protect") >= 0 || d["alarm"].is<JsonObject>() ? 'p' : app.indexOf("os") >= 0 ? 'o' : app.length() || d["events"].is<JsonArray>() || !p.isNull() ? 'n' : 0; String ev = key.length() ? key : name;
  if (!kind.length()) kind = uniKind(s, ev); if (!kind.length() && ev.length()) kind = uniKind(s, ev + " " + String(d["message"] | "")); if (!kind.length()) kind = uniKind(s, nm.length() ? nm : ti);
  if (!kind.length()) kind = "uni.other"; if (!ti.length()) ti = uniTitle(kind); if (!src.length()) src = s == 'p' ? "UNIFI PROTECT" : s == 'o' ? "UNIFI OS" : s == 'n' ? "UNIFI NETWORK" : kind[0] == 'p' && kind[1] != 'o' ? "UNIFI PROTECT" : "UNIFI";
  if (!tx.length() && !p.isNull()) { String who = par(p, {"UNIFIclientAlias","UNIFIclientHostname","UNIFIclientName","UNIFIdeviceName","UNIFIvpnUser","UNIFIuserName","UNIFIadmin","UNIFIwanName","UNIFIclientMac"}), wh = par(p, {"UNIFIconnectedToDeviceName","UNIFIlastConnectedToDeviceName","UNIFIwifiName","UNIFInetworkName","UNIFIdeviceIp","UNIFIclientIp"}); tx = who; if (wh.length() && wh != who) tx += (tx.length() ? " · " : "") + wh; }
  if (!tx.length() && nm.length() && nm != ti) tx = nm; if (!tx.length()) { tx = d["message"] | ""; if (!tx.length() && s != 'p') tx = name; }
  if (!ti.length()) { ti = name.length() ? name : nm.length() ? nm : String("UNIFI"); if (tx == ti) tx = d["message"] | ""; if (!tx.length()) tx = T("SYGNAŁ ODEBRANY","SIGNAL RECEIVED"); }
  if (tx.length() > 160) tx = tx.substring(0, 160); return ev.length() ? ev : nm; }
