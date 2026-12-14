// ---------- the fjord and Onyx ----------
// Included by draw.cpp. Ported from drawCove() and drawDrake() in emulator/index.html.
// Onyx is a 4x4 sprite sheet (art.drakeSheet, 96 px frames) drawn at 64 px with Gfx::pushRotateZoom,
// so he can bank, loop and barrel-roll in flight.
extern bool drakeBedded();
extern void drakeMouth(float& x, float& y);
#define DK_FS 64
static float ck = 0, cLast = 0;
static const Pt MTN_A[11] = {{0, 160}, {0, 118}, {22, 96}, {40, 104}, {66, 72}, {84, 86}, {100, 78}, {128, 108}, {150, 96}, {170, 112}, {170, 160}};
static const Pt MTN_B[9] = {{110, 160}, {140, 118}, {168, 82}, {186, 92}, {204, 66}, {226, 90}, {244, 84}, {262, 118}, {262, 160}};
static const Pt MTN2[11] = {{0, 160}, {0, 134}, {30, 124}, {58, 132}, {90, 118}, {124, 130}, {150, 122}, {190, 134}, {220, 124}, {262, 132}, {262, 160}};
static const Pt CLIFF[17] = {{226, 242}, {232, 204}, {240, 188}, {242, 168}, {248, 152}, {244, 140}, {250, 131}, {274, 130}, {272, 112}, {276, 96}, {270, 80}, {276, 64}, {270, 50}, {276, 43}, {294, 40}, {320, 38}, {320, 242}};
static const Pt CAVE[7] = {{276, 131}, {278, 114}, {286, 102}, {300, 98}, {312, 102}, {318, 112}, {320, 131}};
static const Pt ROOF[5] = {{0, 182}, {28, 131}, {62, 134}, {96, 131}, {124, 182}};
static float FJGL[16][4], TUFTS[14][2]; static bool coveReady = false;
struct Puff { float x, y, r, l; }; static Puff smoke[24]; static int nSmoke = 0;
static void coveInit() {
  for (auto& s : FJGL) { s[0] = rnd(0, 250); s[1] = rnd(164, 186); s[2] = rnd(5, 14); s[3] = rnd(0, TAU); }
  for (int i = 0; i < 14; i++) { TUFTS[i][0] = i * 24 + rnd(-6, 6); TUFTS[i][1] = GY + rnd(4, 22); }
  coveReady = true;
}
static void drawDrakeSprite();
static void drawTufts(float from, uint16_t c) { for (auto& tf : TUFTS) if (tf[0] > from) for (int j = 0; j < 3; j++) g.drawLine(tf[0] + j * 2, tf[1], tf[0] + j * 2 + (j - 1) * 2, tf[1] - 4 - (j % 2) * 2, c); }
static void drawLonghouse() {
  auto N = [&](Col a, Col b) { return rgbf(mix(a, b, ck)); };
  uint16_t wood = N({104, 72, 50}, {34, 26, 26}), dark = N({70, 46, 34}, {20, 16, 18}), roof = N({92, 84, 70}, {28, 28, 34}), rl = N({126, 114, 90}, {44, 44, 54}), turf = N({96, 124, 64}, {24, 40, 32});
  if (!holo) {
    g.fillRect(8, 178, 108, GY + 3 - 178, wood);
    for (int x = 12; x < 116; x += 7) g.drawLine(x, 180, x, GY + 2, dark);
    g.fillPolygon(toPoly(ROOF, 5), roof);
    for (int r = 1; r < 6; r++) { float k = r / 6.f, y0 = 131 + k * 51; g.drawLine(28 - k * 28, y0, 96 + k * 28, y0, rl); for (float x = 30 - k * 28 + (r % 2) * 4; x < 94 + k * 28; x += 8) g.drawLine(x, y0, x, y0 - 4, dark); }
    g.drawLine(28, 131, 62, 134, turf); g.drawLine(62, 134, 96, 131, turf); g.drawLine(28, 130, 62, 133, turf); g.drawLine(62, 133, 96, 130, turf);
    // crossed carved gable boards at both ends of the ridge
    for (float x : {28.f, 96.f}) for (float s : {-1.f, 1.f}) { g.drawLine(x - s * 5, 136, x + s * 6, 120, dark); g.drawLine(x - s * 5 + 1, 136, x + s * 6 + 1, 120, dark); g.fillCircle(x + s * 6, 119, 1.6f, dark); }
    // door, two round shields and a small window; warm light inside at night
    uint16_t lit = N({60, 40, 30}, {255, 170, 80});
    g.fillRect(54, 192, 16, GY + 2 - 192, dark); g.fillCircle(62, 192, 8, dark); g.fillRect(56, 194, 12, GY - 194, lit); g.fillCircle(62, 194, 6, lit);
    struct Sh { float x; Col c; } shields[2] = {{34, {170, 50, 40}}, {92, {40, 90, 150}}};
    for (auto& s : shields) { g.fillCircle(s.x, 197, 7, N(s.c, mix(s.c, {20, 20, 30}, .7f))); g.fillRect(s.x - 1, 190, 3, 15, N({220, 200, 150}, {60, 56, 50})); g.fillCircle(s.x, 197, 2, N({200, 190, 170}, {70, 70, 70})); }
    g.fillRect(100, 188, 7, 6, N({40, 30, 26}, {230, 150, 70}));
  } else {
    pline(ROOF, 5, N({150, 120, 90}, {110, 90, 80})); g.drawLine(8, 182, 8, GY, N({120, 90, 70}, {90, 70, 60})); g.drawLine(116, 182, 116, GY, N({120, 90, 70}, {90, 70, 60}));
    static const Pt DOOR[6] = {{54, GY}, {54, 192}, {58, 186}, {66, 186}, {70, 192}, {70, GY}}; pline(DOOR, 6, N({140, 110, 80}, {255, 170, 80}));
  }
  // smoke from the roof hole
  if (rnd(0, 1) < .06f && nSmoke < 24) smoke[nSmoke++] = {62 + rnd(-2, 2), 128, 2, 1};
  for (int i = nSmoke - 1; i >= 0; i--) {
    Puff& s = smoke[i]; s.y -= .25f; s.x += .12f + sinf(t + s.y * .1f) * .1f; s.r += .03f; s.l -= .004f;
    if (s.l <= 0) { smoke[i] = smoke[--nSmoke]; continue; }
    g.fillCircleA(s.x, s.y, s.r, holo ? rgb(120, 120, 150) : N({200, 196, 200}, {90, 94, 120}), .35f * s.l);
  }
}
static void drawCliff() {
  auto N = [&](Col a, Col b) { return rgbf(mix(a, b, ck)); };
  uint16_t cl = N({96, 84, 96}, {30, 28, 44}), clD = N({70, 60, 74}, {20, 20, 32}), clL = N({150, 128, 130}, {70, 76, 116});
  if (!holo) {
    g.fillPolygon(toPoly(CLIFF, 17), cl);
    static const float CR[6][4] = {{250, 160, 262, 176}, {236, 200, 252, 212}, {284, 150, 298, 170}, {282, 60, 296, 72}, {280, 80, 300, 88}, {246, 190, 270, 184}};
    for (auto& c : CR) g.drawLine(c[0], c[1], c[2], c[3], clD);
    pline(CLIFF + 1, 15, clL);
    g.fillPolygon(toPoly(CAVE, 7), N({24, 20, 30}, {6, 6, 12})); g.drawLine(250, 131, 320, 131, clL);
    for (float p : {300.f, 314.f}) { float h = p < 310 ? 20 : 26; g.fillTriangle(p - 7, 40, p + 7, 40, p, 40 - h, N({40, 60, 50}, {10, 16, 20})); g.fillRect(p - 1, 38, 2, 4, N({40, 30, 30}, {10, 10, 12})); }
    static const float GT[4][2] = {{256, 129}, {266, 129}, {282, 38}, {292, 37}};
    for (auto& q : GT) g.drawLine(q[0], q[1], q[0] + 2, q[1] - 4, N({120, 160, 80}, {40, 70, 60}));
  } else { pline(CLIFF + 1, 15, clL); pline(CAVE, 7, N({110, 140, 220}, {80, 110, 200})); g.drawLine(250, 131, 276, 131, clL); }
}
// the fjord at dusk (lights on) or at night: sky, mountains with snow, water, the meadow, the
// longhouse and the cliff with the cave. In the cube it becomes glowing edges on pure black.
static void drawCove() {
  if (!coveReady) coveInit();
  float dt = min(.1f, max(0.f, t - cLast)); cLast = t; ck += ((lights ? 0 : 1) - ck) * min(1.f, dt * 1.5f);
  auto N = [&](Col a, Col b) { return rgbf(mix(a, b, ck)); };
  if (!holo) for (int i = 0; i < 16; i++) { float k = i / 15.f; g.fillRect(0, i * 10, W, 10, N(mix({62, 70, 140}, {240, 160, 120}, powf(k, 1.6f)), mix({6, 8, 24}, {22, 28, 60}, k))); }
  if (ck > .05f) for (auto& s : STARS) if (s[1] < 120) g.drawPixel(s[0], s[1], rgbf({230, 236, 255}, ck * s[2] * (.6f + .4f * sinf(t * 2 + s[3]))));
  if (ck > .05f) { g.fillCircleA(196, 30, 14, rgb(200, 210, 255), .15f * ck); g.fillCircleA(196, 30, 9, rgb(244, 240, 224), .95f * ck); g.fillCircleA(193, 27, 2, rgb(206, 204, 190), .8f * ck); }
  else if (!holo) g.fillCircleA(150, 132, 22, rgb(255, 200, 140), .35f * (1 - ck));
  // mountains across the fjord, with snow on the peaks
  uint16_t m1 = N({92, 90, 130}, {22, 26, 50}), m2 = N({70, 70, 106}, {16, 20, 40}), sn = N({236, 220, 230}, {120, 130, 170});
  if (!holo) {
    struct M { const Pt* p; int n; } ms[2] = {{MTN_A, 11}, {MTN_B, 9}};
    for (auto& m : ms) {
      g.fillPolygon(toPoly(m.p, m.n), m1);
      for (int i = 1; i < m.n - 2; i++) {
        Pt a = m.p[i], pv = m.p[i - 1], nx = m.p[i + 1];
        if (a.y < pv.y && a.y < nx.y && a.y < 100) g.fillTriangle(a.x, a.y, a.x + (pv.x - a.x) * .3f, a.y + (pv.y - a.y) * .3f, a.x + (nx.x - a.x) * .3f, a.y + (nx.y - a.y) * .3f, sn);
      }
    }
    g.fillPolygon(toPoly(MTN2, 11), m2);
    g.fillRect(0, 158, W, 32, N({110, 100, 150}, {12, 16, 40})); g.drawLine(0, 158, W, 158, N({250, 200, 170}, {60, 70, 120}));
  } else { pline(MTN_A + 1, 9, N({90, 90, 150}, {60, 64, 120})); pline(MTN_B + 1, 7, N({90, 90, 150}, {60, 64, 120})); g.drawLine(0, 158, 240, 158, N({90, 90, 150}, {50, 60, 110})); }
  for (auto& s : FJGL) { float xx = fmodf(s[0] + t * 4, 250), k = .5f + .5f * sinf(t * 1.5f + s[3]); if (k > .35f) g.drawLine(xx, s[1], xx + s[2] * k, s[1], holo ? N({80, 100, 160}, {50, 70, 130}) : N({250, 200, 170}, {120, 140, 200})); }
  if (O.far) drawDrakeSprite();  // the air show, far out over the fjord: behind the meadow, the longhouse and the cliff
  // the meadow in front
  if (!holo) { g.fillRect(0, 188, W, H - 188, N({88, 120, 70}, {20, 34, 30})); g.drawLine(0, 188, W, 188, N({130, 160, 90}, {34, 50, 44})); g.fillRect(0, GY + 6, W, H - GY - 6, N({74, 104, 58}, {16, 28, 26})); }
  else g.drawLine(0, GY + 1, W, GY + 1, N({90, 150, 90}, {50, 90, 80}));
  drawTufts(-99, N({120, 160, 80}, {40, 70, 60}));
  drawLonghouse();
  drawCliff();
  // a grass bank in front of the cliff foot, so the meadow runs past it
  if (!holo) { g.fillRect(214, GY - 1, W - 214, H - GY + 1, N({74, 104, 58}, {16, 28, 26})); g.drawLine(214, GY - 1, W, GY - 1, N({110, 140, 80}, {30, 46, 40})); drawTufts(214, N({120, 160, 80}, {40, 70, 60})); }
}
static void drawFish(const Food& p) {  // a fish, spinning as it flies
  float c = cosf(p.ph), s = sinf(p.ph);
  auto P = [&](float u, float v) { return Pt{p.x + u * c - v * s, p.y + u * s + v * c}; };
  Pt t1 = P(-5, 0), t2 = P(-9, -3.5f), t3 = P(-9, 3.5f); g.fillTriangle(t1.x, t1.y, t2.x, t2.y, t3.x, t3.y, rgb(120, 160, 190));
  Poly b; for (int i = 0; i < 10; i++) { float q = i / 10.f * TAU; Pt r = P(cosf(q) * 6, sinf(q) * 3); b.add(r.x, r.y); } g.fillPolygon(b, rgb(170, 200, 220));
  Pt e = P(3.5f, -1); g.drawPixel(e.x, e.y, rgb(20, 20, 30));
}
static void drawSheep(float x, float y, bool held) {
  const Sheep& s = sheep; float d = s.dir;
  float leg = held ? sinf(t * 14) * 3 : s.st == 1 ? 0 : sinf(s.ph * (s.st == 2 ? 16 : 8)) * 2.5f;
  uint16_t wool = rgb(242, 240, 232), wd = rgb(200, 198, 192), face = rgb(38, 34, 40);
  static const float LEGS[4][2] = {{-6, 1}, {-3, -1}, {4, -1}, {7, 1}};
  for (auto& l : LEGS) g.fillRect(x + d * l[0] - 1, y - 8, 2.2f, 8 + (held ? 2 : 0) + l[1] * leg * .4f, face);
  g.fillEllipse(x, y - 12, 11, 7, wd);
  static const float PUFFS[7][3] = {{-7, -13, 5}, {-2, -16, 5.5f}, {4, -16, 5}, {8, -12, 4.5f}, {0, -10, 6}, {-6, -9, 4.5f}, {6, -9, 4.5f}};
  for (auto& p : PUFFS) g.fillCircle(x + d * p[0], y + p[1], p[2], wool);
  bool gr = s.st == 1 && !held; float hx = x + d * (gr ? 13 : 12), hy = y + (gr ? -6 : -16) + (held ? 3 : 0);
  g.fillEllipse(hx, hy, 3.6f, 4.6f, face); g.fillEllipse(hx - d * 3, hy - 3, 2.4f, 1.4f, face);
  g.fillCircle(hx - d, hy - 4, 2.4f, wool); g.drawPixel(hx + d * 1.5f, hy - 1, rgb(255, 255, 255));
}
static void drawLanterns() {
  if (!lanterns.on) return;
  for (auto& L : lanterns.L) {
    float x = L.x, y = L.y, k = L.k;
    if (k > 0) { g.fillCircleA(x, y, 22, rgb(255, 170, 80), .18f * k); g.fillCircleA(x, y, 12, rgb(255, 200, 120), .3f * k); }
    uint16_t c = rgbf(mix({200, 180, 150}, {255, 190, 100}, k)), cd = rgbf(mix({150, 120, 96}, {230, 130, 60}, k));
    g.fillRect(x - 6, y - 9, 12, 2, rgb(120, 70, 40)); g.fillEllipse(x, y, 8, 9, c); g.drawLine(x - 3, y - 8, x - 3, y + 8, cd); g.drawLine(x + 3, y - 8, x + 3, y + 8, cd); g.fillRect(x - 5, y + 8, 10, 2, rgb(120, 70, 40));
    if (k > 0) g.fillCircle(x, y + 3, 2, rgb(255, 250, 210));
  }
}
static void drawBolts() {
  for (int i = 0; i < nBolts; i++) {
    const Bolt& b = bolts[i]; float r = b.small ? 2.5f : 3.5f;
    for (int k = 0; k < b.ntr; k++) g.fillCircleA(b.tr[k][0], b.tr[k][1], r * (1 - k * .15f), rgb(90, 160, 255), .5f - k * .09f);
    g.fillCircleA(b.x, b.y, r * 2.4f, rgb(80, 150, 255), .35f); g.fillCircle(b.x, b.y, r, rgb(220, 240, 255));
  }
}
// sprite frame for the current state: row (0 walk, 1 sit, 2 fly, 3 sleep/breath/startled) and column
static const uint8_t DK_SIT[12] = {0, 0, 0, 1, 0, 0, 2, 2, 0, 0, 0, 1};
static void drakeFrame(int& r, int& c) {
  if (drakeBedded()) { r = 3; c = (int)(t / 1.2f) % 2; return; }
  if (O.mode == M_STARTLED) { r = 3; c = 3; return; }
  if (O.flying) { r = 2; if (O.dive) { c = 1; return; } float n = O.mode == M_SHOW || O.mode == M_SWOOP ? 12 : 9; c = O.hover && O.glow > .2f ? 1 : (int)(O.flap * n) % 4; return; }
  if (O.glow > .2f || O.gape > .2f) { r = 3; c = 2; return; }
  if (fabsf(O.vx) > .15f) { r = 0; c = (int)(O.walk / 1.2f) % 4; return; }
  r = 1;
  if (O.mode == M_EAT || O.joy > 0) c = 3; else if (O.stillT > .4f) c = DK_SIT[(int)(t / .5f) % 12]; else c = 0;
}
static void drawDrakeSprite() {
  if (!art.drakeSheet || O.away) return;
  int r, c; drakeFrame(r, c);
  const int fs = 96; float z = O.zoom * DK_FS / fs, d = O.dir;
  // the wings-down flying frame sits higher and further right in its cell than the others
  bool off = r == 2 && c == 2; float px = 48 + (off ? 12 : 0), py = 62 + (off ? -16 : 0);
  float ang = 0;
  if (O.flying) {
    if (O.acro || O.far) ang = d > 0 ? atan2f(O.vy, O.vx) : atan2f(-O.vy, -O.vx);
    else ang = clampf(d > 0 ? atan2f(O.vy, fabsf(O.vx) + .001f) : atan2f(-O.vy, fabsf(O.vx) + .001f), -.6f, O.dive ? 1.2f : .6f);
  }
  float zy = cosf(O.roll); if (fabsf(zy) < .12f) zy = zy < 0 ? -.12f : .12f;
  g.pushRotateZoom(art.drakeSheet + (r * 4 + c) * fs * fs, fs, O.x, O.fy - 31 * z, ang, d < 0 ? -z : z, z * zy, px, py);
}
static void drawDrake() {
  if (sheep.on && !sheep.held) drawSheep(sheep.x, GY, false);
  if (O.far || O.away) return;
  if (!O.flying && O.perch == 0 && !holo) g.fillEllipse(O.x, GY + 2, 18, 3, rgbf(mix({50, 70, 40}, {10, 16, 14}, ck)));
  if (O.mode == M_SWOOP && sheep.on && sheep.held) drawSheep(O.x - O.dir * 2, O.fy + 12 * O.zoom, true);  // a held sheep dangles under his claws
  if (holo) g.fillCircleA(O.x, O.fy - 24 * O.zoom, 30 * O.zoom, rgb(70, 110, 220), .18f);
  drawDrakeSprite();
  float mx, my; drakeMouth(mx, my);
  if (O.glow > .05f) { g.fillCircleA(mx, my, 4 + 7 * O.glow, rgb(80, 150, 255), .35f * O.glow); g.fillCircleA(mx, my, 2 + 2 * O.glow, rgb(220, 240, 255), .85f * O.glow); }
  if (O.acro && !holo) for (int i = 1; i < 4; i++) g.fillCircleA(O.x - O.vx * i * 1.2f, O.fy - 30 - O.vy * i * 1.2f, 6 - i, rgb(200, 210, 255), .12f);
}
