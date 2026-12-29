#pragma once
#include <Arduino.h>
struct Preferences { bool begin(const char*, bool = false) { return true; } void end() {} String getString(const char*, const String& d = "") { return d; } size_t putString(const char*, const String&) { return 0; } int getInt(const char*, int d = 0) { return d; } size_t putInt(const char*, int) { return 0; } uint32_t getUInt(const char*, uint32_t d = 0) { return d; } size_t putUInt(const char*, uint32_t) { return 0; } bool getBool(const char*, bool d = false) { return d; } size_t putBool(const char*, bool) { return 0; } };
