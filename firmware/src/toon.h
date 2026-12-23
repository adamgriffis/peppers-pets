// Cartoon bodies: Pip and Spike are cartoon shapes with one clean outline. A body part is a few tapered capsules
// that melt into one distance field over the screen: below 0 is inside, above 0 is outside. dab() paints spots,
// stripes and bellies that never spill over the edge. toonEnd() then draws the part in one pass: a dark outline,
// the flat colour, and one band of shade on the side away from the light, all with smooth edges.
// Same maths as tcap(), dab() and toonEnd() in emulator/index.html.
#pragma once
#include "world.h"
#include "gfx.h"

struct Pt { float x, y; };
struct ToonInk {
  Col ink{0, 0, 0}; float w = 0;    // outline colour and width; width 0 draws no outline
  int sx = 0, sy = 0; float sh = 0; // how far the shade reaches in from the lower right, and its strength
  float hi = 0;                     // light along the upper left
  Col tint{1, 1, 1};                // the light in the scene
};
void toonInit();
void tcap(Pt a, float ar, Pt b, float br, Col ca, Col cb, float k = 0);  // capsule from a to b, melting over k pixels
static inline void tball(Pt a, float r, Col c, float k = 0) { tcap(a, r, a, r, c, c, k); }
void dab(float x, float y, float rx, float ry, Col c, float a = 1, float rot = 0);
void toonEnd(const ToonInk& o);
