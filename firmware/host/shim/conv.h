#pragma once
#include <stdio.h>
static inline char* lltoa(long long v, char* b, int r) { char t[70]; int n = 0; bool g = v < 0; unsigned long long u = g ? -v : v; do { int d = u % r; t[n++] = d < 10 ? '0' + d : 'a' + d - 10; u /= r; } while (u); char* p = b; if (g) *p++ = '-'; while (n) *p++ = t[--n]; *p = 0; return b; }
#define ltoa lltoa
#define utoa lltoa
#define ultoa lltoa
#define ulltoa lltoa
static inline char* dtostrf(double v, int w, unsigned p, char* b) { sprintf(b, "%*.*f", w, (int)p, v); return b; }
