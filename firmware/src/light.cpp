#include "light.h"

static float SINT[1024];  // sine table: the light ripples need thousands of sines a frame
// adding a whole number of turns keeps the index positive, so a plain int conversion floors it (floorf is slow here)
static inline float fsin(float a) { return SINT[((int)(a * (1024 / TAU) + 1048576.f)) & 1023]; }
static inline uint16_t sw(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

void lightInit() { for (int i = 0; i < 1024; i++) SINT[i] = sinf(i * TAU / 1024); }
float caustic(float x, float y) {
  float s = fsin(x * .105f + y * .21f + t * .9f) + fsin(x * .067f - y * .16f - t * .7f) + .6f * fsin(x * .17f + t * 1.3f);
  return max(0.f, 1 - fabsf(s) * 1.7f);
}
// Moving ripples of sunlight on the sand at the bottom of the reef.
void sandLight(float k) {
  if (k <= .01f) return;
  g.n++;
  uint16_t* buf = (uint16_t*)g.s->getBuffer();
  const int Y = 220;
  for (int y = 0; y < SCR_H - Y; y++) {
    float f = min(1.f, (y + 1) / 6.f) * k * 46, z = 1.25f - y * .022f; uint16_t* d = buf + (Y + y) * SCR_W;
    for (int x = 0; x < SCR_W; x++) {
      float v = caustic(x * z, (Y + y) * 2.4f) * f; if (v < 1) continue;
      uint16_t c = sw(d[x]); int a = (int)v;
      d[x] = sw(rgb(min(255, ((c >> 8) & 248) + a), min(255, ((c >> 3) & 252) + a), min(255, ((c << 3) & 248) + (int)(v * .8f))));
    }
  }
}
