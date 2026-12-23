// Art linked into flash by board_build.embed_files (see platformio.ini).
// Regenerate the .bin files from the emulator with tools/extract_assets.py.
#pragma once
#include <stdint.h>

struct Assets {
  const uint16_t* reefScr;     // 320x240
  const uint16_t* reefHolo;    // 320x240
  const uint16_t* forestDay;   // 360x240
  const uint16_t* forestNight; // 360x240
  const uint16_t* forestHolo;  // 360x240
  const uint16_t* desertDay;   // 320x240
  const uint16_t* desertNight; // 320x240
  const uint16_t* wolfSheet;   // WOLF_FRAMES frames of WOLF_FRAME x WOLF_FRAME
  const uint8_t* wolfAlpha;    // the same frames' alpha, 4 bits a pixel, low half first
};
extern Assets art;
void loadAssets();
