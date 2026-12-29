// Drawing for the scenes and the three pets. Ported from the drawing half of
// emulator/index.html, call for call, through the Gfx wrapper in gfx.h.
#include "world.h"
#include "net.h"
#include "config.h"
#include "gfx.h"
#include "assets.h"
#include "wolf_sheet.h"
#include "ui.h"
#include "light.h"

extern bool octoBedded();
extern bool wolfBedded();
extern bool dragonBedded();
extern float rockTop(float x);
extern float groundY(float x);

struct Pt { float x, y; };
static const float W = SCR_W, H = SCR_H;

// Catmull-Rom closed outline through the control points, n points per segment
static Poly spl(const Pt* c, int m, int n = 3) {
  Poly out;
  for (int i = 0; i < m; i++) {
    Pt p0 = c[(i - 1 + m) % m], p1 = c[i], p2 = c[(i + 1) % m], p3 = c[(i + 2) % m];
    for (int k = 0; k < n; k++) {
      float u = (float)k / n, u2 = u * u, u3 = u2 * u;
      auto f = [&](float a0, float a1, float a2, float a3) {
        return .5f * (2 * a1 + (-a0 + a2) * u + (2 * a0 - 5 * a1 + 4 * a2 - a3) * u2 + (-a0 + 3 * a1 - 3 * a2 + a3) * u3);
      };
      out.add(f(p0.x, p1.x, p2.x, p3.x), f(p0.y, p1.y, p2.y, p3.y));
    }
  }
  return out;
}
// a tapered limb as one polygon
static Poly stroke(const Pt* p, const float* ws, int n) {
  Poly out;
  auto dir = [&](int i, float& dx, float& dy) {
    Pt a = p[max(0, i - 1)], b = p[min(n - 1, i + 1)];
    dx = b.x - a.x; dy = b.y - a.y; float l = hypotf(dx, dy); if (l == 0) l = 1; dx /= l; dy /= l;
  };
  float ax, ay, bx, by; dir(0, ax, ay); dir(n - 1, bx, by);
  out.add(p[0].x - ax * ws[0] / 2, p[0].y - ay * ws[0] / 2);
  for (int i = 0; i < n; i++) { float dx, dy; dir(i, dx, dy); float w = ws[i] / 2; out.add(p[i].x - dy * w, p[i].y + dx * w); }
  out.add(p[n - 1].x + bx * ws[n - 1] / 2, p[n - 1].y + by * ws[n - 1] / 2);
  for (int i = n - 1; i >= 0; i--) { float dx, dy; dir(i, dx, dy); float w = ws[i] / 2; out.add(p[i].x + dy * w, p[i].y - dx * w); }
  return out;
}
static Poly poly(std::initializer_list<Pt> pts) { Poly p; for (auto& q : pts) p.add(q.x, q.y); return p; }
// outline a group of parts with one shared 1 px edge, then fill them
static void group(const Poly* parts, const uint16_t* cols, int n, uint16_t oc) {
  static const int OFF[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (int i = 0; i < n; i++)
    for (auto& o : OFF) { Poly q = parts[i]; for (int k = 0; k < q.n; k++) { q.x[k] += o[0]; q.y[k] += o[1]; } g.fillPolygon(q, oc); }
  for (int i = 0; i < n; i++) g.fillPolygon(parts[i], cols[i]);
}
static void heart(float x, float y, uint16_t c) { g.fillCircle(x - 2, y, 2, c); g.fillCircle(x + 2, y, 2, c); g.fillTriangle(x - 4, y + 1, x + 4, y + 1, x, y + 5, c); }
static void pline(const Pt* p, int n, uint16_t c) { for (int i = 1; i < n; i++) g.drawLine(p[i - 1].x, p[i - 1].y, p[i].x, p[i].y, c); }

// ---------- ambient particles ----------
struct Mote { float x, y, v, b; };
static Mote motes[22];
struct Firefly { float x, y, ph, sp, vx, vy; };
static Firefly flies[16];
struct Blade { float x, h; int c; bool hasFl; Col fl; };
static Blade fgGrass[26];
static float STARS[44][4], RIPS[14][3];
static bool ambientReady = false;
static void ambientInit() {
  for (auto& p : motes) p = {rnd(0, W), rnd(0, H), rnd(.05f, .2f), rnd(.25f, .6f)};
  for (auto& p : flies) p = {rnd(0, W), rnd(120, 226), rnd(0, TAU), rnd(.4f, 1.1f), rnd(-.3f, .3f), rnd(-.2f, .2f)};
  for (int i = 0; i < 26; i++) {
    bool fl = rnd(0, 1) < .18f;
    fgGrass[i] = {i * 15 + rnd(-5, 5), rnd(5, 11), i % 3, fl, rnd(0, 1) < .5f ? Col{250, 248, 236} : Col{250, 214, 90}};
  }
  for (auto& s : STARS) { s[0] = rnd(0, W); s[1] = rnd(0, 130); s[2] = rnd(.3f, 1); s[3] = rnd(0, TAU); }
  for (auto& r : RIPS) { r[0] = rnd(0, W); r[1] = rnd(GY + 5, 236); r[2] = rnd(8, 20); }
  ambientReady = true;
}
static void stepMotes(float f) { for (auto& p : motes) { p.y -= p.v * f; if (p.y < 0) { p.y = H; p.x = rnd(0, W); } } }

// ---------- reef ----------
struct Kelp { float x, h, ph, d; };
static const Kelp KELP[5] = {{104, 118, 0, .8f}, {128, 168, 1.4f, 1}, {150, 92, 2.6f, .7f}, {176, 182, 3.7f, 1}, {198, 128, 5.1f, .85f}};
static void drawKelp(bool hol) {
  for (auto& k : KELP) {
    int n = (int)roundf(k.h / 6); Pt pts[40]; float ws[40]; const int base = 222;
    for (int j = 0; j <= n; j++) {
      float u = (float)j / n;
      pts[j] = {k.x + 14 * powf(u, 1.5f) * sinf(t * .55f + k.ph - j * .16f) + 4 * u * sinf(t * .9f + k.ph * 2), (float)(base - j * 6)};
      ws[j] = 2.6f - 1.6f * u;
    }
    float sh = hol ? 1.25f : k.d;
    uint16_t st = rgbf({96, 84, 34}, sh), bl[2] = {rgbf({128, 118, 40}, sh), rgbf({150, 136, 52}, sh)}, fl = rgbf({190, 170, 84}, sh), rib = rgbf({166, 153, 66}, sh);
    g.fillPolygon(stroke(pts, ws, n + 1), st);
    for (int j = 2; j < n; j++) {
      float x = pts[j].x, y = pts[j].y, x2 = pts[j + 1].x, y2 = pts[j + 1].y, side = j % 2 ? 1 : -1;
      float wv = sinf(t * 1.1f + j * .7f + k.ph) * .25f, ang = atan2f(y2 - y, x2 - x) + side * (.42f + wv);
      float L = 13 + 6 * sinf(j * 1.7f + k.ph), wd = 2.6f + .8f * sinf(j * 2.3f), cx = cosf(ang), cy = sinf(ang), bx = x + side, by = y;
      g.fillPolygon(poly({{bx, by}, {bx + cx * L * .35f - cy * wd * side, by + cy * L * .35f + cx * wd * side},
                          {bx + cx * L * .75f - cy * wd * .8f * side, by + cy * L * .75f + cx * wd * .8f * side}, {bx + cx * L, by + cy * L},
                          {bx + cx * L * .5f + cy * .8f * side, by + cy * L * .5f - cx * .8f * side}}), bl[j % 2]);
      g.drawLine(bx, by, bx + cx * L * .8f - cy * .9f * side, by + cy * L * .8f + cx * .9f * side, rib);
      if (j % 3 == 0) g.fillCircle(bx, by, 1.3f, fl);
    }
  }
}
static float reefK = 0, reefLast = 0;  // how far the reef has turned to night
static void drawBubble(const Bubble& b) { g.fillCircleA(b.x, b.y, b.r, rgb(170, 225, 255), .2f); g.drawCircle(b.x, b.y, b.r, rgb(150, 212, 250)); g.drawPixel(b.x - b.r * .4f, b.y - b.r * .4f, rgb(240, 252, 255)); }
static void drawReef() {
  g.pushBG(holo ? art.reefHolo : art.reefScr, 320, 0);
  drawKelp(holo);
  if (!holo) {
    sandLight(1 - reefK);
    float hi = clampf((226 - O.y) / 190, 0, 1); groundShadow(O.x, 24 + 10 * hi, 7, .75f * (1 - hi * .75f) * (1 - reefK * .4f), [](float) { return 227.f; }, {30, 44, 58});
  }
  if (!holo) for (auto& p : motes) g.fillCircleA(p.x, p.y, 1, rgb(190, 230, 255), p.b * .7f);
}

// ---------- moonlight (drawMoon / moonGrade in the emulator) ----------
// At lights out the reef is lit by the moon, not a dimmed sun: Gfx::moonGrade drains the colours to silver-blue,
// so the baked light shafts read as moonbeams. The moon wobbles through the surface above them, glints flicker
// on the ripples, and a few plankton pulse blue-green in the water.
#define MOON_X 88
#define MOON_Y 3
#define MOON_R 12
struct Plank { float x, y, ph, sp, vx; };
struct Glint { float x, y, ph, sp; };
static Plank PLANK[14];
static Glint GLINT[22];
static bool moonReady = false;
static bool moonOn() { return !wolfLike() && !holo; }
static void reefNightStep() {
  if (!moonReady) {
    for (auto& p : PLANK) p = {rnd(0, W), rnd(40, 200), rnd(0, TAU), rnd(.4f, 1.1f), rnd(-.12f, .12f)};
    for (auto& p : GLINT) p = {MOON_X + rnd(-1, 1) * rnd(.15f, 1) * 170, rnd(1, 24), rnd(0, TAU), rnd(1.5f, 3.5f)};
    moonReady = true;
  }
  float dt = min(.1f, max(0.f, t - reefLast)), goal = lights ? 0 : 1; reefLast = t;
  reefK += (goal - reefK) * min(1.f, dt * 1.5f); if (fabsf(goal - reefK) < .003f) reefK = goal;
}
static void drawMoon(float k) {
  for (int i = 0; i < 9; i++) g.fillCircleA(MOON_X, MOON_Y + g.lift, MOON_R * (4.4f - i * .38f), rgb(165, 192, 242), .026f * k);
  for (int y = -MOON_R; y <= MOON_R; y++) {
    int py = MOON_Y + y + g.lift; if (py < 0) continue;
    float hw = sqrtf(MOON_R * MOON_R - y * y), sw = sinf(t * 2.1f + py * .7f) * .9f + .6f * sinf(t * 1.3f - py * .3f);
    g.fillRectA(MOON_X - hw + sw - 1, py, hw * 2 + 2, 1, rgb(200, 218, 250), .35f * k);
    g.fillRectA(MOON_X - hw + sw, py, hw * 2, 1, rgb(236, 242, 255), min(1.f, .35f + hw / MOON_R) * .85f * k);
  }
  for (auto& p : GLINT) {
    float v = powf(max(0.f, sinf(t * p.sp + p.ph)), 4);
    if (v > .05f) g.fillRectA(p.x + sinf(t * .4f + p.ph) * 4, p.y + g.lift, 3 + (p.y < 10 ? 1 : 0), 1, rgb(225, 236, 255), min(1.f, v * 1.3f) * k);
  }
  for (auto& p : PLANK) {
    p.x = fmodf(p.x + p.vx + W, W);
    float y = p.y + sinf(t * .3f + p.ph) * 6, v = powf(max(0.f, sinf(t * p.sp + p.ph)), 3);
    if (v > .05f) { g.fillCircleA(p.x, y, 3, rgb(70, 230, 210), .22f * v * k); g.fillRectA(p.x - .5f, y - .5f, 2, 2, rgb(190, 255, 240), v * k); }
  }
}

// ---------- octopus arms (tip-led FABRIK chains) ----------
#define NJ 16
#define SL 3.0f
struct Arm { float ph; Pt p[NJ + 1]; bool init = false; Pt tip; bool hasTip = false; float dart = 0, dx = 0, dy = 0; bool wyOn = false; float wy = 0, wyT = 0; };
static Arm ARMS[8];
void armTip(int i, float& x, float& y) { x = ARMS[i].tip.x; y = ARMS[i].tip.y; }
static bool armsReady = false;
// on the glass each arm runs out to the wall and then lies flat along it, half spreading up and half down.
// The tips grip the glass and stay put while the body moves; an arm that falls behind lets go, lifts and
// plants itself again a little ahead, the two halves taking turns, so the arms walk him along
static void hugWall(Arm& A, int i, float bx, float by, float ph, float dt) {
  float u = O.wallS < 0 ? i / 7.f : (7 - i) / 7.f, v = (u - .5f) * 2, dv = v < 0 ? -1 : 1, inw = O.wallS < 0 ? 1 : -1;
  float cx = (O.wallS < 0 ? 3 : 317) + inw * ((1 - fabsf(v)) * 4 + (i % 2) * 3), cy = by + v * 28, h = max(hypotf(cx - bx, cy - by), 1.f);
  float run = max(1.f, NJ * SL - h), yd = cy + dv * run;
  if (!A.wyOn || O.wallK < .05f) { A.wy = A.wyT = yd; A.wyOn = true; }
  float mvd = sinf(t * .35f + O.wallPh) < 0 ? -1 : 1;
  if (fabsf(A.wyT - yd) > 8 && ((int)floorf(t * 2.5f)) % 2 == i % 2) A.wyT = yd + mvd * 5;
  A.wy += (A.wyT - A.wy) * min(1.f, dt * 9);
  float lift = min(1.f, fabsf(A.wyT - A.wy) / 4) * 6, D = fabsf(A.wy - cy), slack = sqrtf(max(0.f, run * run - D * D)) * .5f;
  for (int j = 0; j <= NJ; j++) {
    float s = j * SL, x, y;
    if (s <= h) { float q = s / h; x = bx + (cx - bx) * q; y = by + (cy - by) * q; }
    else { float q = (s - h) / run; x = cx + inw * (slack * sinf(PI * q) + lift * q + .6f * sinf(q * 6 + t * 1.3f + ph)); y = cy + (A.wy - cy) * q; }
    y = clampf(y, 4, GY - 4); A.p[j].x += (x - A.p[j].x) * O.wallK; A.p[j].y += (y - A.p[j].y) * O.wallK;
  }
  A.tip = A.p[NJ];
}
static void solveArm(Arm& A, float bx, float by, float txp, float typ) {
  Pt* P = A.p;
  if (!A.init || hypotf(P[0].x - bx, P[0].y - by) > 40) {
    for (int j = 0; j <= NJ; j++) P[j] = {bx, by + j * SL};
    A.init = true; A.tip = {bx, by + NJ * SL}; A.hasTip = true;
  }
  for (int it = 0; it < 2; it++) {
    P[NJ] = {txp, typ};
    for (int j = NJ - 1; j >= 0; j--) { Pt& a = P[j]; Pt& b = P[j + 1]; float d = hypotf(a.x - b.x, a.y - b.y); if (d == 0) d = 1; a.x = b.x + (a.x - b.x) / d * SL; a.y = b.y + (a.y - b.y) / d * SL; }
    P[0] = {bx, by};
    for (int j = 1; j <= NJ; j++) { Pt& a = P[j]; Pt& b = P[j - 1]; float d = hypotf(a.x - b.x, a.y - b.y); if (d == 0) d = 1; a.x = b.x + (a.x - b.x) / d * SL; a.y = b.y + (a.y - b.y) / d * SL; }
  }
}
void armsUpdate(float dt) {
  if (!armsReady) { for (int i = 0; i < 8; i++) { ARMS[i] = Arm(); ARMS[i].ph = i * 2.39f + rnd(0, 1); } armsReady = true; }
  bool sl = octoBedded(); float len = NJ * SL, sw = sl ? 0 : O.sw, flare = .75f + .55f * cosf(O.pulse);
  int fd = -1, ty = -1; float bd = 1e9f;
  for (int i = 0; i < food.n; i++) { float d = hypotf(food[i].x - O.x, food[i].y - O.y); if (d < bd) { bd = d; fd = i; } }
  bd = 1e9f; for (int i = 0; i < toys.n; i++) { float d = hypotf(toys[i].x - O.x, toys[i].y - O.y); if (d < bd) { bd = d; ty = i; } }
  bool grab = O.mode == M_POUNCE && huntI >= 0, wrap = O.crabEat > 0;
  // squeezing into the jar: he narrows as he pushes through the mouth, and stays narrow inside
  { float sq = 0; if (O.mode == M_JAR && jar.on && (jar.ph == JP_SQUEEZE || jar.ph == JP_INSIDE || jar.ph == JP_LEAVE)) sq = clampf((O.y - (jar.y - JAR_H - 30)) / 26, 0, 1); O.qz += (sq - O.qz) * min(1.f, dt * 4); }
  float qx = 1 - .42f * O.qz, qy = 1 - .18f * O.qz;
  for (int i = 0; i < 8; i++) {
    Arm& A = ARMS[i];
    float k = i - 3.5f, cs = k < 0 ? 1 : -1, ph = A.ph, cr = cosf(O.rot), sr = sinf(O.rot), bx = O.x + k * 2.6f * qx * cr - 11 * qy * sr, by = O.y + k * 2.6f * qx * sr + 11 * qy * cr, ang, dist;
    bool inJar = O.mode == M_JAR && jar.on && (jar.ph == JP_INSIDE || (jar.ph == JP_SQUEEZE && hypotf(jar.x - O.x, jar.y - 12 - O.y) < 30));
    if (sl || inJar || O.mode == M_PANIC || (O.mode == M_CAMO && O.camoK > .3f)) { ang = PI / 2 - k * .5f + cs * .6f; dist = len * (.35f + (O.mode == M_CAMO ? 0 : .05f) * sinf(t * .8f + ph)); }
    else {
      ang = PI / 2 - k * .32f + 1.0f * sinf(t * .41f + ph) + .45f * sinf(t * 1.13f + ph * 2.1f) - cs * .35f * max(0.f, sinf(t * .29f + ph * 3));
      dist = len * (.5f + .22f * sinf(t * .67f + ph * 1.7f));
      A.dart -= dt; if (sw < .2f && A.dart < -rnd(1.5f, 4)) { A.dart = .45f; A.dx = rnd(-1, 1) * 12; A.dy = rnd(-1, .6f) * 12; }
    }
    ang += O.rot;  // the arms turn with the body
    float txp = bx + cosf(ang) * dist, typ = by + sinf(ang) * dist;
    if (A.dart > 0 && sw < .2f) { txp += A.dx; typ += A.dy; }
    // exploring a side wall: the arms fan out along the glass, up and down, and creep a little
    if (O.mode == M_WALL && O.wallK > 0) {
      float u = O.wallS < 0 ? i / 7.f : (7 - i) / 7.f, gx = O.wallS < 0 ? 3 : 317, gy = O.y - 34 + u * 68 + 3 * sinf(t * 1.3f + ph);
      float ex = gx - bx, ey = gy - by, ed = hypotf(ex, ey), mx = len * .97f; if (ed > mx) { ex *= mx / ed; ey *= mx / ed; }
      txp += (bx + ex - txp) * O.wallK; typ += (by + ey - typ) * O.wallK;
    }
    // the jar: he sits on top with his outer arms wrapped over the rim and down the sides, while the inner arms
    // feel out the lid, then turn it hand over hand; one arm reaches in for the shrimp
    bool fast = false;
    if (O.mode == M_JAR && jar.on) {
      float jt = jar.y - JAR_H;
      if (jar.ph == JP_TWIST) {
        float sd = i < 4 ? -1 : 1, lt = jt - 5 - jar.lidUp, lw = JAR_W - 6; fast = true;
        if (i < 2 || i > 5) { txp = jar.x + sd * (JAR_W / 2.f + 1.5f + 1.2f * sinf(t * 1.5f + ph)); typ = jt + (i == 0 || i == 7 ? 28 : 14) + 2 * sinf(t * 1.1f + ph); }
        else if (jar.prog <= .45f) { txp = jar.x + (i - 3.5f) * 5 + 4 * sinf(t * 2.3f + ph); typ = lt + 2 - 5 * max(0.f, sinf(t * 4 + ph * 2)); }
        else {  // grip the lid's face and drag it round with the ridges, let go, reach back
          float c = fmodf(fmodf(jar.lidA / 3.57f + (i - 2) * .25f, 1) + 1, 1);
          if (c < .7f) { txp = jar.x - lw / 2 + 2 + c / .7f * (lw - 4); typ = lt + 3; }
          else { float u = (c - .7f) / .3f; txp = jar.x + lw / 2 - 2 - u * (lw - 4); typ = lt - 3 - 4 * sinf(PI * u); }
        }
      } else if (jar.ph == JP_REACH && i == 3) {
        if (jar.held) { txp = O.x + 2; typ = O.y + 10; } else { float x, y, d; shrimpPos(x, y, d); txp = x; typ = y; }
      }
      if (inJar) { txp = jar.x + (i - 3.5f) * 3 + 1.5f * sinf(t + ph); typ = jar.y - 3 - (i % 3) * 5; }
    }
    // the two front arms reach for food or toys within range, only while still
    if ((i == 3 || i == 4) && !sl && sw < .5f) {
      float gx, gy; bool has = false;
      if (fd >= 0) { gx = food[fd].x; gy = food[fd].y; has = true; } else if (ty >= 0) { gx = toys[ty].x; gy = toys[ty].y; has = true; }
      if (has && hypotf(gx - bx, gy - by) < len * .95f) { txp = gx; typ = gy; }
    }
    // swimming: all arms move as one, fanned behind the body
    if (sw > 0) { float ta = O.hd + k * .21f * flare, dd = len * (.84f - .1f * cosf(O.pulse)), sx2 = bx + cosf(ta) * dd, sy2 = by + sinf(ta) * dd; txp += (sx2 - txp) * sw; typ += (sy2 - typ) * sw; }
    if (grab) { txp = crabs[huntI].x + k * 2.5f; typ = crabs[huntI].y - 2; }
    if (wrap) { txp = O.x + k * 1.6f; typ = O.y + 24; }
    if (!A.hasTip) { A.tip = {txp, typ}; A.hasTip = true; }
    float kk = min(1.f, dt * (grab || fast ? 14 : A.dart > 0 && sw < .2f ? 9 : sl ? 1.5f : 3.5f + sw * 7));
    A.tip.x += (txp - A.tip.x) * kk; A.tip.y += (typ - A.tip.y) * kk;
    solveArm(A, bx, by, A.tip.x, A.tip.y);
    if (O.mode == M_WALL && O.wallK > 0) hugWall(A, i, bx, by, ph, dt); else A.wyOn = false;
    if (inJar) {  // all his arms packed inside the glass
      float l = jar.x - JAR_W / 2.f + 2, r = jar.x + JAR_W / 2.f - 2;
      for (int j = 0; j <= NJ; j++) { A.p[j].x = clampf(A.p[j].x, l, r); A.p[j].y = min(A.p[j].y, jar.y - 2); }
    }
  }
}
// colour as it was d seconds ago, so a change travels from the mantle down each arm
static Col colAt(float d) {
  if (!hist.n) return O.col;
  for (int n = hist.n - 1; n >= 0; n--) if (t - hist.t[n] >= d) {
    if (n + 1 < hist.n) {  // blend between samples so the wave front moves smoothly
      float span = hist.t[n + 1] - hist.t[n], k = span > 0 ? (t - d - hist.t[n]) / span : 0;
      return mix(hist.c[n], hist.c[n + 1], clampf(k, 0, 1));
    }
    return hist.c[n];
  }
  return hist.c[0];
}
// The colour wave: mantle tip at 0 s, mantle base and head at RIPPLE_HEAD s, then the web
// and down the arms, reaching the arm tips at RIPPLE_TIP s.
#define RIPPLE_HEAD .45f
#define RIPPLE_TIP 1.5f
static float mantleDelay(float u) { return clampf((33 - u) / 34, 0, 1) * RIPPLE_HEAD; }
// The part of a polygon (in mantle coordinates) with ua <= x <= ub (Sutherland-Hodgman, two edges).
static Poly clipU(const Poly& p, float ua, float ub) {
  Poly a, b;
  for (int i = 0; i < p.n; i++) {
    int j = (i + 1) % p.n; float x0 = p.x[i], y0 = p.y[i], x1 = p.x[j], y1 = p.y[j];
    bool in0 = x0 >= ua, in1 = x1 >= ua;
    if (in0) a.add(x0, y0);
    if (in0 != in1) { float k = (ua - x0) / (x1 - x0); a.add(ua, y0 + (y1 - y0) * k); }
  }
  for (int i = 0; i < a.n; i++) {
    int j = (i + 1) % a.n; float x0 = a.x[i], y0 = a.y[i], x1 = a.x[j], y1 = a.y[j];
    bool in0 = x0 <= ub, in1 = x1 <= ub;
    if (in0) b.add(x0, y0);
    if (in0 != in1) { float k = (ub - x0) / (x1 - x0); b.add(ub, y0 + (y1 - y0) * k); }
  }
  return b;
}
static void arm(int i, bool back, uint16_t suck, bool hasSuck) {
  Arm& A = ARMS[i]; Pt* P = A.p; float cs = i < 4 ? 1 : -1; if (!A.init) return;
  auto cj = [&](int j) { Col a = colAt(RIPPLE_HEAD + .15f + (float)j / NJ * (RIPPLE_TIP - RIPPLE_HEAD - .15f)); if (back) a = mix(a, {30, 10, 10}, .3f); return mix(a, mix(a, {214, 150, 120}, .35f), (float)j / NJ); };
  // Smooth taper: one quad per segment with float widths and shared joint normals. (Circles
  // were rounded to whole-pixel radii, so the arm looked even until it suddenly thinned.)
  auto rad = [](int j) { return .55f + 3.75f * powf(1 - (float)j / NJ, 1.15f); };
  float nx[NJ + 1], ny[NJ + 1];
  for (int j = 0; j <= NJ; j++) {
    Pt a = P[max(0, j - 1)], b = P[min(NJ, j + 1)]; float dx = b.x - a.x, dy = b.y - a.y, l = hypotf(dx, dy);
    if (l == 0) l = 1; nx[j] = -dy / l; ny[j] = dx / l;
  }
  g.fillCircle(P[0].x, P[0].y, rad(0), rgbf(cj(0)));
  for (int j = 1; j <= NJ; j++) {
    float r0 = rad(j - 1), r1 = rad(j); Poly q;
    q.add(P[j - 1].x + nx[j - 1] * r0, P[j - 1].y + ny[j - 1] * r0); q.add(P[j].x + nx[j] * r1, P[j].y + ny[j] * r1);
    q.add(P[j].x - nx[j] * r1, P[j].y - ny[j] * r1); q.add(P[j - 1].x - nx[j - 1] * r0, P[j - 1].y - ny[j - 1] * r0);
    g.fillPolygon(q, rgbf(cj(j)));
  }
  if (hasSuck) for (int j = 2; j < 12; j += 2) {
    Pt a = P[j], b = P[j - 1]; float dx = (a.x - b.x) / SL, dy = (a.y - b.y) / SL, r = rad(j), ox = -dy * cs * r * .75f, oy = dx * cs * r * .75f;
    if (j < 8) g.fillCircle(a.x + ox, a.y + oy, 1, suck); else g.drawPixel(a.x + ox, a.y + oy, suck);
    if (j < 10) g.drawPixel(a.x + ox * .2f + dx * 1.5f, a.y + oy * .2f + dy * 1.5f, suck);
  }
}

static const Pt CARA[10] = {{-12, 0}, {-11, -4}, {-7, -7}, {0, -8}, {7, -7}, {11, -4}, {12, 0}, {9, 3}, {0, 4.5f}, {-9, 3}};
static void drawCrab(Crab& c) {
  float x = c.x, y = c.y;
  bool threat = (O.mode == M_STALK || O.mode == M_POUNCE) && fabsf(c.x - O.x) < 75;
  c.def += ((threat ? 1 : 0) - c.def) * .15f; float df = c.def;
  Col B{150, 66, 38};
  uint16_t base = rgbf(B), shade = rgbf(B, .62f), deep = rgbf(B, .4f), lite = rgbf(mix(B, {240, 200, 160}, .4f)), legC = rgbf(B, .78f), tip = rgb(28, 18, 14);
  for (int k = 3; k >= 0; k--) for (int s = -1; s <= 1; s += 2) {
    float ph = c.ph + k * PI / 2 + (s > 0 ? PI : 0), lift = max(0.f, sinf(ph)) * 3, sw = cosf(ph) * 2;
    Pt p[3] = {{x + s * (7 + k * 1.3f), y + 1 + k * .9f}, {x + s * (14 + k * 2.4f) + sw * .5f, y - 3 + k * 1.4f - lift}, {x + s * (17 + k * 3) + sw, y + 8}};
    float ws[3] = {3, 2.4f, 1.2f};
    g.fillPolygon(stroke(p, ws, 3), k % 2 ? shade : legC);
  }
  for (int s = -1; s <= 1; s += 2) {
    bool big = s > 0; float sz = big ? 1 : .68f, raise = df * 7, open = .25f + df * .55f + max(0.f, sinf(t * 3 + s)) * .1f * (1 - df);
    Pt p[3] = {{x + s * 9, y - 2}, {x + s * (13 + df * 2), y - 6 - raise}, {x + s * (16 + df * 3), y - 9 - raise * 1.3f}};
    float ws[3] = {3.2f * sz + 1, 3 * sz + .6f, 3 * sz};
    g.fillPolygon(stroke(p, ws, 3), legC);
    Pt cl = p[2];
    g.fillEllipse(cl.x, cl.y, 4.6f * sz + .6f, 3.2f * sz + .4f, base); g.fillEllipse(cl.x - s * 1, cl.y - 1, 2.4f * sz, 1.2f * sz, lite);
    float fx = cl.x + s * 4 * sz, fy = cl.y;
    g.fillTriangle(fx - s * 1, fy - 1.5f * sz, fx - s * 1, fy + 1.5f * sz, fx + s * 6 * sz, fy + open * 5 * sz, base);
    g.fillTriangle(fx - s * 1, fy - 2 * sz, fx - s * 1, fy, fx + s * 6 * sz, fy - 1 - open * 7 * sz, base);
    g.fillCircle(fx + s * 5.5f * sz, fy + open * 5 * sz, 1, tip); g.fillCircle(fx + s * 5.5f * sz, fy - 1 - open * 7 * sz, 1, tip);
  }
  Poly a = spl(CARA, 10); for (int i = 0; i < a.n; i++) { a.x[i] += x; a.y[i] += y; } g.fillPolygon(a, shade);
  Pt in[10]; for (int i = 0; i < 10; i++) in[i] = {CARA[i].x * .9f, CARA[i].y * .85f - .8f};
  Poly b = spl(in, 10); for (int i = 0; i < b.n; i++) { b.x[i] += x; b.y[i] += y; } g.fillPolygon(b, base);
  for (int s = -1; s <= 1; s += 2) for (int n = 0; n < 3; n++) { float aa = s * (8.5f + n * 1.2f), bb = -6 + n * 2; g.fillTriangle(x + aa, y + bb, x + aa + s * 2.5f, y + bb - .5f, x + aa, y + bb + 1.6f, base); }
  g.fillEllipse(x - 3, y - 4, 5, 1.6f, lite); g.drawLine(x - 5, y - 1, x + 5, y - 1, shade);
  static const float DOTS[6][2] = {{-6, -3}, {5, -4}, {2, 1}, {-3, 1.5f}, {8, -1}, {-8, -.5f}};
  for (auto& d : DOTS) g.drawPixel(x + d[0], y + d[1], deep);
  for (int s = -1; s <= 1; s += 2) { float ey = y - 10 - df * 2; g.drawLine(x + s * 2.5f, y - 7, x + s * 3.5f, ey, legC); g.fillCircle(x + s * 3.5f, ey, 1.6f, tip); g.drawPixel(x + s * 3.5f - .5f, ey - 1, rgb(230, 230, 220)); }
}

// ---------- octopus ----------
struct Blot { float u, v, r; bool l; };
static Blot MOT[22]; static Pt PAP[12];
static const Pt MANTLE[11] = {{-1, -9}, {7, -11.5f}, {16, -12.5f}, {25, -10.5f}, {31, -5}, {33, 1}, {30, 7}, {22, 11.5f}, {12, 12}, {4, 10.5f}, {-1, 8}};
static void octoTablesInit() {
  for (int n = 0; n < 22; n++) MOT[n] = {(float)(4 + ((n * 37) % 28)), (float)(((n * 53) % 21) - 10) * .9f, 1.2f + ((n * 29) % 10) / 5.f, n % 3 == 0};
  for (int n = 0; n < 12; n++) PAP[n] = {(float)(6 + ((n * 41) % 24)), (float)(((n * 67) % 17) - 8) * .9f};
}
static void drawOcto() {
  Col c = O.col; bool sl = octoBedded(); float x = O.x, y = O.y, m = O.mot;
  // offsets from the body centre, turned with the body (O.rot)
  float rc = cosf(O.rot), rs = sinf(O.rot), qx = 1 - .42f * O.qz, qy = 1 - .18f * O.qz;  // qx, qy: squeezed into the jar
  auto RP = [&](float dx, float dy) { return Pt{x + (dx * rc - dy * rs) * qx, y + (dx * rs + dy * rc) * qy}; };
  uint16_t base = rgbf(c), shade = rgbf(c, .66f), deep = rgbf(c, .45f), lite = rgbf(mix(c, {236, 206, 180}, .4f));
  uint16_t suck = rgbf(mix(c, {240, 214, 196}, .45f));
  float hid = O.mode == M_CAMO ? O.camoK : 0;
  float still = -PI / 2 + O.rot + .25f * (1 - hid) * sinf(t * .5f) - O.lean * .3f + (O.mode == M_CAMO && O.spot >= 0 ? O.camoK * 1.15f * (camo[O.spot].x > 160 ? 1 : -1) : 0);
  float df = fmodf((O.hd + PI) - still + PI * 3, TAU); if (df < 0) df += TAU; df -= PI; df = clampf(df, -.7f, .7f);
  O.ma += (df * O.sw - O.ma) * .15f; float ax = still + O.ma;
  float breathe = 1 + .06f * (1 - hid * .85f) * sinf(t * (sl ? 1.2f : 2.6f)), jet = 1 - .18f * max(0.f, sinf(O.pulse)) * O.sw;
  Pt hp = RP(0, -3); float hx = hp.x, hy = hp.y, ca = cosf(ax), sa = sinf(ax);
  auto M = [&](float u, float v) { float uu = u * (1 + (1 - jet) * .5f), vv = v * breathe * jet; return Pt{hx + (ca * uu - sa * vv) * qx, hy + (sa * uu + ca * vv) * qy}; };
  for (int i : {1, 3, 5, 7}) arm(i, true, 0, false);
  Col ch = colAt(RIPPLE_HEAD); uint16_t hb = rgbf(ch), hs = rgbf(ch, .66f), hd = rgbf(ch, .45f), hl = rgbf(mix(ch, {236, 206, 180}, .4f));
  // web between the arm bases
  Pt web[10]; int wn = 0;
  for (int i = 0; i < 8; i++) if (ARMS[i].init) web[wn++] = ARMS[i].p[4];
  web[wn++] = RP(-9, 4); web[wn++] = RP(9, 4);
  if (wn == 10) {
    Pt wc = RP(0, 9); float an[10]; for (int i = 0; i < 10; i++) an[i] = atan2f(web[i].y - wc.y, web[i].x - wc.x);
    for (int i = 1; i < 10; i++) for (int j = i; j > 0 && an[j - 1] > an[j]; j--) { std::swap(an[j - 1], an[j]); std::swap(web[j - 1], web[j]); }
    Poly wp; for (auto& p : web) wp.add(p.x, p.y); g.fillPolygon(wp, rgbf(colAt(RIPPLE_HEAD + .1f), .66f));
  }
  // The mantle is filled in bands along its length, each in the colour of a moment ago,
  // so a colour change starts at the mantle tip (u = 33) and sweeps toward the head.
  Poly mo = spl(MANTLE, 11);
  Pt mi[11]; for (int i = 0; i < 11; i++) mi[i] = {MANTLE[i].x * .94f + 1, MANTLE[i].y * .82f - 1.4f};
  Poly mp = spl(mi, 11);
  const int NB = 7; const float U0 = -2, U1 = 34;
  for (int pass = 0; pass < 2; pass++) for (int b = 0; b < NB; b++) {
    float ua = U0 + (U1 - U0) * b / NB, ub = U0 + (U1 - U0) * (b + 1) / NB + .6f;  // slight overlap, no seams
    Poly band = clipU(pass ? mp : mo, ua, ub); if (band.n < 3) continue;
    for (int i = 0; i < band.n; i++) { Pt q = M(band.x[i], band.y[i]); band.x[i] = q.x; band.y[i] = q.y; }
    Col cb = colAt(mantleDelay((ua + ub) / 2));
    g.fillPolygon(band, pass ? rgbf(cb) : rgbf(cb, .66f));
  }
  for (auto& b : MOT) { Pt q = M(b.u, b.v); Col cb = colAt(mantleDelay(b.u)); g.fillCircle(q.x, q.y, b.r, b.l ? rgbf(mix(cb, {236, 206, 180}, .45f * m)) : rgbf(cb, 1 - .4f * m)); }
  if (O.mode == M_STALK || O.mode == M_POUNCE) { float u = fmodf(t * 40, 40) - 4; for (float v : {-8.f, -3.f, 2.f, 7.f}) { Pt q = M(u, v); g.fillCircle(q.x, q.y, 2.5f, deep); } }
  for (auto& p : PAP) { Pt q = M(p.x, p.y); g.drawPixel(q.x, q.y, lite); g.drawPixel(q.x, q.y + 1, deep); }
  { Pt q = M(18, -6); g.fillEllipse(q.x, q.y, 2, 1, lite); }
  // head with raised eye bumps and the siphon
  { Pt a = RP(0, 3), b = RP(0, 2); g.fillEllipse(a.x, a.y, 11 * qx, 8 * qy, hs); g.fillEllipse(b.x, b.y, 10 * qx, 6.5f * qy, hb); }
  float sd = O.lx >= 0 ? 1 : -1; { Pt a = RP(sd * 11, 6), b = RP(sd * 12, 6); g.fillEllipse(a.x, a.y, 3, 2, hd); g.fillEllipse(b.x, b.y, 1.5f, 1, hs); }
  bool sc = O.mode == M_STARTLED || O.mode == M_PANIC, hungry = S->full < 25 && !sl;
  for (int s = -1; s <= 1; s += 2) {
    Pt ep = RP(s * 8, -1); float ex = ep.x, ey = ep.y;
    g.fillEllipse(ex, ey - 1, 5.5f * qx, 5 * qy, hb); g.fillEllipse(ex, ey - 3, 4 * qx, 2, hl);
    if (sl || O.bl > 0) { g.drawLine(ex - 3, ey, ex + 3, ey, hd); continue; }
    g.fillEllipse(ex, ey, sc ? 4.2f : 3.6f, sc ? 3.6f : 3, rgb(212, 168, 72));
    float pw = sc ? 2 : 4.5f, ph2 = sc ? 1 : 1.6f; g.fillRect(ex - pw / 2 + O.lx * .8f, ey - ph2 / 2, pw, ph2, rgb(12, 8, 8));
    g.drawPixel(ex - 1.5f, ey - 1.5f, rgb(250, 240, 210));
    if (hungry) g.fillRect(ex - 4, ey - 4, 9, 2, hb);
  }
  for (int i : {0, 2, 4, 6}) arm(i, false, suck, true);
}
// while hiding, the backdrop is blended back over Pip; only the eyes stay on top
static void camoVeil() {
  if (O.mode != M_CAMO || !(O.camoK > .02f)) return;
  float x = O.x, y = O.y, k = O.camoK;
  g.veil(holo ? art.reefHolo : art.reefScr, x, y + 4, 36, 42, .65f * k);
  uint16_t hd = rgbf(O.col, .45f);
  for (int s = -1; s <= 1; s += 2) {
    float ex = x + s * 8, ey = y - 1;
    if (O.bl > 0) { g.drawLine(ex - 3, ey, ex + 3, ey, hd); continue; }
    g.fillEllipse(ex, ey, 3.6f, 3, rgb(212, 168, 72)); g.fillRect(ex - 2.25f + O.lx * .8f, ey - .8f, 4.5f, 1.6f, rgb(12, 8, 8)); g.drawPixel(ex - 1.5f, ey - 1.5f, rgb(250, 240, 210));
  }
}

// ---------- forest and wolf ----------
static float nightK = 0, lastBgT = 0;
static float camX() { return (O.x - 160) * .12f; }
static void drawPaintedForest() {
  float dt = min(.1f, max(0.f, t - lastBgT)); lastBgT = t;
  nightK += ((lights ? 0 : 1) - nightK) * min(1.f, dt * 1.5f);
  float bx = -20 - camX();
  if (holo) {
    g.pushBG(art.forestHolo, 360, bx, 1 - .5f * nightK);
    if (nightK > .05f) {
      float mx = 236 - camX() * .4f, my = 34 + g.lift;
      g.fillCircleA(mx, my, 15, rgb(200, 215, 255), .18f * nightK); g.fillCircleA(mx, my, 11, rgb(250, 248, 226), .95f * nightK);
      g.fillCircleA(mx - 3, my - 3, 2.5f, rgb(214, 212, 196), .8f * nightK); g.fillCircleA(mx + 4, my + 4, 1.8f, rgb(214, 212, 196), .8f * nightK);
    }
  } else {
    if (nightK < .999f) g.pushBG(art.forestDay, 360, bx);
    if (nightK > .001f) { g.pushBG(art.forestNight, 360, bx, nightK); g.fillRectA(0, 0, W, H, rgb(4, 6, 22), .5f * nightK); }  // deepen the night
  }
  if (nightK > .05f) for (auto& p : flies) {
    p.vx += rnd(-.03f, .03f); p.vy += rnd(-.03f, .03f); p.vx *= .97f; p.vy *= .97f; p.x += p.vx; p.y += p.vy;
    if (p.x < -4) p.x = W + 4; if (p.x > W + 4) p.x = -4; if (p.y < 110 || p.y > 228) p.vy *= -1;
    float k = nightK * (.3f + .7f * (.5f + .5f * sinf(t * p.sp * 2.5f + p.ph)));
    g.fillCircleA(p.x, p.y, 4, rgb(200, 255, 120), k * .25f); g.fillCircleA(p.x, p.y, 2, rgb(220, 255, 140), k * .5f); g.fillCircleA(p.x, p.y, 1, rgb(250, 255, 200), k);
  }
  else for (auto& p : motes) g.fillCircleA(p.x, 110 + p.y * .45f, 1, rgb(255, 250, 210), p.b * (1 - nightK));
}
static void drawForeGrass() {
  float ox = -camX() * 1.6f;
  static const Col day[3] = {{96, 150, 60}, {120, 170, 70}, {80, 130, 56}}, nt[3] = {{34, 64, 70}, {44, 78, 82}, {28, 54, 64}};
  for (auto& b : fgGrass) {
    float x = fmodf(fmodf(b.x + ox, 390) + 390, 390) - 30, sw = sinf(t * 1.3f + b.x * .07f) * 1.5f;
    uint16_t c = rgbf(mix(day[b.c], nt[b.c], nightK));
    g.drawLine(x, H, x - 2 + sw, H - b.h, c); g.drawLine(x + 2, H, x + 3 + sw, H - b.h - 2, c); g.drawLine(x + 4, H, x + 6 + sw, H - b.h + 2, c);
    if (b.hasFl) g.fillCircle(x + 3 + sw, H - b.h - 3, 1.6f, rgbf(mix(b.fl, {150, 160, 190}, nightK * .7f)));
  }
}
// mouth points measured from each row of the sheet (trot, sit, howl, sleep)
static const float MOUTH[4][2] = {{42, -30}, {39, -34}, {40, -38}, {38, -20}};
void wolfMouth(float& mx, float& my) { mx = O.x + O.dir * MOUTH[O.wrow][0]; my = GY - O.jy + MOUTH[O.wrow][1]; }
static float groundLine(float) { return GY; }
static void drawBall(const Toy& b) {
  float k = 1 - .45f * nightK, a = b.x * .16f;
  if (!b.held && !holo) groundShadow(b.x, 6, 3, .7f * clampf(1 - (GY - b.y) / 90, .15f, 1), groundLine, {20, 34, 18});
  g.fillEllipseS(b.x, b.y, 4.3f, 4.3f, rgbf({122, 158, 30}, k)); g.fillEllipseS(b.x - .4f, b.y - .5f, 3.6f, 3.6f, rgbf({188, 226, 62}, k)); g.fillEllipseS(b.x - 1, b.y - 1.2f, 2, 1.9f, rgbf({226, 250, 128}, k));
  for (int i = -2; i <= 2; i++) g.fillEllipseS(b.x + cosf(a) * i * 1.4f - sinf(a) * i * i * .35f, b.y + sinf(a) * i * 1.4f + cosf(a) * i * i * .35f, .6f, .6f, rgbf({250, 255, 236}, k), .85f);
}
static void drawMeat(const Food& p, float k) {
  float x = p.x, y = p.y - 1;
  if (!holo) groundShadow(x + 1, 8, 3, .6f * clampf(1 - (GY - p.y) / 90, .15f, 1), groundLine, {20, 34, 18});
  for (float q : {-1.4f, 1.4f}) g.fillEllipseS(x + 8, y + q, 1.6f, 1.5f, rgbf({240, 230, 210}, k));
  g.fillEllipseS(x + 5.5f, y, 2.6f, 1.1f, rgbf({224, 210, 186}, k));
  g.fillEllipseS(x, y, 5.6f, 3.7f, rgbf({122, 44, 34}, k)); g.fillEllipseS(x - .4f, y - .6f, 4.8f, 2.9f, rgbf({178, 78, 52}, k)); g.fillEllipseS(x - 1.6f, y - 1.6f, 2.4f, 1, rgbf({232, 150, 108}, k), .8f);
}
// sitting: tail wags, a slow look up, and blinks; one step is SIT_DT seconds
static const uint8_t SIT_SEQ[] = {0,0,0,0,0,0,0,0,4,1,1,4,0,0,4,1,1,4,0,0,0,0,0,5,3,5,0,0,0,0,0,0,2,2,2,2,2,2,2,2,2,0,0,0,0,5,3,5};
#define SIT_DT .12f
static void drawSheetWolf() {
  bool sl = O.mode == M_SLEEP && wolfBedded(), sit = (O.stillT > .25f || O.mode == M_EAT) && O.mode != M_STARTLED && O.mode != M_HOWL;
  int r = sl ? 3 : O.mode == M_HOWL ? 2 : sit ? 1 : 0; if (!WOLF_ROW_LEN[r]) r = 0;
  int n = WOLF_ROW_LEN[r]; if (!n) return; O.wrow = r;
  int i = 0;
  if (r == 0) i = (int)floorf(O.walk * n / 5.6f) % n;
  else if (r == 1) i = SIT_SEQ[(int)floorf(t / SIT_DT) % (int)sizeof(SIT_SEQ)] % n;
  else if (r == 2) i = min(n - 1, max(0, (int)floorf((2.4f - O.timer) / .3f)));
  else { int p = (int)floorf(t / .8f) % (2 * n - 2); i = p < n ? p : 2 * n - 2 - p; }
  const int h = WOLF_FRAME; float x = O.x + O.dir * 6 - h / 2.f, y = GY - O.jy - h + 2;
  if (!holo) groundShadow(O.x + O.dir * (r == 3 ? 2 : 4), (r == 0 ? 33 : 27) - O.jy * .25f, 6, .7f * (1 - min(1.f, O.jy / 60) * .6f) * (1 - nightK * .25f), groundLine, mix({24, 44, 20}, {4, 8, 26}, nightK));
  // the light on Ash: warm by day, moonlit blue at night, with a thin bright edge along her top side
  Col tc = mix({1.02f, .99f, .93f}, {.56f, .62f, .86f}, nightK), rc = mix({52, 44, 20}, {46, 62, 104}, nightK);
  const int tn[3] = {(int)(tc.r * 256), (int)(tc.g * 256), (int)(tc.b * 256)}, rim[3] = {(int)rc.r, (int)rc.g, (int)rc.b}, at = WOLF_ROWS[r][i] * WOLF_FRAME * WOLF_FRAME;
  g.blitLit(art.wolfSheet + at, art.wolfAlpha + at / 2, WOLF_FRAME, x, y, O.dir < 0, tn, rim);
}

// ---------- desert and bearded dragon ----------
static float dk = 0, dLast = 0;
static const Pt MESA_A[12] = {{-4, 148}, {-4, 128}, {10, 126}, {16, 108}, {30, 104}, {54, 104}, {60, 116}, {70, 120}, {96, 126}, {130, 132}, {150, 140}, {150, 148}};
static const Pt MESA_B[12] = {{170, 148}, {196, 136}, {206, 122}, {214, 118}, {258, 116}, {264, 104}, {278, 102}, {292, 104}, {296, 118}, {310, 122}, {324, 124}, {324, 148}};
static float dune(float x, int n) { return n ? 180 + 7 * sinf(x * .017f + 2.6f) + 3 * sinf(x * .06f) : 152 + 6 * sinf(x * .021f + .8f) + 4 * sinf(x * .05f + 2); }
static Pt DUNE1[17], DUNE2[17], ROCK[34]; static int rockN = 0;
static const float SPIN[5][2] = {{8, 1}, {104, .8f}, {142, 1.1f}, {178, .7f}, {304, 1}};
static const Pt LEDGE[8] = {{0, GY + 2}, {0, GY - 24}, {8, GY - 29}, {26, GY - 31}, {42, GY - 27}, {52, GY - 18}, {56, GY - 8}, {54, GY + 2}};
static void desertInit() {
  for (int i = 0; i < 17; i++) { DUNE1[i] = {i * 20.f, dune(i * 20.f, 0)}; DUNE2[i] = {i * 20.f, dune(i * 20.f, 1)}; }
  rockN = 0; for (int x = 184; x <= 304; x += 4) ROCK[rockN++] = {(float)x, min((float)GY + 2, rockTop(x) + 1 + sinf(x * .35f) * .6f)};
  ROCK[rockN++] = {306, GY + 6}; ROCK[rockN++] = {182, GY + 6};
}
static Poly toPoly(const Pt* p, int n) { Poly q; for (int i = 0; i < n; i++) q.add(p[i].x, p[i].y); return q; }
static void drawDesert() {
  float dt = min(.1f, max(0.f, t - dLast)); dLast = t; dk += ((lights ? 0 : 1) - dk) * min(1.f, dt * 1.5f);
  auto N = [&](Col a, Col b) { return rgbf(mix(a, b, dk)); };
  // the painted desert (Codex art): day and night, crossfaded with the lights
  if (!holo) { if (dk < .999f) g.pushBG(art.desertDay, 320, 0); if (dk > .001f) g.pushBG(art.desertNight, 320, 0, dk); return; }
  if (!holo) for (int i = 0; i < 18; i++) { float k = min(1.f, i / 14.f); g.fillRect(0, i * 10, W, 10, N(mix({70, 124, 190}, {240, 200, 150}, powf(k, 1.6f)), mix({6, 8, 24}, {34, 28, 54}, k))); }
  if (dk > .05f) for (auto& s : STARS) g.drawPixel(s[0], s[1], rgbf({230, 236, 255}, dk * s[2] * (.6f + .4f * sinf(t * 2 + s[3]))));
  if (dk < .95f) { float k = 1 - dk; g.fillCircleA(256, 46, 26, rgb(255, 230, 170), .12f * k); g.fillCircleA(256, 46, 16, rgb(255, 236, 190), .28f * k); g.fillCircleA(256, 46, 10, rgb(255, 250, 230), k); }
  if (dk > .05f) { g.fillCircleA(70, 36, 14, rgb(200, 210, 255), .15f * dk); g.fillCircleA(70, 36, 9, rgb(244, 240, 224), .95f * dk); g.fillCircleA(67, 33, 2, rgb(206, 204, 190), .8f * dk); g.fillCircleA(73, 39, 1.5f, rgb(206, 204, 190), .8f * dk); }
  uint16_t rk = N({158, 80, 52}, {52, 38, 48}), rkD = N({122, 66, 44}, {34, 26, 36}), rkL = N({232, 164, 112}, {90, 78, 104});
  auto strata = [&](float off, uint16_t c) { Pt p[40]; int n = 0; for (int x = 188; x <= 300; x += 4) { float y = rockTop(x) + off; if (y < GY + 3) p[n++] = {(float)x, y}; } pline(p, n, c); };
  if (holo) {
    pline(MESA_A + 1, 10, N({130, 70, 60}, {60, 60, 110})); pline(MESA_B + 1, 10, N({150, 80, 60}, {70, 70, 120}));
    pline(DUNE1, 17, N({170, 104, 60}, {76, 66, 100})); pline(DUNE2, 17, N({210, 130, 70}, {100, 80, 104}));
    g.drawLine(0, GY + 1, W, GY + 1, N({200, 120, 70}, {90, 80, 110}));
    for (auto& r : RIPS) g.drawLine(r[0], r[1], r[0] + r[2], r[1] - 1, N({110, 64, 40}, {50, 44, 70}));
    g.fillPolygon(toPoly(LEDGE, 8), rgb(30, 16, 12)); pline(LEDGE + 1, 6, rkL); g.fillEllipse(30, GY - 3, 14, 7, 0);
    g.fillPolygon(toPoly(ROCK, rockN), rgb(34, 18, 12)); pline(ROCK, rockN - 2, rkL); strata(7, rkD); strata(13, rkD);
  } else {
    g.fillPolygon(toPoly(MESA_A, 12), N({200, 140, 122}, {40, 34, 62})); g.fillPolygon(toPoly(MESA_B, 12), N({180, 104, 76}, {34, 28, 52}));
    g.drawLine(206, 124, 296, 121, N({150, 82, 62}, {30, 24, 46})); g.drawLine(214, 132, 312, 129, N({150, 82, 62}, {30, 24, 46}));
    Poly d1; d1.add(0, H); for (auto& p : DUNE1) d1.add(p.x, p.y); d1.add(W, H); g.fillPolygon(d1, N({222, 160, 98}, {58, 46, 62}));
    Poly d2; d2.add(0, H); for (auto& p : DUNE2) d2.add(p.x, p.y); d2.add(W, H); g.fillPolygon(d2, N({206, 136, 80}, {50, 38, 52}));
    g.fillRect(0, GY - 4, W, H - GY + 4, N({198, 122, 72}, {46, 34, 46}));
    for (auto& r : RIPS) { g.drawLine(r[0], r[1], r[0] + r[2], r[1] - 1, N({166, 98, 56}, {38, 28, 38})); g.drawLine(r[0] + 1, r[1] + 1, r[0] + r[2], r[1], N({226, 162, 106}, {60, 46, 58})); }
    g.fillPolygon(toPoly(LEDGE, 8), rk); g.drawLine(4, GY - 20, 44, GY - 22, rkD); g.drawLine(2, GY - 12, 50, GY - 13, rkD); pline(LEDGE + 1, 4, rkL);
    g.fillEllipse(30, GY - 3, 14, 7, rgb(24, 14, 10)); g.fillEllipse(36, GY + 3, 22, 3, N({214, 146, 90}, {54, 42, 52}));
    g.fillEllipse(244, GY + 4, 64, 4, N({150, 84, 50}, {34, 24, 34}));
    g.fillPolygon(toPoly(ROCK, rockN), rk); strata(3, N({190, 112, 72}, {60, 46, 58})); strata(9, rkD); strata(15, rkD); pline(ROCK + 2, rockN - 6, rkL);
    g.drawLine(262, GY - 12, 266, GY - 4, rkD); g.drawLine(266, GY - 4, 264, GY + 1, rkD); g.drawLine(214, GY - 20, 240, GY - 20, rkL);
  }
  uint16_t sc = N({176, 170, 84}, {64, 70, 60}), sc2 = N({210, 198, 110}, {82, 88, 74});
  for (auto& sp : SPIN) for (int j = 0; j < 7; j++) {
    float x = sp[0], a = -PI / 2 + (j - 3) * .32f + sinf(t * 1.2f + x + j) * .05f, l = (10 + ((j * 7) % 5) * 1.6f) * sp[1];
    g.drawLine(x, GY + 5, x + cosf(a) * l, GY + 5 + sinf(a) * l, j % 2 ? sc : sc2);
  }
}
static void drawCricket(const Food& p) {
  float d = p.d, x = p.x, y = p.y; uint16_t c = rgb(136, 94, 52), dd = rgb(78, 52, 30), an = rgb(156, 124, 84);
  g.drawLine(x - d, y, x - d * 4, y - 3, dd); g.drawLine(x - d * 4, y - 3, x - d * 6, y + 1, dd);
  g.fillEllipse(x, y, 3.5f, 1.6f, c); g.fillCircle(x + d * 3.5f, y - .5f, 1.4f, dd);
  g.drawLine(x + d * 4, y - 1, x + d * 10, y - 6, an); g.drawLine(x + d * 4, y - 1, x + d * 9, y - 3, an);
}
static void drawFly(const Toy& b) {
  bool w = sinf(t * 60) > 0;
  g.fillEllipse(b.x - 1, b.y - (w ? 3 : 1.5f), 2, 1.2f, rgb(190, 214, 232)); g.fillEllipse(b.x + 1, b.y - (w ? 2.5f : 1), 2, 1.2f, rgb(170, 196, 220));
  g.fillEllipse(b.x, b.y, 2, 1.4f, rgb(80, 84, 96)); g.drawPixel(b.x + 2, b.y - 1, rgb(210, 70, 56));
}
static const Pt DTOR[11] = {{-17, -6.5f}, {-10, -13}, {0, -15}, {10, -14.5f}, {18, -13}, {22, -9}, {19, -3}, {9, -1.5f}, {0, -1.2f}, {-10, -2}, {-18, -3}};
static const Pt DUP[9] = {{-3, -5.5f}, {3, -7}, {10, -6.6f}, {15, -4.6f}, {19, -1.6f}, {19.6f, .4f}, {10, 1}, {2, 1.5f}, {-3, 1.5f}};
static const Pt DJAW[8] = {{-3, 1.5f}, {2, 1.5f}, {10, 1}, {18.5f, .8f}, {16, 2.6f}, {8, 3.6f}, {1, 4}, {-3, 3}};
struct DLeg { Poly pts; Pt toe[3]; Pt F; };
static void drawDragon() {
  float d = O.dir; bool sl = dragonBedded(), st = O.mode == M_STARTLED;
  bool bask = O.mode == M_BASK && fabsf(O.x - 236) < 16;
  const float DS = 1.3f;
  auto gs = [](float x) { return (groundY(x - 6) + groundY(x) + groundY(x + 6)) / 3; };
  // local frame: x forward, y down; every point sits on the smoothed ground under it
  auto P = [&](float x, float y) { float X = O.x + d * x * DS, an = clampf(atan2f(gs(X + d * 5) - gs(X - d * 5), 10), -1, 1); return Pt{X - d * sinf(an) * y * DS, gs(X) - O.jy + cosf(an) * y * DS}; };
  float mv = O.jy > 0 ? 0 : min(1.f, fabsf(O.vx) / .9f), ph = O.walk;
  float Lf = 1, Lb = 1; if (sl) { Lf = .55f; Lb = .5f; } else if (st) { Lf = .72f; Lb = .68f; } else if (bask) { Lf = 1.5f; Lb = 1.05f; }
  auto Lx = [&](float x) { return Lb + (Lf - Lb) * clampf((x + 17) / 39, 0, 1); };
  float sway = fabsf(sinf(ph)) * mv * .8f, bob = O.mode == M_BOB ? fabsf(sinf(O.timer * 11)) * 3.5f : 0;
  auto LP = [&](float x, float y) { return P(x, y * Lx(x) - sway); };
  Col base = mix({138, 102, 70}, {224, 162, 92}, O.ht), B = mix(sl ? mix(base, {160, 140, 118}, .35f) : base, {40, 40, 60}, dk * .55f);
  uint16_t C = rgbf(B), far = rgbf(B, .62f), oc = rgbf(B, .3f), pat = rgbf(mix(B, {64, 42, 28}, .5f)), lite = rgbf(mix(B, {244, 226, 186}, .45f));
  uint16_t belly = rgbf(mix(B, {236, 214, 172}, .55f)), beard = rgbf(mix(mix(B, {70, 58, 48}, .3f), {18, 16, 16}, O.bk)), spk = rgbf(mix(B, {246, 230, 190}, .3f));
  // a soft shadow that lies along the ground and over the rock
  if (!holo) groundShadow(O.x - d * 16, 52, 7, .8f * (1 - min(1.f, O.jy / 50) * .6f), [](float x) { return (groundY(x - 11) + groundY(x - 5) + groundY(x) + groundY(x + 5) + groundY(x + 11)) / 5; }, mix({64, 24, 20}, {10, 8, 34}, dk));
  auto leg = [&](bool front, float phz, bool isFar) {
    float lift = max(0.f, -cosf(phz)) * 3 * mv, str = sinf(phz) * 6 * mv, o = isFar ? -2.5f : 0;
    Pt pts[4], toe[3]; float ws[4];
    if (front) {
      float x0 = 13 + o; Pt S0{x0, -6 * Lx(x0) - sway}, E, F;
      if (sl) { E = {x0 - 3, -1.2f}; F = {x0 - 9, -.3f}; }
      else if (bask) { F = {x0 + 3, 0}; E = {x0 + .5f, S0.y * .5f}; }
      else if (O.mode == M_WAVE && !isFar) { float w = t * 4; F = {x0 + 7 + cosf(w) * 2.5f, -9 + sinf(w) * 2.5f}; E = {x0 + 5, -3}; }
      else { F = {x0 + 4 + str, -lift}; E = {(S0.x + F.x) / 2 - 3, (S0.y + F.y) / 2 - .5f}; }
      pts[0] = S0; pts[1] = E; pts[2] = F; pts[3] = {F.x + 3.5f, F.y};
      float w4[4] = {8.4f, 5.8f, 3.8f, 2}; memcpy(ws, w4, sizeof ws);
      toe[0] = {F.x + 5.5f, F.y + .2f}; toe[1] = {F.x + 4.5f, F.y + 1.2f}; toe[2] = {F.x - 2, F.y + .6f};
    } else {
      float x0 = -11 + o; Pt H0{x0, -6.5f * Lx(x0) - sway}, K, F;
      if (sl) { K = {x0 - 1, -1.6f}; F = {x0 - 8, -.3f}; }
      else { F = {x0 - 1 + str, -lift}; K = {x0 + 5, (H0.y + F.y) / 2 - 1.5f}; }
      pts[0] = H0; pts[1] = K; pts[2] = F; pts[3] = {F.x + 4.5f, F.y};
      float w4[4] = {12, 7.2f, 4, 2.3f}; memcpy(ws, w4, sizeof ws);
      toe[0] = {F.x + 7, F.y + .2f}; toe[1] = {F.x + 6, F.y + 1.3f}; toe[2] = {F.x - 3, F.y + .6f};
    }
    DLeg L; Pt wp[4]; for (int i = 0; i < 4; i++) wp[i] = P(pts[i].x, pts[i].y);
    L.pts = stroke(wp, ws, 4); for (int i = 0; i < 3; i++) L.toe[i] = P(toe[i].x, toe[i].y); L.F = P(pts[2].x, pts[2].y);
    return L;
  };
  auto toes = [&](const DLeg& L, uint16_t col) { for (auto& q : L.toe) g.drawLine(L.F.x, L.F.y, q.x, q.y, col); };
  DLeg LF = leg(true, ph + PI, true), LH = leg(false, ph, true), NF = leg(true, ph, false), NH = leg(false, ph + PI, false);
  { Poly ps[2] = {LF.pts, LH.pts}; uint16_t cs[2] = {far, far}; group(ps, cs, 2, oc); } toes(LF, oc); toes(LH, oc);
  float tw = sinf(t * 1.1f) * 1.6f * (sl ? .25f : 1) + (st ? -3 : 0);
  // in the paddling pool he curls his tail round under the water, so none of it pokes out past the rim
  bool inPool = pool.on && (pool.ph == PP_SPLASH || (pool.ph == PP_HOP && fabsf(O.x - pool.x) < 30)); O.tc += ((inPool ? 1 : 0) - O.tc) * .12f;
  static const float TC[6][2] = {{-15, -6.5f}, {-23, -4.5f}, {-29, -2.6f}, {-30, -.9f}, {-24, -.6f}, {-17, -1.4f}};  // a loop that stays behind the pool's front wall
  Pt TPl[6] = {{-15, -6.5f * Lb - sway}, {-24, -4.8f * Lb}, {-33, -3.3f}, {-42, -2.3f}, {-51, -1.7f}, {-59, -2.4f - tw}}, TP[6];
  for (int i = 0; i < 6; i++) TP[i] = P(TPl[i].x + (TC[i][0] - TPl[i].x) * O.tc, TPl[i].y + (TC[i][1] - TPl[i].y) * O.tc);
  const float TW[6] = {13, 10, 7.4f, 5, 3, 1.5f};
  float ha = -.04f; if (sl) ha = .14f; else if (st) ha = -.2f; else if (bask) ha = -.3f; else if (O.hasAim && (O.mode == M_PLAY || O.tongue > 0)) ha = O.aim; else if (O.mode == M_HUNT) ha = .06f;
  if (!sl) ha += sinf(t * .9f) * .03f;
  float hb0 = 19 + (O.tongue > 0 ? 3 : 0), hb1 = -10 * Lf - sway - bob, hc = cosf(ha), hs = sinf(ha);
  // the head stays rigid, tilted with the ground under the neck
  float HX = O.x + d * hb0 * DS, anH = clampf(atan2f(gs(HX + d * 5) - gs(HX - d * 5), 10), -1, 1); Pt A0 = P(hb0, hb1); float cH = cosf(anH), sH = sinf(anH);
  auto Hd = [&](float x, float y) { float xr = x * hc - y * hs, yr = x * hs + y * hc; return Pt{A0.x + d * (xr * cH - yr * sH) * DS, A0.y + (xr * sH + yr * cH) * DS}; };
  float ja = O.gape * .42f, jc = cosf(ja), js = sinf(ja);
  auto Jw = [&](float x, float y) { float u = x - 2, v = y - 1.5f; return Hd(2 + u * jc - v * js, 1.5f + u * js + v * jc); };
  float p = O.bd; Pt BRD[8] = {{-5, 2.5f}, {2, 3.8f}, {9, 3.6f}, {12, 4.6f + 3 * p}, {8, 7 + 6 * p}, {2, 8.2f + 7 * p}, {-3, 6.8f + 5 * p}, {-6, 4.2f}};
  {
    Poly parts[6]; uint16_t cols[6] = {C, C, C, beard, C, C};
    parts[0] = stroke(TP, TW, 6);
    parts[1] = spl(DTOR, 11); for (int i = 0; i < parts[1].n; i++) { Pt q = LP(parts[1].x[i], parts[1].y[i]); parts[1].x[i] = q.x; parts[1].y[i] = q.y; }
    Pt nk[4] = {LP(14, -13), Hd(-3, -5.5f), Hd(-3, 3), LP(18, -3)}; parts[2] = toPoly(nk, 4);
    for (auto& q : BRD) { Pt r = Jw(q.x, q.y); parts[3].add(r.x, r.y); }
    for (auto& q : DJAW) { Pt r = Jw(q.x, q.y); parts[4].add(r.x, r.y); }
    for (auto& q : DUP) { Pt r = Hd(q.x, q.y); parts[5].add(r.x, r.y); }
    group(parts, cols, 6, oc);
  }
  if (O.gape > .15f) { Pt m4[4] = {Hd(2, 1.5f), Hd(19.4f, .6f), Jw(18.5f, .8f), Jw(2, 1.5f)}; g.fillPolygon(toPoly(m4, 4), rgb(236, 198, 84)); }
  { static const Pt BL[8] = {{-15, -5}, {0, -4.6f}, {15, -5}, {20, -3.6f}, {9, -2}, {0, -1.6f}, {-10, -2.4f}, {-17, -3.2f}}; Poly q; for (auto& b : BL) { Pt r = LP(b.x, b.y); q.add(r.x, r.y); } g.fillPolygon(q, belly); }
  auto top = [](float x) { return x < 0 ? -15 + .02f * x * x : -15 + .006f * x * x; };
  for (float x : {-12.f, -5.f, 2.f, 9.f, 14.f}) { Pt b = LP(x, top(x) + 3.2f); g.fillEllipse(b.x, b.y, 4, 2, pat); g.drawPixel(b.x, b.y, lite); }
  for (int i = 1; i < 5; i++) g.fillEllipse(TP[i].x, TP[i].y, max(1.f, TW[i] * .35f), max(1.f, TW[i] * .22f), pat);
  auto tri = [&](Pt A, Pt Bq, Pt T2, uint16_t col) { g.fillTriangle(A.x, A.y, Bq.x, Bq.y, T2.x, T2.y, col); };
  for (float x = -14; x <= 16; x += 4) { float y = top(x) + .6f; tri(LP(x - 1.4f, y), LP(x + 1.4f, y), LP(x - 1.2f, y - 2.2f), spk); }
  for (float x = -14; x <= 16; x += 3.4f) tri(LP(x - 1.3f, -4.8f), LP(x + 1.3f, -4.8f), LP(x - 1.6f, -2.2f), spk);
  { Poly ps[2] = {NH.pts, NF.pts}; uint16_t cs[2] = {C, C}; group(ps, cs, 2, oc); } toes(NH, oc); toes(NF, oc);
  static const float SP[4][4] = {{-2, -5.2f, -5, -8.6f}, {1, -6.4f, -1.5f, -9.6f}, {-3, 0, -6.5f, -.6f}, {-3, -2.6f, -6.5f, -4}};
  for (auto& s : SP) tri(Hd(s[0] - 1, s[1]), Hd(s[0] + 1.2f, s[1] + .4f), Hd(s[2], s[3]), spk);
  uint16_t bsp = O.bk > .5f ? rgb(44, 40, 38) : spk;
  for (int i = 3; i < 6; i++) for (float u : {.25f, .75f}) {
    float x = BRD[i].x + (BRD[i + 1].x - BRD[i].x) * u, y = BRD[i].y + (BRD[i + 1].y - BRD[i].y) * u;
    tri(Jw(x - 1.2f, y - .4f), Jw(x + 1.2f, y - .4f), Jw(x - .6f, y + 2.2f + 1.6f * p), bsp);
  }
  Pt e2 = Hd(-.5f, -1); g.fillEllipse(e2.x, e2.y, 1.6f, 1.8f, oc);
  Pt e = Hd(10, -3.4f), b1 = Hd(7, -5.6f), b2 = Hd(13.5f, -4.8f); g.drawLine(b1.x, b1.y, b2.x, b2.y, pat);
  if (sl || O.bl > 0 || (O.joy > 0 && !st)) g.drawLine(e.x - 2, e.y, e.x + 2, e.y + .5f, oc);
  else { g.fillCircle(e.x, e.y, 3, rgb(60, 38, 24)); g.fillCircle(e.x, e.y, 2, rgb(214, 150, 60)); g.fillCircle(e.x + d * .5f, e.y, 1, rgb(10, 8, 6)); g.drawPixel(e.x - d, e.y - 1, rgb(255, 250, 230)); }
  Pt nn = Hd(17, -2.2f); g.drawPixel(nn.x, nn.y, oc);
  if (O.gape <= .15f) { Pt m1 = Hd(19.4f, .5f), m2 = Hd(2, 1.4f), m3 = Hd(0, .4f); g.drawLine(m1.x, m1.y, m2.x, m2.y, oc); g.drawLine(m2.x, m2.y, m3.x, m3.y, oc); }
  if (O.tongue > 0) {
    float k = sinf(PI * clampf(1 - O.tongue / .24f, 0, 1)); Pt m = Hd(19, 1); float x2 = m.x + (O.tg[0] - m.x) * k, y2 = m.y + (O.tg[1] - m.y) * k;
    Pt tp[2] = {m, {x2, y2}}; float tw2[2] = {3.2f, 2.6f}; g.fillPolygon(stroke(tp, tw2, 2), rgb(206, 86, 92)); g.fillCircle(x2, y2, 1.6f, rgb(226, 110, 110));
  }
}

// ---------- weather (net.cpp reads it from Open-Meteo) ----------
// Clouds and fog sit behind the pet; rain, snow and lightning fall in front of it.
// In Pip's tank the rain shows as ripples on the surface and the snow melts as it sinks.
struct WxP { float x, y, v, l; };
static WxP wxp[90]; static int wxn = 0, wxKind = -1; static float wxLast = 0, flashK = 0, boltT = 0, boltX = 0, nextBolt = 6;
static int wxCount(int w) { return w == WX_DRIZZLE ? 28 : w == WX_RAIN ? 64 : w == WX_STORM ? 90 : w == WX_SNOW ? 80 : 0; }
static bool wxWet(int w) { return w == WX_DRIZZLE || w == WX_RAIN || w == WX_STORM; }
static bool wxCloudy(int w) { return w != WX_CLEAR && w != WX_FOG; }
static void wxSpawn(WxP& p, int w, bool top) {
  p.x = rnd(-20, W + 10); p.y = top ? rnd(-20, 0) : rnd(0, H); p.l = rnd(.5f, 1);
  p.v = w == WX_SNOW ? rnd(.35f, .8f) : w == WX_DRIZZLE ? rnd(3.5f, 5) : rnd(6, 8.5f);
  if (!wolfLike() && wxWet(w)) { p.y = rnd(4, 14) + g.lift; p.v = rnd(0, 1); }  // ripple: v is its age
}
static void stepWeather() {
  float dt = min(.1f, max(0.f, t - wxLast)), f = dt * 30; wxLast = t;
  int w = weatherKnown() ? weatherNow() : WX_CLEAR;
  if (w != wxKind) { wxKind = w; wxn = wxCount(w); for (int i = 0; i < wxn; i++) wxSpawn(wxp[i], w, false); }
  float wind = w == WX_STORM ? 2.2f : w == WX_RAIN ? 1 : .4f;
  for (int i = 0; i < wxn; i++) {
    WxP& p = wxp[i];
    if (!wolfLike() && wxWet(w)) { p.v += dt * (w == WX_DRIZZLE ? .7f : 1.1f); if (p.v > 1) wxSpawn(p, w, true), p.v = 0; continue; }
    if (w == WX_SNOW) { p.y += p.v * f; p.x += sinf(t * 1.3f + i) * .3f * f; if (p.y > (wolfLike() ? H : 70 + g.lift)) wxSpawn(p, w, true); }
    else { p.y += p.v * f; p.x += wind * f * .5f; if (p.y > H) wxSpawn(p, w, true); }
  }
  flashK = max(0.f, flashK - dt * 2.5f); boltT -= dt;
  if (w == WX_STORM && (nextBolt -= dt) <= 0) { flashK = 1; boltT = .18f; boltX = rnd(40, W - 40); nextBolt = rnd(7, 18); }
}
static void drawWeatherBack() {
  stepWeather();
  int w = wxKind;
  if (!wolfLike()) { if (wxCloudy(w) || w == WX_FOG) g.fillRectA(0, 0, W, H, rgb(20, 30, 50), w == WX_STORM ? .3f : .15f); return; }
  if (wxCloudy(w)) {
    if (!holo) g.fillRectA(0, 0, W, H, w == WX_STORM ? rgb(30, 34, 48) : rgb(70, 78, 92), w == WX_CLOUDY ? .2f : w == WX_STORM ? .45f : .32f);
    Col cc = w == WX_STORM ? Col{78, 82, 100} : w == WX_CLOUDY || w == WX_SNOW ? Col{205, 210, 222} : Col{140, 146, 162};
    for (int i = 0; i < 6; i++) {  // slow clouds along the top
      float x = fmodf(i * 71 + t * (2 + i * .7f), W + 140) - 70, y = 16 + (i % 3) * 11 + g.lift;
      for (int k = -3; k <= 3; k++) g.fillCircleA(x + k * 13, y - (3 - abs(k)) * 4, 18 - abs(k) * 3, rgbf(cc, lights ? 1 : .45f), holo ? .45f : .7f);
    }
  }
  if (w == WX_FOG) for (int i = 0; i < 6; i++) g.fillRectA(0, 60 + i * 30, W, 30, rgb(205, 210, 220), (holo ? .1f : .2f) + i * .06f);
}
static void drawWeatherFront() {
  int w = wxKind;
  if (!wolfLike() && wxWet(w)) {  // ripples spreading on the surface
    for (int i = 0; i < wxn; i++) {
      // blended, not darkened, so they fade out over the bright surface of the screen art too
      const WxP& p = wxp[i]; float r = 1 + p.v * 12, a = (1 - p.v) * (.5f + .5f * p.l); uint16_t c = rgb(225, 245, 255);
      g.fillRectA(p.x - r, p.y, 3, 1, c, a); g.fillRectA(p.x + r - 3, p.y, 3, 1, c, a);
      g.fillRectA(p.x - r * .6f, p.y + 2, 2, 1, c, a * .7f); g.fillRectA(p.x + r * .6f - 2, p.y + 2, 2, 1, c, a * .7f);
      if (p.v < .2f) g.fillRectA(p.x, p.y - 5, 1, 4, c, a);
    }
  } else if (w == WX_SNOW) {
    for (int i = 0; i < wxn; i++) {
      const WxP& p = wxp[i]; float a = wolfLike() ? p.l : p.l * clampf(1 - (p.y - g.lift) / 70, 0, 1);
      uint16_t c = rgb(245, 248, 255); g.fillRectA(p.x, p.y, 2, 2, c, a);
      if (p.l > .8f) { g.fillRectA(p.x - 1, p.y, 4, 1, c, a * .7f); g.fillRectA(p.x + 1, p.y - 1, 1, 4, c, a * .7f); }
    }
  } else if (wxWet(w)) {
    float len = w == WX_DRIZZLE ? 6 : 11, wind = w == WX_STORM ? 2.2f : w == WX_RAIN ? 1 : .4f;
    for (int i = 0; i < wxn; i++) {
      const WxP& p = wxp[i]; uint16_t c = rgbf({200, 222, 255}, .6f + .4f * p.l);
      g.drawLine(p.x, p.y, p.x - wind * len * .3f, p.y - len, c);
      if (w != WX_DRIZZLE && p.l > .75f) g.drawLine(p.x + 1, p.y, p.x + 1 - wind * len * .3f, p.y - len, c);
    }
  }
  if (boltT > 0 && wolfLike()) {  // a forked bolt from the clouds
    float x = boltX, y = 20 + g.lift; uint16_t c = rgb(250, 250, 255);
    for (int i = 0; i < 6; i++) { float nx = x + rnd(-10, 10), ny = y + 16; g.drawLine(x, y, nx, ny, c); g.drawLine(x + 1, y, nx + 1, ny, c); x = nx; y = ny; }
  }
  if (flashK > 0) g.fillRectA(0, 0, W, H, rgb(235, 240, 255), .45f * flashK * flashK);
}

// ---------- HUD, caption, frame ----------
static void drawHud() {
  float d = g.dim; g.dim = max(d, .6f);
  float v[3] = {S->full, S->happy, S->energy}; uint16_t c[3] = {rgb(255, 150, 60), rgb(255, 90, 160), rgb(120, 200, 255)};
  for (int i = 0; i < 3; i++) {
    float y = 8 + i * 9;
    if (i == 0) g.fillCircle(9, y + 2, 2, c[i]); else if (i == 1) heart(9, y + 1, c[i]); else { g.fillCircle(9, y + 2, 3, c[i]); g.fillCircle(11, y + 1, 2, 0); }
    g.fillRect(16, y, 40, 5, rgb(24, 34, 56)); g.fillRect(16, y, roundf(40 * v[i] / 100), 5, v[i] < 25 ? rgb(255, 70, 70) : c[i]);
  }
  struct tm lt;  // the time and the outside temperature, once the tank is online
  if (netClock(lt)) {
    char b[20]; int h = lt.tm_hour % 12 ? lt.tm_hour % 12 : 12;
    if (weatherKnown() && weatherTest() < 0) snprintf(b, sizeof b, "%d:%02d %d%c", h, lt.tm_min, (int)roundf(TEMP_FAHRENHEIT ? weatherTempC() * 1.8f + 32 : weatherTempC()), TEMP_FAHRENHEIT ? 'F' : 'C');
    else snprintf(b, sizeof b, "%d:%02d", h, lt.tm_min);
    LGFX_Sprite* sp = g.s; sp->setFont(&fonts::Font2); sp->setTextSize(1); sp->setTextDatum(lgfx::top_left);
    sp->setTextColor(rgbf({190, 205, 235}, g.dim)); sp->drawString(b, 6, 35);
  }
  g.dim = d;
}
static void drawCaption() {
  if (!captionOn || msgT <= 0 || !caption[0]) return;
  LGFX_Sprite* s = g.s; s->setFont(&fonts::Font2); s->setTextSize(1);  // 16 px: Font0 was too small to read in the cube
  // Along the top edge, to the right of the meters when they are on.
  const int left = hudOn ? 62 : 6, right = SCR_W - 6, maxW = right - left, lh = 16;
  float k = min(1.f, msgT / .5f); uint16_t col = rgbf({230, 236, 255}, k * max(g.dim, .7f));
  // word-wrap into at most two centred lines
  char lines[2][96]; int nl = 0; const char* src = caption;
  while (*src && nl < 2) {
    char tmp[96]; int fit = 0; const char* q = src;
    for (;;) {
      const char* e = q; while (*e && *e != ' ') e++;
      int L = e - src; memcpy(tmp, src, L); tmp[L] = 0;
      if (s->textWidth(tmp) > maxW && fit > 0) break;
      fit = L; if (!*e) break; q = e + 1;
    }
    memcpy(lines[nl], src, fit); lines[nl][fit] = 0; nl++;
    src += fit; while (*src == ' ') src++;
  }
  int y0 = 4;
  s->setTextColor(col);
  s->setTextDatum(lgfx::top_center);
  for (int i = 0; i < nl; i++) s->drawString(lines[i], (left + right) / 2, y0 + i * lh);
  if (captionHearts && nl == 1) {  // a heart on each side of the message
    float cx = (left + right) / 2, hw = s->textWidth(lines[0]) / 2.f + 10; uint16_t hc = rgbf({255, 90, 130}, k);
    heart(cx - hw, y0 + 5, hc); heart(cx + hw, y0 + 5, hc);
  }
}

// ---------- Feed and Play surprises: the shrimp jar, the tug-of-war rope, the paddling pool ----------
static void drawLid(float x, float y, float a, float k) {
  float w = JAR_W - 6;
  g.fillRect(x - w / 2, y - 5, w, 6, rgbf({196, 150, 60}, k)); g.drawLine(x - w / 2, y - 5, x + w / 2 - 1, y - 5, rgbf({240, 205, 120}, k));
  for (int i = 0; i < 7; i++) { float u = fmodf(fmodf(i * 6 + a * 8, 42) + 42, 42); if (u < w - 1) g.drawLine(x - w / 2 + u, y - 4, x - w / 2 + u, y, rgbf({130, 96, 36}, k)); }
}
static void drawShrimp(float x, float y, float d, float k) {
  uint16_t c = rgbf({255, 140, 110}, k), cd = rgbf({220, 90, 80}, k);
  for (int i = 0; i < 4; i++) g.fillCircle(x + d * (3 - i * 2.2f), y + sinf(i * .55f) * 2.5f - 1 + i * .6f, 2.2f - i * .35f, i % 2 ? cd : c);
  g.fillTriangle(x - d * 5.5f, y + 1, x - d * 8, y - 1.5f, x - d * 8, y + 3.5f, cd);
  g.drawLine(x + d * 4, y - 1, x + d * 9, y - 5, c); g.drawLine(x + d * 4, y - 1, x + d * 8, y - 6, cd); g.drawPixel(x + d * 4, y - 2, rgb(20, 10, 10));
}
static void drawJar() {
  if (!jar.on) return;
  const Jar& J = jar; float k = J.fade, jt = J.y - JAR_H, l = J.x - JAR_W / 2.f, r = J.x + JAR_W / 2.f;
  if (!J.eaten) { float x, y, d; shrimpPos(x, y, d); drawShrimp(x, y, d, k); }
  // glass: a faint tint with bright edges and a highlight, so whatever is inside shows through
  g.fillRectA(l, jt, JAR_W, JAR_H, rgb(150, 220, 235), .13f * k);
  uint16_t gl = rgbf({170, 230, 240}, k), gs = rgbf({90, 150, 170}, k), hi = rgbf({230, 255, 255}, k);
  g.drawLine(l, jt, l, J.y - 3, gl); g.drawLine(r, jt, r, J.y - 3, gs); g.drawLine(l + 3, J.y, r - 3, J.y, gs);
  g.drawLine(l, J.y - 3, l + 3, J.y, gl); g.drawLine(r, J.y - 3, r - 3, J.y, gs);
  g.drawLine(l + 4, jt + 6, l + 4, J.y - 8, hi); g.drawLine(l + 7, jt + 8, l + 7, jt + 20, hi); g.drawLine(l + 2, jt, r - 2, jt, gl);
  if (J.lidOff) drawLid(J.lx, J.ly, 0, k); else drawLid(J.x, jt - J.lidUp, J.lidA, k);
}
static void drawRope() {
  if (!rope.on) return;
  const Rope& R = rope; float k = R.fade; uint16_t c = rgbf({206, 172, 112}, k), cd = rgbf({140, 108, 64}, k);
  float x0 = R.ax, y0 = R.ay, x1, y1, sag; bool hang = R.ph == RP_DROP || R.ph == RP_WAIT;
  if (hang) { x0 = x1 = R.x; y0 = -2; y1 = R.ey; sag = 0; }
  else { wolfMouth(x1, y1); x1 -= O.dir * 2; sag = R.ph == RP_PULL ? 3 : 12; }
  const int N = 18; float len = hypotf(x0 - x1, y0 - y1), px = x1, py = y1; bool vert = fabsf(x0 - x1) < fabsf(y0 - y1);
  const float OF[4] = {-1, 0, 1, 2}; uint16_t RC[4] = {rgbf({236, 206, 150}, k), c, c, cd};  // four pixels thick
  for (int i = 1; i <= N; i++) {
    float u = (float)i / N, x = x1 + (x0 - x1) * u, y = y1 + (y0 - y1) * u + sag * sinf(PI * u);
    for (int q = 0; q < 4; q++) { float ox = vert ? OF[q] : 0, oy = vert ? 0 : OF[q]; g.drawLine(px + ox, py + oy, x + ox, y + oy, RC[q]); }
    if (fmodf(fmodf(u * len + R.scroll, 11) + 11, 11) < len / N) g.fillRect(x - 1, y - 1, 3, 4, cd);
    px = x; py = y;
  }
  if (hang) g.fillCircle(x1, y1 + 1, 3.5f, c);
}
static void drawFlamingo(float x, float y, float s) {
  uint16_t p = rgb(255, 120, 170), pd = rgb(220, 80, 140);
  auto Q = [&](float dx, float dy, float& a, float& b) { a = x + dx * s; b = y + dy * s; };
  float a, b; Q(-8, -4, a, b); g.fillEllipse(a, b, 4 * s, 3 * s, pd); g.fillEllipse(x, y - 3 * s, 10 * s, 5 * s, p);
  static const float NECK[6][2] = {{6, -6}, {8, -9}, {9, -12}, {8, -15}, {6, -18}, {6, -21}};
  for (auto& n : NECK) { Q(n[0], n[1], a, b); g.fillCircle(a, b, 1.8f * s, p); }
  Q(8, -24, a, b); g.fillCircle(a, b, 3 * s, p);
  float b1, b2, b3, b4, b5, b6; Q(10, -25, b1, b2); Q(15, -22, b3, b4); Q(10, -22, b5, b6); g.fillTriangle(b1, b2, b3, b4, b5, b6, rgb(250, 240, 230));
  Q(13, -23, a, b); g.fillCircle(a, b, 1, rgb(30, 30, 30)); Q(8, -25, a, b); g.drawPixel(a, b, rgb(20, 20, 20));
}
static void drawPoolBack() {
  if (!pool.on) return;
  const PoolT& P = pool; float s = P.s, rx = 56 * s, ry = 8 * s, cy = GY - 10;
  g.fillEllipse(P.x, cy, rx + 4, ry + 3, rgb(130, 205, 245)); g.fillEllipse(P.x, cy, rx, ry, rgb(60, 150, 220));
  g.drawLine(P.x - rx * .5f, cy - ry * .3f, P.x - rx * .1f, cy - ry * .3f, rgb(170, 225, 255));
  g.drawLine(P.x + rx * .2f, cy + ry * .2f, P.x + rx * .5f, cy + ry * .2f, rgb(170, 225, 255));
  drawFlamingo(P.fx, cy + sinf(t * 2), s);
}
static void drawPoolFront() {
  if (!pool.on) return;
  const PoolT& P = pool; float s = P.s, rx = 56 * s + 4, h = 10 * s, cy = GY - 10;
  g.fillRect(P.x - rx, cy, rx * 2, h, rgb(90, 180, 235)); g.fillEllipse(P.x, cy + h, rx, 3 * s, rgb(70, 150, 210));
  for (float x = -rx + 6; x < rx - 4; x += 14) g.fillRect(P.x + x, cy + 1, 5, h - 1, rgb(240, 245, 255));
  g.drawLine(P.x - rx, cy, P.x + rx - 1, cy, rgb(180, 230, 255));
  for (int i = 0; i < P.nd; i++) { g.fillRect(P.d[i].x, P.d[i].y, 2, 2, rgb(190, 230, 255)); g.drawPixel(P.d[i].x, P.d[i].y, rgb(255, 255, 255)); }
}

void draw() {
  static bool init = false;
  if (!init) { ambientInit(); lightInit(); octoTablesInit(); desertInit(); init = true; }
  static float lastT = 0; float f = (t - lastT) * 30; lastT = t; stepMotes(f);
  g.n = 0; g.lift = uiLift(); reefNightStep(); g.dim = lights || moonOn() ? 1 : (wolfLike() ? .9f : .38f);
  g.fillScreen(0);
  if (!wolfLike()) for (auto& p : motes) g.drawPixel(p.x, p.y, rgbf({70, 110, 170}, p.b));
  if (isDragon()) drawDesert();
  else if (wolfLike()) drawPaintedForest();
  else drawReef();
  drawWeatherBack();
  for (int i = 0; i < food.n; i++) {
    Food& p = food[i]; float k = p.rest > 3 && !wolfLike() ? max(.2f, 1 - (p.rest - 3) / 3) : 1;
    if (isDragon()) drawCricket(p);
    else if (wolfLike()) drawMeat(p, k * (1 - .4f * nightK));
    else { g.fillCircle(p.x, p.y, 2, rgbf({255, 150, 70}, k)); g.drawPixel(p.x - 1, p.y - 1, rgbf({255, 220, 170}, k)); }
  }
  for (int i = 0; i < toys.n; i++) {
    Toy& b = toys[i];
    if (b.kind == T_FLY) drawFly(b);
    else if (b.kind == T_BALL) { if (!b.held) drawBall(b); }
    else { g.fillCircle(b.x, b.y, b.r, rgb(10, 50, 70)); g.drawCircle(b.x, b.y, b.r, rgb(120, 235, 255)); g.drawPixel(b.x - b.r * .4f, b.y - b.r * .4f, rgb(230, 255, 255)); }
  }
  if (!wolfLike()) for (int i = 0; i < nCrabs; i++) drawCrab(crabs[i]);
  if (isDragon()) { drawPoolBack(); drawDragon(); drawPoolFront(); }
  else if (wolfLike()) { drawSheetWolf(); drawRope(); for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_BALL && toys[i].held) drawBall(toys[i]); drawForeGrass(); }
  else {  // in front of the jar while working on it, behind the glass once inside
    bool jb = jar.on && jar.ph != JP_INSIDE && jar.ph != JP_SQUEEZE && jar.ph != JP_LEAVE;
    if (jb) drawJar(); drawOcto(); if (!jb) drawJar(); camoVeil();
  }
  for (int i = 0; i < ink.n; i++) g.fillCircle(ink[i].x, ink[i].y, ink[i].r, rgbf({70, 50, 120}, ink[i].l));
  for (int i = 0; i < bubbles.n; i++) drawBubble(bubbles[i]);
  if (moonOn()) { if (reefK > .003f) { g.moonGrade(reefK); drawMoon(reefK); } if (!lights) g.dim = .38f; }  // moonlight, then the rest dims as before
  // hearts fade by darkening, which reads as a fade on the black hologram art; on the bright screen art they just vanish
  for (int i = 0; i < hearts.n; i++) if (holo || hearts[i].l > .3f) heart(hearts[i].x, hearts[i].y, rgbf({255, 90, 160}, holo ? min(1.f, hearts[i].l * 1.4f) : 1));
  for (int i = 0; i < sparks.n; i++) { Spark& s = sparks[i]; uint16_t c = rgbf(s.c, s.l); g.drawPixel(s.x, s.y, c); g.drawPixel(s.x + 1, s.y, c); g.drawPixel(s.x, s.y + 1, c); }
  for (int i = 0; i < zs.n; i++) { Zz& z = zs[i]; float s = 4 + (1 - z.l) * 4; uint16_t c = rgbf({170, 180, 255}, z.l); g.drawLine(z.x, z.y, z.x + s, z.y, c); g.drawLine(z.x + s, z.y, z.x, z.y + s, c); g.drawLine(z.x, z.y + s, z.x + s, z.y + s, c); }
  if (isWolf() && O.mode == M_STARTLED) { uint16_t c = rgb(255, 90, 70); float bx = O.x + O.dir * 30, by = GY - 78 - O.jy; g.fillRect(bx, by, 2, 7, c); g.fillRect(bx, by + 9, 2, 2, c); }
  for (int i = 0; i < rainHearts.n; i++) heart(rainHearts[i].x, rainHearts[i].y, rgbf({255, 90.f + (i % 3) * 30, 150}, 1));
  drawWeatherFront();
  g.shiftUp();  // so the toolbar covers only the ground
  if (hudOn) drawHud();
  drawCaption();
  uiDraw();
}
