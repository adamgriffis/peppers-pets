// Minimal Arduino shim so the pet code builds on a PC for the frame renderer.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <random>
using std::min; using std::max;
#ifndef PI
#define PI 3.14159265358979f
#endif
uint32_t millis();
uint32_t micros();
uint32_t esp_random();
struct SerialShim {
  bool quiet = false;
  void println(const char* s) { if (!quiet) printf("%s\n", s); }
  template <typename... A> void printf(const char* f, A... a) { if (!quiet) ::printf(f, a...); }
};
extern SerialShim Serial;
