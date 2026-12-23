#include "toon.h"
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

struct ToonPx { float d; uint8_t r, g, b, set; };  // distance to the edge, colour
static ToonPx* px = nullptr;
static int bx0 = SCR_W, by0 = SCR_H, bx1 = -1, by1 = -1;  // what the current part touched
static const float FAR_D = 99, PAD = 2.6f;
static inline uint16_t sw(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }
static inline float unit(float v) { return v <= 0 ? 0 : v >= 1 ? 1 : v; }
static inline uint8_t u8(float v) { return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)(v + .5f); }

void toonInit() {
  if (px) return;
#ifdef ESP_PLATFORM
  px = (ToonPx*)heap_caps_malloc(SCR_W * SCR_H * sizeof(ToonPx), MALLOC_CAP_SPIRAM);
#else
  px = (ToonPx*)malloc(SCR_W * SCR_H * sizeof(ToonPx));
#endif
  if (!px) { Serial.println("No memory for the cartoon bodies"); return; }
  for (int i = 0; i < SCR_W * SCR_H; i++) px[i] = {FAR_D, 0, 0, 0, 0};
}

void tcap(Pt a, float ar, Pt b, float br, Col ca, Col cb, float k) {
  g.n++;
  if (!px) return;
  float dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy, il = l2 > .0001f ? 1 / l2 : 0, m = max(ar, br) + PAD, ik = k > 0 ? .5f / k : 0;
  int xa = max(0, (int)floorf(min(a.x, b.x) - m)), xb = min(SCR_W - 1, (int)ceilf(max(a.x, b.x) + m));
  int ya = max(0, (int)floorf(min(a.y, b.y) - m)), yb = min(SCR_H - 1, (int)ceilf(max(a.y, b.y) + m));
  if (xb < xa || yb < ya) return;
  bx0 = min(bx0, xa); bx1 = max(bx1, xb); by0 = min(by0, ya); by1 = max(by1, yb);
  bool flat = ca.r == cb.r && ca.g == cb.g && ca.b == cb.b;
  for (int y = ya; y <= yb; y++) {
    float py = y - a.y; ToonPx* p = px + y * SCR_W + xa;
    for (int x = xa; x <= xb; x++, p++) {
      float qx = x - a.x, s = unit((qx * dx + py * dy) * il), ex = qx - dx * s, ey = py - dy * s, r = ar + (br - ar) * s, e2 = ex * ex + ey * ey;
      if (e2 > (r + PAD) * (r + PAD)) continue;
      float d = sqrtf(e2) - r, d0 = p->d, h = d < d0 ? 1 : 0; bool first = !p->set;
      if (!first && k > 0) { h = unit(.5f + (d0 - d) * ik); p->d = d0 + (d - d0) * h - k * h * (1 - h); }
      else if (h) p->d = d;
      if (h <= 0) continue;
      float cr = ca.r, cg = ca.g, cbl = ca.b;
      if (!flat) { cr += (cb.r - ca.r) * s; cg += (cb.g - ca.g) * s; cbl += (cb.b - ca.b) * s; }
      if (first || h >= 1) { p->r = u8(cr); p->g = u8(cg); p->b = u8(cbl); p->set = 1; }
      else { p->r = u8(p->r + (cr - p->r) * h); p->g = u8(p->g + (cg - p->g) * h); p->b = u8(p->b + (cbl - p->b) * h); }
    }
  }
}

void dab(float x, float y, float rx, float ry, Col c, float a, float rot) {
  g.n++;
  if (!px) return;
  float m = max(rx, ry) + 1, lo = min(rx, ry), ca = cosf(rot), sa = sinf(rot), ix = 1 / rx, iy = 1 / ry;
  int xa = max(bx0, (int)floorf(x - m)), xb = min(bx1, (int)ceilf(x + m)), ya = max(by0, (int)floorf(y - m)), yb = min(by1, (int)ceilf(y + m));
  for (int py = ya; py <= yb; py++)
    for (int qx = xa; qx <= xb; qx++) {
      ToonPx& p = px[py * SCR_W + qx]; if (p.d > 1) continue;
      float dx = qx - x, dy = py - y, u = (dx * ca + dy * sa) * ix, v = (dy * ca - dx * sa) * iy, k = unit((1 - sqrtf(u * u + v * v)) * lo + .5f) * a;
      if (k <= 0) continue;
      p.r = u8(p.r + (c.r - p.r) * k); p.g = u8(p.g + (c.g - p.g) * k); p.b = u8(p.b + (c.b - p.b) * k);
    }
}

void toonEnd(const ToonInk& o) {
  g.n++;
  int x0 = bx0, y0 = by0, x1 = bx1, y1 = by1; bx0 = SCR_W; by0 = SCR_H; bx1 = by1 = -1;
  if (!px || x1 < x0) return;
  uint16_t* buf = (uint16_t*)g.s->getBuffer();
  int hx = (int)floorf(o.sx * .7f + .5f), hy = (int)floorf(o.sy * .7f + .5f); bool line = o.w > 0;
  const float tr = o.tint.r * g.dim, tg = o.tint.g * g.dim, tb = o.tint.b * g.dim;
  for (int y = y0; y <= y1; y++) {
    ToonPx* p = px + y * SCR_W + x0; uint16_t* d = buf + y * SCR_W + x0;
    for (int x = x0; x <= x1; x++, p++, d++) {
      float e = p->d; if (e >= o.w + .5f) continue;
      float a = unit(o.w + .5f - e), f = unit(.5f - e), r = p->r, gg = p->g, b = p->b;
      if (f > 0) {
        float s = 0;
        if (o.sh > 0) { float q = x + o.sx <= x1 && y + o.sy <= y1 ? p[o.sy * SCR_W + o.sx].d : FAR_D; s = unit((q + .8f) * .6f) * o.sh; r *= 1 - s * .42f; gg *= 1 - s * .5f; b *= 1 - s * .36f; }
        if (o.hi > 0 && s <= 0) { float q = x - hx >= x0 && y - hy >= y0 ? p[-hy * SCR_W - hx].d : FAR_D, l = unit((q + .8f) * .6f) * o.hi; r += (255 - r) * l; gg += (255 - gg) * l; b += (255 - b) * l; }
      }
      if (line && f < 1) { r = o.ink.r + (r - o.ink.r) * f; gg = o.ink.g + (gg - o.ink.g) * f; b = o.ink.b + (b - o.ink.b) * f; }
      r *= tr; gg *= tg; b *= tb;
      if (a < 1) { uint16_t c = sw(*d); float r0 = (c >> 8) & 248, g0 = (c >> 3) & 252, b0 = (c << 3) & 248; r = r0 + (r - r0) * a; gg = g0 + (gg - g0) * a; b = b0 + (b - b0) * a; }
      *d = sw(rgb(u8(r), u8(gg), u8(b)));
    }
  }
  // clear only after the whole part is drawn: the shade looks at the rows below
  for (int y = y0; y <= y1; y++) { ToonPx* p = px + y * SCR_W + x0; for (int x = x0; x <= x1; x++, p++) { p->d = FAR_D; p->set = 0; } }
}
