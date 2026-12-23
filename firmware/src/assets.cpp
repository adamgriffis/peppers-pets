#include "assets.h"
#include <Arduino.h>
#include <string.h>

#define EMBED(name)                                              \
  extern const uint8_t _binary_assets_##name##_bin_start[] asm("_binary_assets_" #name "_bin_start"); \
  extern const uint8_t _binary_assets_##name##_bin_end[] asm("_binary_assets_" #name "_bin_end");
EMBED(reef_scr)
EMBED(reef_holo)
EMBED(forest_day)
EMBED(forest_night)
EMBED(forest_holo)
EMBED(desert_day)
EMBED(desert_night)
EMBED(wolf_sheet)
EMBED(wolf_alpha)

Assets art;

// 16-bit loads must be aligned. Embedded files usually are; if one is not,
// copy it into PSRAM once at boot.
static const uint16_t* use(const uint8_t* a, const uint8_t* b, const char* name) {
  size_t len = b - a;
  if (((uintptr_t)a & 1) == 0) return (const uint16_t*)a;
  uint8_t* p = (uint8_t*)ps_malloc(len);
  if (!p) { Serial.printf("No PSRAM for %s\n", name); return (const uint16_t*)(a - 1); }
  memcpy(p, a, len);
  return (const uint16_t*)p;
}
#define USE(name) use(_binary_assets_##name##_bin_start, _binary_assets_##name##_bin_end, #name)

void loadAssets() {
  art.reefScr = USE(reef_scr);
  art.reefHolo = USE(reef_holo);
  art.forestDay = USE(forest_day);
  art.forestNight = USE(forest_night);
  art.forestHolo = USE(forest_holo);
  art.desertDay = USE(desert_day);
  art.desertNight = USE(desert_night);
  art.wolfSheet = USE(wolf_sheet);
  art.wolfAlpha = _binary_assets_wolf_alpha_bin_start;
}
