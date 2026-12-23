// The touch toolbar. See ui.h. Kept in step with the emulator's toolbar code.
#include "ui.h"
#include "config.h"
#include "gfx.h"
#include "world.h"

static const int BAR_H = 50;                 // bar height in pixels
static const int TAB_W = 34, TAB_H = 24;     // the corner tab
static const int HND_W = 34, HND_H = 14;     // the collapse handle on top of the bar, at the right
static const int NBTN = 5;
static const char* LABELS[NBTN] = {"Feed", "Play", "Treat", "Lights", "Next pet"};
static float openK = UI_BAR_ALWAYS ? 1 : 0;  // 0 hidden .. 1 fully up (it slides)
static bool want = UI_BAR_ALWAYS;
static float idle = 0;                       // seconds since the last tap on the bar

bool uiOpen() { return want; }
int uiLift() { return (int)(36 * openK + .5f); }

void uiStep(float dt) {
  if (want && !UI_BAR_ALWAYS) { idle += dt; if (idle > UI_HIDE_S) want = false; }
  float goal = want ? 1 : 0;
  openK += (goal - openK) * min(1.f, dt * 12);
  if (fabsf(goal - openK) < .01f) openK = goal;
}

static float barTop() { return SCR_H - BAR_H * openK; }

static void press(int i) {
  idle = 0;
  switch (i) {
    case 0: actFeed(); break;
    case 1: actPlay(); break;
    case 2: actCombo(); break;
    case 3: actLights(); break;
    case 4: nextPet(); break;
  }
}

bool uiTap(float x, float y) {
  if (want && openK > .5f && x >= SCR_W - HND_W - 8 && y >= barTop() - HND_H - 4 && y < barTop()) { want = false; return true; }  // collapse
  if (want && openK > .5f && y >= barTop()) {
    int i = (int)(x / (SCR_W / (float)NBTN));
    press(max(0, min(NBTN - 1, i)));
    return true;
  }
  if (!want && x >= SCR_W - TAB_W - 6 && y >= SCR_H - TAB_H - 6) { want = true; idle = 0; return true; }
  return false;
}

// ---------- icons, 22 px tall, centred on (x, y) ----------
static void iconFeed(float x, float y, uint16_t c) {
  g.fillCircle(x - 6, y + 3, 3, c); g.fillCircle(x + 6, y + 3, 3, c); g.fillCircle(x, y - 5, 3, c);
}
static void iconPlay(float x, float y, uint16_t c, uint16_t bg) {
  g.fillCircle(x, y, 8, c); g.fillArc(x, y, 5, 6, 200, 340, bg); g.fillArc(x, y, 5, 6, 20, 160, bg);
}
static void iconTreat(float x, float y, uint16_t c, uint16_t bg) {
  g.fillRect(x - 8, y - 3, 16, 11, c); g.fillRect(x - 9, y - 6, 18, 4, c);
  g.fillRect(x - 1, y - 6, 2, 14, bg);
  g.fillCircle(x - 3, y - 9, 2.5f, c); g.fillCircle(x + 3, y - 9, 2.5f, c);
}
static void iconLights(float x, float y, uint16_t c, uint16_t bg) {
  if (lights) {  // a sun: tap to turn the lights off
    g.fillCircle(x, y, 5, c);
    for (int k = 0; k < 8; k++) { float a = k * 0.785398f; g.drawLine(x + cosf(a) * 7, y + sinf(a) * 7, x + cosf(a) * 10, y + sinf(a) * 10, c); }
  } else {       // a moon
    g.fillCircle(x, y, 8, c); g.fillCircle(x + 4, y - 3, 7, bg);
  }
}
static void iconNext(float x, float y, uint16_t c) {  // a paw
  g.fillEllipse(x, y + 4, 6, 5, c);
  g.fillCircle(x - 7, y - 2, 2.5f, c); g.fillCircle(x - 2.5f, y - 6, 2.5f, c);
  g.fillCircle(x + 2.5f, y - 6, 2.5f, c); g.fillCircle(x + 7, y - 2, 2.5f, c);
}

void uiDraw() {
  float d = g.dim; g.dim = max(d, .75f);  // readable with the lights off
  uint16_t bg = rgb(14, 22, 38), edge = rgb(60, 84, 120), ink = rgb(225, 235, 255);
  if (openK < .99f) {  // the corner tab: three short lines
    float k = 1 - openK;
    float x = SCR_W - TAB_W - 4, y = SCR_H - TAB_H - 4 + (TAB_H + 6) * openK;
    g.fillRectA(x, y, TAB_W, TAB_H, bg, .7f * k);
    uint16_t lc = rgbf({190, 205, 235}, k);
    for (int i = 0; i < 3; i++) g.fillRect(x + 9, y + 6 + i * 5, TAB_W - 18, 2, lc);
  }
  if (openK > .01f) {
    float y0 = barTop(), bw = SCR_W / (float)NBTN;
    {  // the collapse handle: a small tab with a down arrow
      float hx = SCR_W - HND_W - 4, hy = y0 - HND_H;
      g.fillRectA(hx, hy, HND_W, HND_H, bg, .88f);
      g.fillRect(hx, hy, HND_W, 1, edge); g.fillRect(hx, hy, 1, HND_H, edge); g.fillRect(hx + HND_W - 1, hy, 1, HND_H, edge);
      float ax = hx + HND_W / 2, ay = hy + 4;
      g.fillTriangle(ax - 6, ay, ax + 6, ay, ax, ay + 6, rgb(190, 205, 235));
    }
    g.fillRectA(0, y0, SCR_W, BAR_H, bg, .88f);
    g.fillRect(0, y0, SCR_W, 1, edge);
    static const Col tint[NBTN] = {{255, 170, 90}, {120, 225, 255}, {255, 150, 200}, {200, 190, 255}, {170, 230, 150}};
    LGFX_Sprite* s = g.s; s->setFont(&fonts::Font2); s->setTextSize(1); s->setTextDatum(lgfx::top_center);
    s->setTextColor(g.C(ink));
    for (int i = 0; i < NBTN; i++) {
      float cx = bw * i + bw / 2, iy = y0 + 15;
      if (i) g.fillRect(bw * i, y0 + 8, 1, BAR_H - 16, edge);
      uint16_t c = rgbf(tint[i], 1), b = bg;
      if (i == 0) iconFeed(cx, iy, c);
      else if (i == 1) iconPlay(cx, iy, c, b);
      else if (i == 2) iconTreat(cx, iy, c, b);
      else if (i == 3) iconLights(cx, iy, c, b);
      else iconNext(cx, iy, c);
      s->drawString(LABELS[i], (int)cx, (int)(y0 + 30));
    }
  }
  g.dim = d;
}
