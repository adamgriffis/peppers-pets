// A small drawing layer with the same calls as the emulator's `g` object.
// It draws into a 320x240 16-bit sprite in PSRAM. Every colour goes through `dim`
// (the lights-off darkening), and a few extras (alpha circles, backdrops,
// sprite-sheet frames, polygons) write to the sprite buffer directly.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#define SCR_W 320
#define SCR_H 240

static inline uint16_t rgb(int r, int g, int b) {
  return (uint16_t)(((r & 248) << 8) | ((g & 252) << 3) | (b >> 3));
}

struct Poly {
  static const int CAP = 160;
  float x[CAP], y[CAP];
  int n = 0;
  void add(float a, float b) {
    if (n < CAP) { x[n] = a; y[n] = b; n++; }
  }
};

struct Gfx {
  LGFX_Sprite* s = nullptr;
  float dim = 1;
  int n = 0;  // draw calls this frame

  uint16_t C(uint16_t c) const;
  void fillScreen(uint16_t c);
  void fillRect(float x, float y, float w, float h, uint16_t c);
  void drawPixel(float x, float y, uint16_t c);
  void fillCircle(float x, float y, float r, uint16_t c);
  void drawCircle(float x, float y, float r, uint16_t c);
  void fillEllipse(float x, float y, float rx, float ry, uint16_t c);
  void fillTriangle(float a, float b, float c2, float d, float e, float f, uint16_t c);
  void drawLine(float a, float b, float c2, float d, uint16_t c);
  void fillArc(float x, float y, float r0, float r1, float a0, float a1, uint16_t c);
  void fillPolygon(const Poly& p, uint16_t c);
  // translucent rectangle, blended into the buffer
  void fillRectA(float x, float y, float w, float h, uint16_t c, float a);
  // translucent circle, blended into the buffer
  void fillCircleA(float x, float y, float r, uint16_t c, float a);
  // a full-height RGB565 backdrop of width iw, drawn at x, with opacity a
  void pushBG(const uint16_t* img, int iw, float x, float a = 1);
  // one sprite-sheet frame (fs x fs, 0 = transparent), optionally mirrored
  void pushFrame(const uint16_t* img, int fs, float x, float y, bool flip);
  // one sprite-sheet frame (fs x fs, 0 = transparent), rotated by ang and zoomed by zx, zy (negative
  // mirrors) about the frame point px, py, which lands on dx, dy: pushRotateZoom in the emulator
  void pushRotateZoom(const uint16_t* img, int fs, float dx, float dy, float ang, float zx, float zy, float px, float py);
  // blend img over an ellipse (the octopus camouflage veil)
  void veil(const uint16_t* img, float cx, float cy, float rx, float ry, float a);
};

extern Gfx g;
