#include <Arduino.h>
#include "gfx.h"
#include <math.h>

Gfx g;

static inline int R(float v) { return (int)floorf(v + 0.5f); }
static inline uint16_t sw(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

static inline uint16_t scale565(uint16_t c, float k) {
  if (k >= 0.999f) return c;
  int r = (int)(((c >> 11) & 31) * k), gg = (int)(((c >> 5) & 63) * k), b = (int)((c & 31) * k);
  return (uint16_t)((r << 11) | (gg << 5) | b);
}
static inline uint16_t blend565(uint16_t dst, uint16_t src, float a) {
  if (a >= 0.999f) return src;
  int ia = (int)(a * 256), na = 256 - ia;
  int r = (((src >> 11) & 31) * ia + ((dst >> 11) & 31) * na) >> 8;
  int gg = (((src >> 5) & 63) * ia + ((dst >> 5) & 63) * na) >> 8;
  int b = ((src & 31) * ia + (dst & 31) * na) >> 8;
  return (uint16_t)((r << 11) | (gg << 5) | b);
}

uint16_t Gfx::C(uint16_t c) const { return scale565(c, dim); }

void Gfx::fillScreen(uint16_t c) { n++; s->fillScreen(C(c)); }
void Gfx::fillRect(float x, float y, float w, float h, uint16_t c) {
  n++;
  int X = R(x), Y = R(y), Wd = R(w), Ht = R(h);
  if (Wd < 0) { X += Wd; Wd = -Wd; }
  if (Ht < 0) { Y += Ht; Ht = -Ht; }
  if (Wd && Ht) s->fillRect(X, Y, Wd, Ht, C(c));
}
void Gfx::drawPixel(float x, float y, uint16_t c) { n++; s->drawPixel(R(x), R(y), C(c)); }
void Gfx::fillCircle(float x, float y, float r, uint16_t c) { n++; s->fillCircle(R(x), R(y), max(1, R(r)), C(c)); }
void Gfx::drawCircle(float x, float y, float r, uint16_t c) { n++; s->drawCircle(R(x), R(y), max(1, R(r)), C(c)); }
void Gfx::fillEllipse(float x, float y, float rx, float ry, uint16_t c) {
  n++; s->fillEllipse(R(x), R(y), max(1, R(rx)), max(1, R(ry)), C(c));
}
void Gfx::fillTriangle(float a, float b, float c2, float d, float e, float f, uint16_t c) {
  n++; s->fillTriangle(R(a), R(b), R(c2), R(d), R(e), R(f), C(c));
}
void Gfx::drawLine(float a, float b, float c2, float d, uint16_t c) { n++; s->drawLine(R(a), R(b), R(c2), R(d), C(c)); }
void Gfx::fillArc(float x, float y, float r0, float r1, float a0, float a1, uint16_t c) {
  n++; s->fillArc(R(x), R(y), R(r0), R(r1), a0, a1, C(c));
}

// Scanline fill with the non-zero winding rule (the canvas default), so bent
// limb strokes that cross themselves still fill solid.
void Gfx::fillPolygon(const Poly& p, uint16_t c) {
  n++;
  if (p.n < 3) return;
  // static: these are 2.5 KB together, too much for the loop task's stack (drawing is single-threaded)
  static int vx[Poly::CAP], vy[Poly::CAP];
  int y0 = 1 << 30, y1 = -(1 << 30);
  for (int i = 0; i < p.n; i++) {
    vx[i] = R(p.x[i]); vy[i] = R(p.y[i]);
    y0 = min(y0, vy[i]); y1 = max(y1, vy[i]);
  }
  y0 = max(y0, 0); y1 = min(y1, SCR_H - 1);
  uint16_t col = C(c);
  static float xs[Poly::CAP]; static int ws[Poly::CAP];
  for (int y = y0; y <= y1; y++) {
    int m = 0;
    for (int i = 0, j = p.n - 1; i < p.n; j = i++) {
      int ya = vy[j], yb = vy[i];
      if (ya == yb) continue;
      int dir = yb > ya ? 1 : -1;
      int lo = min(ya, yb), hi = max(ya, yb);
      if (y < lo || y >= hi) continue;  // pixel centres sit on integer rows here
      float x = vx[j] + (float)(y - ya) * (vx[i] - vx[j]) / (float)(yb - ya);
      // insertion sort by x
      int k = m++;
      while (k > 0 && xs[k - 1] > x) { xs[k] = xs[k - 1]; ws[k] = ws[k - 1]; k--; }
      xs[k] = x; ws[k] = dir;
    }
    int wind = 0;
    for (int k = 0; k + 1 < m; k++) {
      wind += ws[k];
      if (wind != 0) {
        int xa = (int)ceilf(xs[k]), xb = (int)ceilf(xs[k + 1]) - 1;
        if (xa < 0) xa = 0;
        if (xb > SCR_W - 1) xb = SCR_W - 1;
        if (xb >= xa) s->drawFastHLine(xa, y, xb - xa + 1, col);
      }
    }
  }
}

void Gfx::fillRectA(float x, float y, float w, float h, uint16_t c, float a) {
  n++;
  if (a <= 0.004f) return;
  if (a > 1) a = 1;
  uint16_t col = C(c);
  uint16_t* buf = (uint16_t*)s->getBuffer();
  int xa = max(0, R(x)), xb = min(SCR_W, R(x) + R(w)), ya = max(0, R(y)), yb = min(SCR_H, R(y) + R(h));
  for (int py = ya; py < yb; py++) {
    uint16_t* d = buf + py * SCR_W + xa;
    for (int px = xa; px < xb; px++, d++) *d = sw(blend565(sw(*d), col, a));
  }
}

void Gfx::fillCircleA(float x, float y, float r, uint16_t c, float a) {
  n++;
  if (a <= 0.004f) return;
  if (a > 1) a = 1;
  uint16_t col = C(c);
  uint16_t* buf = (uint16_t*)s->getBuffer();
  float cx = R(x) + 0.5f, cy = R(y) + 0.5f, rr = max(1.0f, r);
  int xa = max(0, (int)floorf(cx - rr)), xb = min(SCR_W - 1, (int)ceilf(cx + rr));
  int ya = max(0, (int)floorf(cy - rr)), yb = min(SCR_H - 1, (int)ceilf(cy + rr));
  for (int py = ya; py <= yb; py++)
    for (int px = xa; px <= xb; px++) {
      float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
      if (dx * dx + dy * dy > rr * rr) continue;
      uint16_t* d = buf + py * SCR_W + px;
      *d = sw(blend565(sw(*d), col, a));
    }
}

void Gfx::pushBG(const uint16_t* img, int iw, float x, float a) {
  n++;
  if (a <= 0.004f) return;
  uint16_t* buf = (uint16_t*)s->getBuffer();
  int ox = R(x);
  int xa = max(0, ox), xb = min(SCR_W, ox + iw);
  for (int y = 0; y < SCR_H; y++) {
    const uint16_t* src = img + y * iw + (xa - ox);
    uint16_t* d = buf + y * SCR_W + xa;
    if (a >= 0.999f && dim >= 0.999f) {
      for (int px = xa; px < xb; px++) *d++ = sw(*src++);
    } else {
      for (int px = xa; px < xb; px++, d++) {
        uint16_t v = scale565(*src++, dim);
        *d = a >= 0.999f ? sw(v) : sw(blend565(sw(*d), v, a));
      }
    }
  }
}

void Gfx::pushFrame(const uint16_t* img, int fs, float x, float y, bool flip) {
  n++;
  uint16_t* buf = (uint16_t*)s->getBuffer();
  int ox = R(x), oy = R(y);
  for (int j = 0; j < fs; j++) {
    int py = oy + j;
    if (py < 0 || py >= SCR_H) continue;
    const uint16_t* row = img + j * fs;
    for (int i = 0; i < fs; i++) {
      int px = ox + i;
      if (px < 0 || px >= SCR_W) continue;
      uint16_t v = row[flip ? fs - 1 - i : i];
      if (!v) continue;
      buf[py * SCR_W + px] = sw(scale565(v, dim));
    }
  }
}

void Gfx::veil(const uint16_t* img, float cx, float cy, float rx, float ry, float a) {
  n++;
  uint16_t* buf = (uint16_t*)s->getBuffer();
  int xa = max(0, (int)(cx - rx)), xb = min(SCR_W - 1, (int)(cx + rx) + 1);
  int ya = max(0, (int)(cy - ry)), yb = min(SCR_H - 1, (int)(cy + ry) + 1);
  for (int py = ya; py <= yb; py++)
    for (int px = xa; px <= xb; px++) {
      float dx = (px + 0.5f - cx) / rx, dy = (py + 0.5f - cy) / ry;
      if (dx * dx + dy * dy > 1) continue;
      uint16_t* d = buf + py * SCR_W + px;
      *d = sw(blend565(sw(*d), scale565(img[py * SCR_W + px], dim), a));
    }
}

// Same integer maths as moonGrade() in the emulator, on 8-bit values unpacked from RGB565.
void Gfx::moonGrade(float k) {
  n++;
  uint16_t* buf = (uint16_t*)s->getBuffer();
  int ik = (int)(k * 256 + .5f), nk = 256 - ik;
  uint16_t lastIn = 0, lastOut = sw(0);  // flat runs are common, so remember the last pixel
  bool have = false;
  for (int i = 0; i < SCR_W * SCR_H; i++) {
    uint16_t v = buf[i];
    if (have && v == lastIn) { buf[i] = lastOut; continue; }
    uint16_t c = sw(v);
    int r = (c >> 8) & 248, gg = (c >> 3) & 252, b = (c << 3) & 248;
    int L = (77 * r + 150 * gg + 29 * b) >> 8, br = 66 + ((128 * L) >> 8);
    int dr = L + (((r - L) * 77) >> 8), dg = L + (((gg - L) * 77) >> 8), db = L + (((b - L) * 77) >> 8);
    int mr = (dr * 141 * br) >> 16, mg = (dg * 184 * br) >> 16, mb = min(255, (db * br) >> 8);
    uint16_t o = sw(rgb((mr * ik + r * nk) >> 8, (mg * ik + gg * nk) >> 8, (mb * ik + b * nk) >> 8));
    buf[i] = o; lastIn = v; lastOut = o; have = true;
  }
}
