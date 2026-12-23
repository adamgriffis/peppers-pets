#include "lit.h"
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

LitBuf lit;
float NT[4096];
static float SINT[1024];  // sine table: the light ripples need thousands of sines a frame
static inline float fsin(float a) { return SINT[((int)floorf(a * (1024 / TAU))) & 1023]; }
static inline uint16_t sw(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

static float latt(uint32_t x, uint32_t y, uint32_t s) {
  uint32_t n = x * 374761393u + y * 668265263u + s * 974711u;
  n = (n ^ (n >> 13)) * 1274126177u;
  return (float)((n ^ (n >> 16)) / 4294967296.0);
}
void litInit() {
  if (lit.px) return;
#ifdef ESP_PLATFORM
  lit.px = (LitPx*)heap_caps_calloc(LIT_W * LIT_H, sizeof(LitPx), MALLOC_CAP_SPIRAM);
#else
  lit.px = (LitPx*)calloc(LIT_W * LIT_H, sizeof(LitPx));
#endif
  if (!lit.px) Serial.println("No memory for the lit bodies");
  for (int i = 0; i < 1024; i++) SINT[i] = sinf(i * TAU / 1024);
  for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
    float v = 0;
    for (int o = 0; o < 2; o++) {
      int c = o ? 4 : 8, m = 64 / c, ix = x / c, iy = y / c; float w = o ? .38f : .62f, fx = (float)x / c - ix, fy = (float)y / c - iy;
      fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
      float p = latt(ix, iy, c), q = latt((ix + 1) % m, iy, c), r = latt(ix, (iy + 1) % m, c), s = latt((ix + 1) % m, (iy + 1) % m, c);
      float top = p + (q - p) * fx, bot = r + (s - r) * fx; v += w * (top + (bot - top) * fy);
    }
    NT[y * 64 + x] = v;
  }
}
void litBegin(float cx, float cy) {
  if (lit.px) for (int y = lit.y0; y <= lit.y1; y++) memset(lit.px + y * LIT_W + lit.x0, 0, (lit.x1 - lit.x0 + 1) * sizeof(LitPx));  // only what the last body touched
  lit.x = (int)floorf(cx + .5f) - LIT_W / 2; lit.y = (int)floorf(cy + .5f) - LIT_H / 2;
  lit.x0 = LIT_W; lit.y0 = LIT_H; lit.x1 = lit.y1 = -1;
}
float caustic(float x, float y) {
  float s = fsin(x * .105f + y * .21f + t * .9f) + fsin(x * .067f - y * .16f - t * .7f) + .6f * fsin(x * .17f + t * 1.3f);
  return max(0.f, 1 - fabsf(s) * 1.7f);
}
Light lightMix(const Light& a, const Light& b, float k) {
  return {mix(a.key, b.key, k), mix(a.sky, b.sky, k), mix(a.fill, b.fill, k), mix(a.rim, b.rim, k), a.rimK + (b.rimK - a.rimK) * k, a.shine + (b.shine - a.shine) * k, a.caust + (b.caust - a.caust) * k};
}
void litEnd(const Light& L) {
  g.n++;
  if (!lit.px || lit.x1 < lit.x0) return;
  uint16_t* buf = (uint16_t*)g.s->getBuffer();
  const float lx = -.42f, ly = -.74f, lz = .525f;
  int ya = max(lit.y0, -lit.y), yb = min(lit.y1, SCR_H - 1 - lit.y), xa = max(lit.x0, -lit.x), xb = min(lit.x1, SCR_W - 1 - lit.x);
  for (int y = ya; y <= yb; y++) {
    uint16_t* d = buf + (y + lit.y) * SCR_W + lit.x;
    for (int x = xa; x <= xb; x++) {
      const LitPx* p = lit.px + y * LIT_W + x; if (!p->c) continue;
      const float z = p->z; bool ha, hb;
      auto slope = [&](const LitPx* q, bool& ok) { float v = q->z - z; ok = q->c >= 102 && v <= 4 && v >= -4; return v; };
      float a = slope(p - 1, ha), b = slope(p + 1, hb), gx = ha ? (hb ? (b - a) * .5f : -a) : hb ? b : 0;
      a = slope(p - LIT_W, ha); b = slope(p + LIT_W, hb); float gy = ha ? (hb ? (b - a) * .5f : -a) : hb ? b : 0;
      gx = clampf(gx, -2.5f, 2.5f); gy = clampf(gy, -2.5f, 2.5f);
      float q = 1 / sqrtf(gx * gx + gy * gy + 1), nx = -gx * q, ny = -gy * q, ao = 0;
      // contact shade: neighbours that stand higher take light away
      auto occ = [&](int dx, int dy) {
        if (x + dx < 0 || x + dx >= LIT_W || y + dy < 0 || y + dy >= LIT_H) return;
        const LitPx* n = p + dy * LIT_W + dx; if (n->c > 102) { float v = n->z - z - 1.5f; if (v > 0) ao += v < 5 ? v : 5; }
      };
      occ(-3, 0); occ(3, 0); occ(0, -3); occ(0, 2);
      ao = 1 - min(.5f, ao * .05f);
      float df = nx * lx + ny * ly + q * lz, k = max(0.f, df * .8f + .2f), up = .5f - .5f * ny;
      if (L.caust > 0 && ny < 0) k += L.caust * -ny * caustic(lit.x + x, lit.y + y);
      float sp = max(0.f, df * 1.02f - .02f), rm = L.rimK * (1 - q) * (1 - q) * (ny < .2f ? 1 : .35f);
      if (sp > .75f) { float s2 = sp * sp, s4 = s2 * s2, s8 = s4 * s4; sp = L.shine * s8 * s8 * s4 * s2; } else sp = 0;  // to the 22nd power
      uint16_t c = sw(d[x]); int cv = p->c + (p->c >> 7), nc = 256 - cv;  // coverage 0..256
      auto ch = [&](float base, float key, float sky, float fill, float rim) { return (int)(clampf((base * (key * k + sky * up + fill) * ao + 255 * (sp + rm * rim)), 0, 255) * g.dim); };
      int r = ch(p->r, L.key.r, L.sky.r, L.fill.r, L.rim.r), gg = ch(p->g, L.key.g, L.sky.g, L.fill.g, L.rim.g), bb = ch(p->b, L.key.b, L.sky.b, L.fill.b, L.rim.b);
      d[x] = sw(rgb((r * cv + ((c >> 8) & 248) * nc) >> 8, (gg * cv + ((c >> 3) & 252) * nc) >> 8, (bb * cv + ((c << 3) & 248) * nc) >> 8));
    }
  }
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
