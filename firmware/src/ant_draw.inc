// ---------- ant farm and ant ----------
// Included by draw.cpp. Ported from drawAntFarm() and drawAnt() in emulator/index.html.
extern bool antBedded();
static float SOILD[160][3], STONES[12][3];
static const float SPROUT[6][2] = {{14, 1}, {28, .8f}, {176, .9f}, {188, 1.1f}, {270, .7f}, {314, 1}};
static float FUNG[14][3];
static const float BROOD[4][2] = {{44, 170}, {52, 172}, {60, 171}, {68, 170}};
static bool antReady = false;
static void antInit() {
  for (auto& s : SOILD) { s[0] = rnd(0, W); s[1] = rnd(AY + 5, H); s[2] = rnd(0, 1); }
  for (auto& s : STONES) { s[0] = rnd(0, W); s[1] = rnd(AY + 16, H - 4); s[2] = rnd(2, 4.5f); }
  for (int i = 0; i < 14; i++) { FUNG[i][0] = 166 + cosf(i * 2.4f) * (10 + i * 2.2f); FUNG[i][1] = 207 - fabsf(sinf(i * 1.7f)) * (4 + i * .9f); FUNG[i][2] = 4 + ((i * 7) % 4); }
  antReady = true;
}
// tunnel centre line: the ant walks on the floor (the path), so the tunnel sits a little above it
static Poly tunnelPoly(const P2* P, int n, float w) {
  Pt C[5]; float ws[5]; const float o = 4;
  for (int i = 0; i < n; i++) {
    ws[i] = i ? w : w - 6;
    if (!i) { float a = atan2f(P[1].y - P[0].y, P[1].x - P[0].x); C[0] = {P[0].x + cosf(a) * 12, P[0].y + sinf(a) * 12}; continue; }
    P2 a = P[i - 1], b = P[min(n - 1, i + 1)]; float nx = b.y - a.y, ny = -(b.x - a.x), l = hypotf(nx, ny); if (l == 0) l = 1; nx /= l; ny /= l;
    if (ny > 0) { nx = -nx; ny = -ny; }
    C[i] = {P[i].x + nx * o, P[i].y + ny * o};
  }
  return stroke(C, ws, n);
}
static void plineP2(const P2* P, int from, int n, uint16_t c) { for (int i = from + 1; i < n; i++) g.drawLine(P[i - 1].x, P[i - 1].y, P[i].x, P[i].y, c); }
static void drawLeaf(float x, float y, float a, float s, const Col* petal = nullptr);
// ant farm: a deep soil cross-section between two panes of glass, with a mound over the main
// entrance, a fungus garden, the nest chamber, a brood chamber with larvae, a refuse chamber and
// linking galleries. In the cube the soil is black and the tunnels glow.
static void drawAntFarm() {
  if (!antReady) antInit();
  struct Tn { const P2* P; int n; float w; } tunnels[7] = {{TUN_BED, 5, 18}, {TUN_STORE, 5, 18}};
  for (int i = 0; i < 5; i++) tunnels[2 + i] = {TUN_DECOR[i].p, TUN_DECOR[i].n, TUN_DECOR[i].w * .75f};
  uint16_t tc = holo ? rgb(52, 30, 14) : rgb(96, 66, 40), fl = holo ? rgb(200, 128, 60) : rgb(124, 88, 54);
  static const P2 MOUND[8] = {{86, AY + 1}, {100, AY - 8}, {114, AY - 14}, {124, AY - 10}, {132, AY - 10}, {144, AY - 14}, {160, AY - 6}, {172, AY + 1}};
  if (!holo) {
    for (int i = 0; i < 6; i++) g.fillRect(0, i * 19, W, 19, rgbf(mix({150, 178, 172}, {208, 214, 196}, i / 5.f)));
    g.fillPolygon(poly({{40, 0}, {62, 0}, {30, AY}, {8, AY}}), rgb(196, 214, 208)); g.fillPolygon(poly({{78, 0}, {86, 0}, {54, AY}, {46, AY}}), rgb(190, 208, 200));  // glints on the glass
    g.fillRect(0, AY, W, H - AY, rgb(178, 134, 86));
    { Poly q; q.add(0, AY + 44); for (int i = 0; i < 9; i++) q.add(i * 40, AY + 40 + 5 * sinf(i * 1.3f)); q.add(W, AY + 42); q.add(W, AY + 66); q.add(0, AY + 68); g.fillPolygon(q, rgb(164, 120, 76)); }
    { Poly q; q.add(0, H); q.add(0, AY + 98); for (int i = 0; i < 9; i++) q.add(i * 40, AY + 96 + 4 * sinf(i * .9f + 1)); q.add(W, AY + 98); q.add(W, H); g.fillPolygon(q, rgb(150, 108, 68)); }
    for (auto& s : SOILD) g.drawPixel(s[0], s[1], s[2] < .5f ? rgb(126, 90, 56) : rgb(214, 178, 128));
    for (auto& s : STONES) { g.fillEllipse(s[0], s[1], s[2], s[2] * .7f, rgb(150, 140, 128)); g.drawPixel(s[0] - s[2] * .3f, s[1] - s[2] * .3f, rgb(206, 198, 186)); }
    { Poly q; for (auto& m : MOUND) q.add(m.x, m.y); g.fillPolygon(q, rgb(170, 124, 78)); }  // the mound of excavated soil over the main entrance
    for (int i = 0; i < 14; i++) g.drawPixel(96 + i * 5, AY - 3 - ((i * 7) % 9), rgb(206, 170, 120));
  } else plineP2(MOUND, 0, 8, rgb(200, 140, 70));
  for (auto& T : tunnels) g.fillPolygon(tunnelPoly(T.P, T.n, T.w), tc);
  for (auto& c : CHAMBERS) g.fillEllipse(c[0], c[1], c[2], c[3], tc);
  for (auto& T : tunnels) plineP2(T.P, 1, T.n, fl);
  for (auto& c : CHAMBERS) g.drawLine(c[0] - c[2] + 6, c[1] + c[3] - 3, c[0] + c[2] - 6, c[1] + c[3] - 3, fl);
  if (!holo) { g.fillRect(0, AY - 1, W, 2, rgb(150, 108, 66)); g.fillEllipse(TUN_BED[0].x, AY, 12, 3, rgb(110, 76, 46)); g.fillEllipse(TUN_STORE[0].x, AY, 12, 3, rgb(110, 76, 46)); }
  else { g.drawLine(0, AY, W, AY, rgb(230, 160, 80)); for (auto& s : STONES) g.drawCircle(s[0], s[1], s[2] * .7f, rgb(90, 70, 60)); }
  // the fungus garden: a spongy pale mass flecked with leaf bits, bigger the more leaves it has been fed
  for (int i = 0; i < antStore; i++) { g.fillCircle(FUNG[i][0], FUNG[i][1], FUNG[i][2], rgb(222, 214, 188)); g.drawPixel(FUNG[i][0] - 1, FUNG[i][1] - 1, rgb(246, 242, 228)); }
  for (int i = 0; i < antStore; i++) { g.drawPixel(FUNG[i][0] + 2, FUNG[i][1] + 1, rgb(120, 170, 80)); if (i % 2) g.drawPixel(FUNG[i][0] - 2, FUNG[i][1] + 2, rgb(160, 150, 120)); }
  // larvae in the brood chamber, and a little refuse heap
  for (auto& b : BROOD) { g.fillEllipse(b[0], b[1], 3.5f, 2.4f, rgb(244, 240, 226)); g.drawPixel(b[0] - 1, b[1] - 1, rgb(255, 255, 250)); }
  for (int i = 0; i < 5; i++) g.fillRect(36 + i * 4, 226 - (i % 2) * 2, 3, 2, rgb(120, 100, 70));
  // the plant the ant harvests, and sprouts
  { float x = PLANT_X, h = PLANT_H, sw = sinf(t * 1.1f) * 1.5f; g.drawLine(x, AY, x + sw, AY - h, rgb(90, 140, 60)); g.drawLine(x + 1, AY, x + 1 + sw, AY - h, rgb(90, 140, 60));
    for (int j = 0; j < 5; j++) { float y = AY - 10 - j * 8, s = j % 2 ? 1 : -1; drawLeaf(x + sw * (j / 5.f) + s * 9, y, s * .5f + (s < 0 ? PI : 0), .75f); } }
  for (auto& sp : SPROUT) for (int j = 0; j < 3; j++) {
    float x = sp[0], a = -PI / 2 + (j - 1) * .35f + sinf(t * 1.1f + x + j) * .06f, l = (9 + j * 3) * sp[1];
    g.drawLine(x, AY, x + cosf(a) * l, AY + sinf(a) * l, j % 2 ? rgb(90, 170, 70) : rgb(130, 200, 90));
  }
  if (!holo) { g.fillRect(0, 0, 3, H, rgb(70, 140, 80)); g.fillRect(W - 3, 0, 3, H, rgb(70, 140, 80)); }  // the green plastic frame
}
static void drawCrumb(const Food& p) { drawLeaf(p.x, p.y - 2, .15f + sinf(p.ph) * .3f, .6f); }  // a leaf on the ground (Feed)
static void drawLeaf(float x, float y, float a, float s, const Col* petal) {  // a leaf (or a petal), centre x,y, pointing along angle a
  float c = cosf(a), sn = sinf(a);
  auto L = [&](float u, float v) { return Pt{x + (u * c - v * sn) * s, y + (u * sn + v * c) * s}; };
  Pt pts[8] = {L(-12, 0), L(-7, -5), L(0, -6.5f), L(8, -4.5f), L(13, 0), L(8, 4), L(0, 5.5f), L(-7, 4.5f)};
  g.fillPolygon(toPoly(pts, 8), petal ? rgbf(*petal) : rgb(86, 170, 66));
  Pt m0 = L(-14, 0), m1 = L(12, 0); g.drawLine(m0.x, m0.y, m1.x, m1.y, petal ? rgb(255, 220, 236) : rgb(168, 222, 120));
  if (!petal) for (float u : {-6.f, 0.f, 6.f}) { Pt a0 = L(u, 0), a1 = L(u + 4, -3.5f), b1 = L(u + 4, 3.5f); g.drawLine(a0.x, a0.y, a1.x, a1.y, rgb(130, 200, 96)); g.drawLine(a0.x, a0.y, b1.x, b1.y, rgb(130, 200, 96)); }
}
static const Col PETAL{255, 150, 200};
static void drawSugar() {  // the sprig: a twig with its remaining leaves
  const SugarT& C = sugar; if (!C.on) return;
  float k = C.ph == 2 ? max(0.f, 1 - C.k) : 1; if (k <= 0) return;
  g.drawLine(C.x - 22, C.y - 2, C.x + 22, C.y - 6, rgb(110, 80, 50)); g.drawLine(C.x - 22, C.y - 1, C.x + 22, C.y - 5, rgb(110, 80, 50));
  for (int i = 0; i < max(0, C.n); i++) drawLeaf(C.x - 14 + i * 14, C.y - 12 - (i % 2) * 3, -1.2f + i * .9f, .9f);
}
static const Pt AGAS[8] = {{-12, -11}, {-16, -14.5f}, {-23, -14.5f}, {-28.5f, -11}, {-29.5f, -6.5f}, {-25.5f, -3.5f}, {-18.5f, -3.5f}, {-13, -6.5f}};
static const Pt AMES[9] = {{-8, -10}, {-6, -13}, {-2, -15}, {3, -14.5f}, {6, -13}, {7, -10.5f}, {4, -8.5f}, {-3, -8}, {-7, -8.5f}};
static const Pt AHEAD[8] = {{8, -12}, {10, -16}, {15, -17.5f}, {20, -16}, {22.5f, -12}, {21, -8.5f}, {16, -7.5f}, {11, -8.5f}};
static void drawAnt() {
  const float K = ASC;
  bool sl = antBedded(), st = O.mode == M_STARTLED && !O.ug, gr = O.mode == M_GROOM;
  float ca = cosf(O.ang), sa = sinf(O.ang), ad = O.ad, x0 = O.ax, y0 = O.ay;
  float q = O.rear * .38f, cq = cosf(q), sq = sinf(q), sink = sl ? 3 : 0; const float PVx = -17, PVy = -5;
  auto W2 = [&](float x, float y) { return Pt{x0 + (ca * x - ad * sa * y) * K, y0 + (sa * x + ad * ca * y) * K}; };
  auto B = [&](float x, float y) { y += sink; float u = x - PVx, v = y - PVy; return W2(PVx + u * cq + v * sq, PVy - u * sq + v * cq); };
  auto BP = [&](const Pt* c, int m) { Poly p = spl(c, m); for (int i = 0; i < p.n; i++) { Pt r = B(p.x[i], p.y[i]); p.x[i] = r.x; p.y[i] = r.y; } return p; };
  uint16_t C = holo ? rgb(236, 98, 52) : rgb(178, 66, 36), Cg = holo ? rgb(190, 66, 40) : rgb(128, 42, 26), far = holo ? rgb(150, 56, 32) : rgb(104, 38, 22), oc = rgb(44, 14, 8), hi = rgb(242, 158, 112), eye = rgb(30, 14, 12);
  uint16_t LC = holo ? rgb(214, 84, 46) : rgb(156, 58, 32), AC = holo ? rgb(220, 88, 50) : rgb(160, 60, 34);  // brighter in the cube, where dark colours fade
  float upx = ad * sa, upy = -ad * ca, fwx = ca, fwy = sa;
  float mv = O.ug ? (O.tripPh == 2 ? 0 : 1) : min(1.f, fabsf(O.vx) / .8f), ph = O.walk;
  static const float HIPS[3] = {3, -1, -5}, REST[3] = {15, 1, -16};
  auto leg = [&](int i, float side) {
    float phz = ph + (i == 1 ? PI : 0) + (side < 0 ? PI : 0);
    float fx = REST[i] + (side < 0 ? 2 : 0) + sinf(phz) * 5 * mv, fy = -max(0.f, cosf(phz)) * 3 * mv - (side < 0 ? 1 : 0);
    if (sl) { fx = HIPS[i] + (REST[i] - HIPS[i]) * .6f; fy = 0; }
    Pt hp = B(HIPS[i], -9), ft = W2(fx, fy);
    if (i == 0 && (st || (gr && side > 0))) ft = gr ? B(19 + sinf(t * 9) * 2, -17 + cosf(t * 9) * 1.5f) : B(22, -21 + sinf(t * 12 + side) * 1.5f);
    float kh = (i == 1 ? 7 : 6) * K, kf = i == 0 ? 2 : i == 2 ? -3 : 0;
    Pt m{(hp.x + ft.x) / 2 + upx * kh + fwx * kf * K, (hp.y + ft.y) / 2 + upy * kh + fwy * kf * K};
    float td = i == 2 ? -1 : 1; Pt toe{ft.x + fwx * td * 3 * K, ft.y + fwy * td * 3 * K};
    Pt pts[4] = {hp, m, ft, toe}; float ws[4] = {2.8f * K, 2.2f * K, 1.6f * K, 1};
    return stroke(pts, ws, 4);
  };
  auto antenna = [&](float side, Pt& tip) {
    float sw = sinf(t * 2.3f + (side < 0 ? 1.7f : 0)) * .35f + (O.ug ? .5f : 0) + (sl ? 1.1f : 0) + (gr && side > 0 ? sinf(t * 9) * .3f : 0);
    float a1 = -1.05f + sw * .4f, a2 = a1 + 1.7f + sw * .5f;
    float e1x = 18 + cosf(a1) * 8, e1y = -16.5f + sinf(a1) * 8;
    Pt pts[3] = {B(18, -16.5f), B(e1x, e1y), B(e1x + cosf(a2) * 12, e1y + sinf(a2) * 12)}; tip = pts[2];
    float ws[3] = {1.8f * K, 1.5f * K, 1.4f * K}; return stroke(pts, ws, 3);
  };
  Pt tip; Poly fa = antenna(-1, tip); g.fillPolygon(fa, far); g.fillCircle(tip.x, tip.y, 1.3f * K, far);
  for (int i = 0; i < 3; i++) g.fillPolygon(leg(i, -1), far);
  { Pt c = B(-10, -10); g.fillCircle(c.x, c.y, 2.4f * K, oc); }
  { Poly ps[3] = {BP(AGAS, 8), BP(AMES, 9), BP(AHEAD, 8)}; uint16_t cs[3] = {Cg, C, C}; group(ps, cs, 3, oc); }
  { Pt c = B(-10, -10), a = B(-11.2f, -10), b = B(-8.8f, -10), s = B(-10.3f, -14); g.fillCircle(c.x, c.y, 1.9f * K, C); g.fillTriangle(a.x, a.y, b.x, b.y, s.x, s.y, C); }  // petiole node and its scale
  { Pt c = B(7.6f, -11); g.fillCircle(c.x, c.y, 2 * K, C); }
  for (float u : {-17.f, -22.5f}) { Pt a = B(u, -14.4f), b = B(u - 1.5f, -3.8f); g.drawLine(a.x, a.y, b.x, b.y, rgb(158, 58, 36)); }  // bands on the gaster
  { Pt h = B(-21, -12.3f); g.fillEllipse(h.x, h.y, 3 * K, 1.2f * K, rgb(178, 84, 58)); Pt h2 = B(0, -13.6f); g.drawLine(h2.x - 3, h2.y, h2.x + 3, h2.y, hi); }
  // mandibles: they open wide when the ant is cross
  float mo = st ? .5f : O.chew || O.nib > 0 ? .25f * fabsf(sinf(t * 12)) : O.carry ? .12f : .05f * max(0.f, sinf(t * 3));
  for (int k = 0; k < 2; k++) {
    float dy = k ? 0 : -.6f, s = k ? 1 : -1, cm = cosf(s * mo), sm = sinf(s * mo);
    auto r = [&](float x, float y) { float u = x - 21, v = y - 10.5f; return B(21 + u * cm - v * sm, -10.5f + u * sm + v * cm); };
    Pt a = r(20.5f, -11.4f + dy), b = r(21.5f, -8.6f + dy), c = r(27.5f, -7.2f + dy); g.fillTriangle(a.x, a.y, b.x, b.y, c.x, c.y, k ? rgb(150, 52, 30) : far);
  }
  Pt e = B(16.5f, -14.2f);
  if (sl) g.drawLine(e.x - 2, e.y, e.x + 2, e.y + .5f, oc);
  else { g.fillEllipse(e.x, e.y, 2.6f * K, 2.1f * K, eye); g.drawPixel(e.x - 1, e.y - 1, rgb(150, 130, 120)); }
  for (int i = 0; i < 3; i++) { Poly L = leg(i, 1); group(&L, &LC, 1, oc); }
  Poly na = antenna(1, tip); g.fillPolygon(na, AC); g.fillCircle(tip.x, tip.y, 1.4f * K, AC);
  Pt mth = B(27, -7.5f), ctr = B(0, -11); O.cx = ctr.x; O.cy = ctr.y;
  (void)mth;
  // leafcutters carry their piece of leaf upright over the head, gripped in the jaws
  if (O.carry >= 1 && O.carry <= 3) { Pt lp = B(14, -30), s2 = B(24, -9); g.drawLine(s2.x, s2.y, lp.x, lp.y + 6, rgb(96, 150, 60)); drawLeaf(lp.x, lp.y, O.ang - ad * 1.1f + sinf(t * 3) * .06f, 1.05f); }
  else if (O.carry == 4) { Pt lp = B(17, -36), s2 = B(24, -9); g.drawLine(s2.x, s2.y, lp.x, lp.y + 5, rgb(230, 120, 170)); drawLeaf(lp.x, lp.y, O.ang - .2f * ad + sinf(t * 3) * .08f, 1.4f, &PETAL); }
}
