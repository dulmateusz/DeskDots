// Podstawka zamiast Arduino: pozwala skompilować ekrany urządzenia na komputerze (miniatury) i do WebAssembly (symulator).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <cmath>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <algorithm>
#include <functional>
#include <new>
#include <sys/time.h>
template <class A, class B> static inline auto min(A a, B b) { using C = decltype(a < b ? a : b); return (C)a < (C)b ? (C)a : (C)b; }
template <class A, class B> static inline auto max(A a, B b) { using C = decltype(a < b ? a : b); return (C)a > (C)b ? (C)a : (C)b; }
#define itoa lltoa
#define memcpy_P memcpy
int hostTod(struct timeval* t, void*);
#define gettimeofday hostTod
#ifndef __wasm__
using std::isnan;
#endif
#undef PI
#define PI 3.1415926535897932384626433832795f
#define PROGMEM
#define F(x) x
#define constrain(a, lo, hi) ((a) < (lo) ? (lo) : ((a) > (hi) ? (hi) : (a)))
#define ESP_IDF_VERSION_VAL(a, b, c) 0
#include "conv.h"
#include "WString.h"
uint32_t hostMs(); time_t hostNow();
static inline uint32_t millis() { return hostMs(); }
static inline uint32_t micros() { return hostMs() * 1000; }
static inline void delay(int) {}
static inline uint32_t esp_random() { static uint32_t s = 2463534242u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static inline long random(long a) { return a > 0 ? (long)(esp_random() % (uint32_t)a) : 0; }
static inline long random(long a, long b) { return a + random(b - a); }
static inline time_t hostTime(time_t* p) { time_t t = hostNow(); if (p) *p = t; return t; }
#define time(x) hostTime(x)
static inline float temperatureRead() { return 45; }
struct IPAddress { uint8_t b[4]; IPAddress(int a = 0, int c = 0, int d = 0, int e = 0) : b{(uint8_t)a, (uint8_t)c, (uint8_t)d, (uint8_t)e} {} String toString() const { return String(b[0]) + "." + b[1] + "." + b[2] + "." + b[3]; } uint8_t operator[](int i) const { return b[i]; } };
struct HSer { template <class... A> void printf(const char*, A...) {} template <class A> void println(A) {} void println() {} template <class A> void print(A) {} }; extern HSer Serial;
struct HEsp { uint32_t getFreeHeap() { return 182000; } uint32_t getMinFreeHeap() { return 142000; } uint32_t getFreePsram() { return 6100000; } uint32_t getPsramSize() { return 8388608; } uint32_t getHeapSize() { return 320000; } }; extern HEsp ESP;
#define MALLOC_CAP_SPIRAM 0
#define MALLOC_CAP_8BIT 0
#define MALLOC_CAP_INTERNAL 0
static inline void* heap_caps_malloc(size_t n, int) { return malloc(n); }
static inline void* heap_caps_calloc(size_t n, size_t s, int) { return calloc(n, s); }
static inline void heap_caps_free(void* p) { free(p); }
static inline size_t heap_caps_get_free_size(int) { return 95000; }
static inline size_t heap_caps_get_largest_free_block(int) { return 60000; }
static inline void* ps_malloc(size_t n) { return malloc(n); }
static inline void* ps_calloc(size_t n, size_t s) { return calloc(n, s); }
enum esp_reset_reason_t { ESP_RST_POWERON, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_BROWNOUT }; static inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_POWERON; }
