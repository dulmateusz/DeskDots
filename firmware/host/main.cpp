// Rysuje podane ekrany: wejście „id panele ms” albo „!{json powiadomienia} panele ms”, wyjście: surowe klatki RGB
#include <Arduino.h>
#include <ArduinoJson.h>
void demoCfg(JsonDocument& d);
void demoInit(long, time_t); void demoDraw(const char*, int, uint32_t); void demoNote(const char*); extern uint8_t* fb; extern int W;
int main() { setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset(); demoInit(0, 0); for (int i = 0; i < 260; i++) demoDraw("c_big", 3, 34000 + i * 100); static char ln[2000]; while (fgets(ln, sizeof ln, stdin)) { if (ln[0] == '=') { JsonDocument d; if (!deserializeJson(d, (const char*)ln + 1)) demoCfg(d); continue; } char* e = ln + strlen(ln); while (e > ln && (e[-1] == '\n' || e[-1] == ' ')) *--e = 0; char* b = strrchr(ln, ' '); if (!b) continue; unsigned ms = atol(b + 1); *b = 0; char* a = strrchr(ln, ' '); if (!a) continue; int p = atoi(a + 1); *a = 0; if (ln[0] == '!') { demoDraw("!", p, ms - 1); demoNote(ln + 1); } demoDraw(ln[0] == '!' ? "!" : ln, p, ms); fwrite(fb, 1, W * 64 * 3, stdout); } }
