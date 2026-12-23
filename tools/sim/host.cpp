// Renders frames of the firmware's pets on a PC, for checking the port against the emulator.
//   tools/sim/build.sh && tools/sim/render out_dir
#include "Arduino.h"
#include "../../firmware/src/gfx.h"
#include "../../firmware/src/world.h"
#include "../../firmware/src/assets.h"
#include "../../firmware/src/config.h"
#include "../../firmware/src/ui.h"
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
void playAlarm() {}
void playChime() {}
void nextPet() { setPet((PetKind)((kind + 1) % 3)); }
// net.cpp stand-ins: no WiFi on the PC. WX=<0..6> in the environment picks the weather.
#include "../../firmware/src/net.h"
const char* const WX_NAMES[WX_COUNT] = {"clear", "cloudy", "foggy", "drizzle", "rain", "snow", "a thunderstorm"};
static int simWx() { const char* e = getenv("WX"); return e ? atoi(e) : -1; }
Wx weatherNow() { return simWx() < 0 ? WX_CLEAR : (Wx)simWx(); }
bool weatherKnown() { return simWx() >= 0; }
float weatherTempC() { return 12; }
int weatherTest() { return simWx(); }
bool netClock(struct tm&) { return false; }
time_t netNow() { return 0; }
const char* builtInNote() { return "Daddy loves you"; }
const char* tankName() { return ""; }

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
  art.forestHolo = loadBin(assetDir + "forest_holo.bin"); art.wolfSheet = loadBin(assetDir + "wolf_sheet.bin"); art.wolfAlpha = (const uint8_t*)loadBin(assetDir + "wolf_alpha.bin");
  art.desertDay = loadBin(assetDir + "desert_day.bin"); art.desertNight = loadBin(assetDir + "desert_night.bin");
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
  // tools/sim/render out_dir assets_dir wx : one frame of every weather in each scene, and a love note
  if (argc > 3 && std::string(argv[3]) == "wx") {
    const char* pn[3] = {"octo", "wolf", "dragon"};
    for (int pk = 0; pk < 3; pk++) for (int hv = 0; hv < 2; hv++) for (int w = 0; w <= WX_COUNT; w++) {
      char e[8]; snprintf(e, sizeof e, "%d", w < WX_COUNT ? w : 0); setenv("WX", e, 1);
      holo = hv; lights = true; kind = (PetKind)pk; t = 0; fakeMs = 0; worldInit();
      for (int f = 0; f < 30 * 5; f++) {
        fakeMs = f * 1000 / 30;
        if (w == WX_COUNT && f == 30 * 4) showNote("Goodnight, sleep tight <3");
        step(1 / 30.f); draw();
      }
      char p[256]; snprintf(p, sizeof p, "%s/%s_%s_%s.ppm", out.c_str(), pn[pk], hv ? "holo" : "screen", w < WX_COUNT ? WX_NAMES[w] : "note"); savePPM(spr, p);
    }
    return 0;
  }
  // tools/sim/render out_dir assets_dir ui : the corner tab, then the touch toolbar, for each pet (lights on and off)
  if (argc > 3 && std::string(argv[3]) == "ui") {
    const char* pn[3] = {"octo", "wolf", "dragon"};
    for (int pk = 0; pk < 3; pk++) for (int lt = 1; lt >= 0; lt--) {
      holo = false; lights = true; kind = (PetKind)pk; t = 0; fakeMs = 0; worldInit();
      for (int f = 0; f < 30 * 5; f++) {
        fakeMs = f * 1000 / 30;
        if (f == 30 * 2 && !lt) actLights();
        if (f == 30 * 3 && !UI_BAR_ALWAYS) uiTap(SCR_W - 10, SCR_H - 10);
        if (f == 30 * 3 && UI_BAR_ALWAYS && !lt && pk == 0) uiTap(SCR_W - 20, SCR_H - 55);  // collapse it once
        step(1 / 30.f); uiStep(1 / 30.f); draw();
        if (lt && f == 30 * 3 - 1) { char p[256]; snprintf(p, sizeof p, "%s/%s_tab.ppm", out.c_str(), pn[pk]); savePPM(spr, p); }
      }
      char p[256]; snprintf(p, sizeof p, "%s/%s_bar_%s.ppm", out.c_str(), pn[pk], lt ? "day" : "night"); savePPM(spr, p);
      while (uiOpen() && !UI_BAR_ALWAYS) { step(1 / 30.f); uiStep(1 / 30.f); }  // let it hide before the next run
      for (int f = 0; f < 30; f++) uiStep(1 / 30.f);
    }
    return 0;
  }
  struct Shot { float at; const char* name; };
  for (int pk = 0; pk < 3; pk++) for (int hv = 0; hv < 2; hv++) {
    holo = hv; lights = true; kind = (PetKind)pk; t = 0; fakeMs = 0;
    worldInit();
    const char* pn[3] = {"octo", "wolf", "dragon"};
    double total = 0; int frames = 0;
    for (int f = 0; f < 30 * 70; f++) {
      float sec = f / 30.f; fakeMs = (uint32_t)(sec * 1000);
      if (f == 30 * 4) actFeed();
      if (f == 30 * 14) actPlay();
      if (f == 30 * 24) actCrab();
      if (f == 30 * 40) actPet();
      if (f == 30 * 52) actLights();
      step(1 / 30.f); draw(); frames++;
      static const int at[] = {2, 6, 10, 16, 20, 27, 32, 41, 50, 58, 66};
      for (int a : at) if (f == a * 30) {
        char p[256]; snprintf(p, sizeof p, "%s/%s_%s_%02ds.ppm", out.c_str(), pn[pk], hv ? "holo" : "screen", a); savePPM(spr, p);
      }
    }
  }
  return 0;
}
