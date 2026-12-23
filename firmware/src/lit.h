// Lit bodies: Pip and Spike are built from tapered capsules in a small height map, not from flat shapes.
// Each capsule adds its height, colour and skin texture; parts melt together over k pixels. litEnd() then
// lights every pixel from the slope of the height map and blends it into the frame with soft edges.
// Same maths as cap() and litEnd() in emulator/index.html.
#pragma once
#include "world.h"
#include "gfx.h"

#define LIT_W 192
#define LIT_H 176
struct LitPx { float z; uint8_t c, r, g, b; };  // height, coverage, colour
struct LitBuf { LitPx* px = nullptr; int x = 0, y = 0, x0 = LIT_W, y0 = LIT_H, x1 = -1, y1 = -1; };
extern LitBuf lit;
struct Skin { float r, g, b, z; };  // what a skin pattern may change at one pixel
struct Node { float x, y, z, r; };  // a capsule end: position, height, radius
struct Light { Col key, sky, fill, rim; float rimK, shine, caust; };

extern float NT[4096];  // a 64x64 tile of smooth noise (0..1) that repeats
static inline float nz2(float u, float v) { return NT[(((int)floorf(v)) & 63) * 64 + (((int)floorf(u)) & 63)]; }
void litInit();
void litBegin(float cx, float cy);
void litEnd(const Light& L);
float caustic(float x, float y);  // ripples of light, 0..1
void sandLight(float k);
Light lightMix(const Light& a, const Light& b, float k);
static inline void tint(Skin& s, Col c, float k) { s.r += (c.r - s.r) * k; s.g += (c.g - s.g) * k; s.b += (c.b - s.b) * k; }
static inline uint8_t u8c(float v) { return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)(v + .5f); }

// skin(s, u, v, q): u along the capsule and v across it in pixels, q = v / radius
template <typename F>
void cap(const Node& a, const Node& b, Col ca, Col cb, float k, F skin, float u0 = 0, float u1 = 0) {
  g.n++;
  if (!lit.px) return;
  float ax = a.x - lit.x, ay = a.y - lit.y, dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy, il = l2 > .0001f ? 1 / l2 : 0;
  float len = sqrtf(l2); if (len == 0) len = 1; float ilen = 1 / len, rm = max(a.r, b.r) + 1;
  int xa = max(1, (int)floorf(min(ax, ax + dx) - rm)), xb = min(LIT_W - 2, (int)ceilf(max(ax, ax + dx) + rm));
  int ya = max(1, (int)floorf(min(ay, ay + dy) - rm)), yb = min(LIT_H - 2, (int)ceilf(max(ay, ay + dy) + rm));
  if (xb < xa || yb < ya) return;
  lit.x0 = min(lit.x0, xa); lit.x1 = max(lit.x1, xb); lit.y0 = min(lit.y0, ya); lit.y1 = max(lit.y1, yb);
  for (int y = ya; y <= yb; y++) {
    LitPx* row = lit.px + y * LIT_W; float py = y - ay;
    for (int x = xa; x <= xb; x++) {
      float px = x - ax, s = (px * dx + py * dy) * il; s = s < 0 ? 0 : s > 1 ? 1 : s;
      float ex = px - dx * s, ey = py - dy * s, d2 = ex * ex + ey * ey, r = a.r + (b.r - a.r) * s;
      if (d2 >= (r + .5f) * (r + .5f)) continue;
      float in = r * r - d2, cov = d2 <= (r - .5f) * (r - .5f) && r > .5f ? 1 : min(1.f, r + .5f - sqrtf(d2));
      float z = a.z + (b.z - a.z) * s + (in > 0 ? sqrtf(in) : 0);
      Skin sk{ca.r + (cb.r - ca.r) * s, ca.g + (cb.g - ca.g) * s, ca.b + (cb.b - ca.b) * s, 0};
      float v = (px * dy - py * dx) * ilen; skin(sk, u0 + (u1 - u0) * s, v, v / r); z += sk.z;
      LitPx& p = row[x];
      if (!p.c) { p.z = z; p.c = max(1, (int)(cov * 255)); p.r = u8c(sk.r); p.g = u8c(sk.g); p.b = u8c(sk.b); continue; }
      float c0 = p.c * (1 / 255.f), z0 = p.z, df = z - z0, w;
      if (k > 0) {
        float e = 1 - fabsf(df) / k; if (e < 0) e = 0;
        w = clampf(.5f + .5f * df / k, 0, 1); p.z = z0 + (max(z, z0) + e * e * k * .25f - z0) * cov;
      } else { w = df > 0 ? 1 : 0; if (df > 0) p.z = z0 + df * cov; }
      w = c0 < cov ? w + (1 - w) * (1 - c0) : w * cov;
      if (w > 0) { p.r = u8c(p.r + (sk.r - p.r) * w); p.g = u8c(p.g + (sk.g - p.g) * w); p.b = u8c(p.b + (sk.b - p.b) * w); }
      if (cov > c0) p.c = (uint8_t)(cov * 255);
    }
  }
}
struct NoSkin { void operator()(Skin&, float, float, float) const {} };
static inline void cap(const Node& a, const Node& b, Col ca, Col cb, float k = 0) { cap(a, b, ca, cb, k, NoSkin()); }
template <typename F>
void ball(float x, float y, float z, float r, Col c, float k, F skin) { Node n{x, y, z, r}; cap(n, n, c, c, k, skin); }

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
