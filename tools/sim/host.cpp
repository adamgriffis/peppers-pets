// Renders frames of the firmware's pets on a PC, for checking the port against the emulator.
//   tools/sim/build.sh && tools/sim/render out_dir
#include "Arduino.h"
#include "../../firmware/src/gfx.h"
#include "../../firmware/src/world.h"
#include "../../firmware/src/assets.h"
#include <string>
#include <vector>

SerialShim Serial;
static uint32_t fakeMs = 0;
uint32_t millis() { return fakeMs; }
uint32_t micros() { return fakeMs * 1000; }
static std::mt19937 rng(12345);
uint32_t esp_random() { return rng(); }
void playHowl() {}
void crunch(float, float) {}

Assets art;
static const uint16_t* loadBin(const std::string& path) {
  FILE* f = fopen(path.c_str(), "rb"); if (!f) { ::printf("missing %s\n", path.c_str()); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  uint16_t* p = (uint16_t*)malloc(n); fread(p, 1, n, f); fclose(f); return p;
}
std::string assetDir = "firmware/assets/";
void loadAssets() {
  art.reefScr = loadBin(assetDir + "reef_scr.bin"); art.reefHolo = loadBin(assetDir + "reef_holo.bin");
  art.forestDay = loadBin(assetDir + "forest_day.bin"); art.forestNight = loadBin(assetDir + "forest_night.bin");
  art.forestHolo = loadBin(assetDir + "forest_holo.bin"); art.wolfSheet = loadBin(assetDir + "wolf_sheet.bin");
  art.drakeSheet = loadBin(assetDir + "drake_sheet.bin");
}

static void savePPM(LGFX_Sprite& s, const std::string& path) {
  FILE* f = fopen(path.c_str(), "wb"); fprintf(f, "P6 %d %d 255\n", SCR_W, SCR_H);
  uint16_t* b = (uint16_t*)s.getBuffer();
  for (int i = 0; i < SCR_W * SCR_H; i++) {
    uint16_t v = (uint16_t)((b[i] << 8) | (b[i] >> 8));
    uint8_t px[3] = {(uint8_t)(((v >> 11) & 31) * 255 / 31), (uint8_t)(((v >> 5) & 63) * 255 / 63), (uint8_t)((v & 31) * 255 / 31)};
    fwrite(px, 1, 3, f);
  }
  fclose(f);
}

int main(int argc, char** argv) {
  std::string out = argc > 1 ? argv[1] : "frames";
  if (argc > 2) assetDir = argv[2];
  Serial.quiet = false;
  LGFX_Sprite spr; spr.setColorDepth(16);
  if (!spr.createSprite(SCR_W, SCR_H)) { ::printf("sprite alloc failed\n"); return 1; }
  g.s = &spr; loadAssets();
  struct Shot { float at; const char* name; };
  for (int pk = 0; pk < NPETS; pk++) for (int hv = 0; hv < 2; hv++) {
    holo = hv; lights = true; kind = (PetKind)pk; t = 0; fakeMs = 0;
    worldInit();
    const char* pn[NPETS] = {"octo", "wolf", "dragon", "ant", "drake"};
    double total = 0; int frames = 0;
    for (int f = 0; f < 30 * 70; f++) {
      float sec = f / 30.f; fakeMs = (uint32_t)(sec * 1000);
      if (f == 30 * 4) actFeed();
      if (f == 30 * 14) actPlay();
      if (f == 30 * 24) { if (pk >= 3) actCombo(); else actCrab(); }
      if (f == 30 * 33 && pk == DRAKE) actCrab();  // the dragon's sheep
      if (f == 30 * 40) actPet();
      if (f == 30 * 52) actLights();
      step(1 / 30.f); draw(); frames++;
      static const int at[] = {2, 6, 10, 16, 20, 27, 32, 36, 38, 41, 50, 58, 66};
      for (int a : at) if (f == a * 30) {
        char p[256]; snprintf(p, sizeof p, "%s/%s_%s_%02ds.ppm", out.c_str(), pn[pk], hv ? "holo" : "screen", a); savePPM(spr, p);
      }
    }
  }
  return 0;
}
