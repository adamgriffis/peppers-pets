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
  const uint16_t* wolfSheet;   // WOLF_FRAMES frames of WOLF_FRAME x WOLF_FRAME
  const uint16_t* drakeSheet;  // 16 frames of 96x96, row by row (walk, sit, fly, sleep/breath/startled)
};
extern Assets art;
void loadAssets();
