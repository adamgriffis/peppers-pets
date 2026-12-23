// Light in the scenes: ripples of sunlight on the reef sand, and soft shadows that lie along the ground.
// Same maths as caustic(), sandLight() and groundShadow() in emulator/index.html.
#pragma once
#include "world.h"
#include "gfx.h"

void lightInit();
float caustic(float x, float y);  // ripples of light, 0..1
void sandLight(float k);

// A soft shadow that lies along the ground under a pet: gy(x) is the ground line.
template <typename F>
void groundShadow(float cx, float rx, float ry, float a, F gy, Col c) {
  uint16_t col = rgbf(c);
  for (int x = (int)ceilf(cx - rx); x <= cx + rx; x++) {
    float e = (x - cx) / rx, q = 1 - e * e; if (q <= 0 || x < 0 || x >= SCR_W) continue;
    float y = gy((float)x), h = ry * sqrtf(q);
    g.fillRectA(x, y - h * .45f, 1, h * 1.3f, col, a * q * .3f); g.fillRectA(x, y - h * .35f, 1, h, col, a * q * .35f); g.fillRectA(x, y - h * .2f, 1, h * .65f, col, a * q * .4f);
  }
}
