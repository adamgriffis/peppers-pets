// ---------- ant farm and ant ----------
// Included by draw.cpp. Ported from drawAntFarm() and drawAnt() in emulator/index.html.
extern bool antBedded();
static float SOILD[110][3], STONES[9][3];
static const float SPROUT[7][2] = {{14, 1}, {28, .8f}, {128, 1.1f}, {140, .7f}, {184, .9f}, {300, 1.2f}, {310, .8f}};
static bool antReady = false;
static void antInit() {
  for (auto& s : SOILD) { s[0] = rnd(0, W); s[1] = rnd(AY + 5, H); s[2] = rnd(0, 1); }
  for (auto& s : STONES) { s[0] = rnd(0, W); s[1] = rnd(AY + 16, H - 4); s[2] = rnd(2, 4.5f); }
  antReady = true;
}
// tunnel centre line: the ant walks on the floor (the path), so the tunnel sits a little above it
static Poly tunnelPoly(const P2* P, int n, float w) {
  Pt C[4]; float ws[4]; float o = w / 2 - 2;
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
static void drawAntFarm() {
  if (!antReady) antInit();
  struct Tn { const P2* P; int n; float w; } tunnels[3] = {{TUN_BED, 4, 26}, {TUN_STORE, 4, 26}, {TUN_SIDE, 3, 18}};
  static const float CH[2][4] = {{284, 198, 32, 15}, {42, 197, 34, 15}};
  if (!holo) {
    for (int i = 0; i < 8; i++) g.fillRect(0, i * 19, W, 19, rgbf(mix({150, 178, 172}, {208, 214, 196}, i / 7.f)));
    g.fillPolygon(poly({{40, 0}, {62, 0}, {22, AY}, {0, AY}}), rgb(196, 214, 208)); g.fillPolygon(poly({{78, 0}, {86, 0}, {46, AY}, {38, AY}}), rgb(190, 208, 200));  // glints on the glass
    g.fillRect(0, AY, W, H - AY, rgb(178, 134, 86));
    { Poly q; q.add(0, AY + 40); for (int i = 0; i < 9; i++) q.add(i * 40, AY + 36 + 5 * sinf(i * 1.3f)); q.add(W, AY + 38); q.add(W, AY + 60); q.add(0, AY + 62); g.fillPolygon(q, rgb(164, 120, 76)); }
    { Poly q; q.add(0, H); q.add(0, AY + 76); for (int i = 0; i < 9; i++) q.add(i * 40, AY + 74 + 4 * sinf(i * .9f + 1)); q.add(W, AY + 76); q.add(W, H); g.fillPolygon(q, rgb(150, 108, 68)); }
    for (auto& s : SOILD) g.drawPixel(s[0], s[1], s[2] < .5f ? rgb(126, 90, 56) : rgb(214, 178, 128));
    for (auto& s : STONES) { g.fillEllipse(s[0], s[1], s[2], s[2] * .7f, rgb(150, 140, 128)); g.drawPixel(s[0] - s[2] * .3f, s[1] - s[2] * .3f, rgb(206, 198, 186)); }
    for (auto& T : tunnels) g.fillPolygon(tunnelPoly(T.P, T.n, T.w), rgb(96, 66, 40));
    for (auto& c : CH) g.fillEllipse(c[0], c[1], c[2], c[3], rgb(96, 66, 40));
    for (auto& T : tunnels) plineP2(T.P, 1, T.n, rgb(124, 88, 54));
    for (auto& c : CH) g.drawLine(c[0] - c[2] + 6, c[1] + 12, c[0] + c[2] - 6, c[1] + 12, rgb(124, 88, 54));
    g.fillRect(0, AY - 1, W, 2, rgb(150, 108, 66));
    g.fillEllipse(TUN_BED[0].x, AY, 12, 3, rgb(110, 76, 46)); g.fillEllipse(TUN_STORE[0].x, AY, 12, 3, rgb(110, 76, 46));
  } else {
    for (auto& T : tunnels) g.fillPolygon(tunnelPoly(T.P, T.n, T.w), rgb(52, 30, 14));
    for (auto& c : CH) g.fillEllipse(c[0], c[1], c[2], c[3], rgb(52, 30, 14));
    for (auto& T : tunnels) plineP2(T.P, 1, T.n, rgb(200, 128, 60));
    for (auto& c : CH) g.drawLine(c[0] - c[2] + 6, c[1] + 12, c[0] + c[2] - 6, c[1] + 12, rgb(200, 128, 60));
    g.drawLine(0, AY, W, AY, rgb(230, 160, 80));
    for (auto& s : STONES) g.drawCircle(s[0], s[1], s[2] * .7f, rgb(90, 70, 60));
  }
  // the food store: crumbs and seeds piled on the chamber floor
  for (int i = 0; i < antStore; i++) { float x = 14 + (i % 5) * 6 + (i / 5) * 3, y = 207 - (i / 5) * 4; g.fillRect(x, y, 4, 3, i % 3 ? rgb(244, 236, 214) : rgb(196, 150, 84)); }
  // sprouts on the surface
  for (auto& sp : SPROUT) for (int j = 0; j < 3; j++) {
    float x = sp[0], a = -PI / 2 + (j - 1) * .35f + sinf(t * 1.1f + x + j) * .06f, l = (9 + j * 3) * sp[1];
    g.drawLine(x, AY, x + cosf(a) * l, AY + sinf(a) * l, j % 2 ? rgb(90, 170, 70) : rgb(130, 200, 90));
  }
  if (!holo) { g.fillRect(0, 0, 3, H, rgb(70, 140, 80)); g.fillRect(W - 3, 0, 3, H, rgb(70, 140, 80)); }  // the green plastic frame
}
static void drawCrumb(const Food& p) { g.fillRect(p.x - 2, p.y - 2, 4, 3, rgb(246, 238, 216)); g.drawPixel(p.x - 1, p.y - 2, rgb(255, 255, 255)); }
static void drawLeaf(float x, float y, float a, float s) {  // a leaf, centre x,y, pointing along angle a
  float c = cosf(a), sn = sinf(a);
  auto L = [&](float u, float v) { return Pt{x + (u * c - v * sn) * s, y + (u * sn + v * c) * s}; };
  Pt pts[8] = {L(-12, 0), L(-7, -5), L(0, -6.5f), L(8, -4.5f), L(13, 0), L(8, 4), L(0, 5.5f), L(-7, 4.5f)};
  g.fillPolygon(toPoly(pts, 8), rgb(86, 170, 66));
  Pt m0 = L(-14, 0), m1 = L(12, 0); g.drawLine(m0.x, m0.y, m1.x, m1.y, rgb(168, 222, 120));
  for (float u : {-6.f, 0.f, 6.f}) { Pt a0 = L(u, 0), a1 = L(u + 4, -3.5f), b1 = L(u + 4, 3.5f); g.drawLine(a0.x, a0.y, a1.x, a1.y, rgb(130, 200, 96)); g.drawLine(a0.x, a0.y, b1.x, b1.y, rgb(130, 200, 96)); }
}
static void drawSugar() {
  const SugarT& C = sugar; if (!C.on) return;
  float hs = 6 + max(0, C.n) * 3, k = C.ph == 2 ? max(0.f, 1 - C.k) : 1; if (k <= 0) return;
  g.fillRect(C.x - hs, C.y - hs * 2, hs * 2, hs * 2, rgbf({246, 244, 236}, k)); g.fillRect(C.x - hs, C.y - hs * 2, hs * 2, 2, rgbf({255, 255, 255}, k)); g.fillRect(C.x + hs - 3, C.y - hs * 2, 3, hs * 2, rgbf({214, 212, 206}, k));
  for (int i = 0; i < 5; i++) g.drawPixel(C.x - hs + 3 + i * hs * .4f, C.y - hs * 1.2f + (i % 2) * hs * .5f, rgbf({200, 198, 190}, k));
}
static const Pt AGAS[8] = {{-12, -11}, {-16, -14.5f}, {-23, -14.5f}, {-28.5f, -11}, {-29.5f, -6.5f}, {-25.5f, -3.5f}, {-18.5f, -3.5f}, {-13, -6.5f}};
static const Pt AMES[9] = {{-8, -10}, {-6, -13}, {-2, -15}, {3, -14.5f}, {6, -13}, {7, -10.5f}, {4, -8.5f}, {-3, -8}, {-7, -8.5f}};
static const Pt AHEAD[8] = {{8, -12}, {10, -16}, {15, -17.5f}, {20, -16}, {22.5f, -12}, {21, -8.5f}, {16, -7.5f}, {11, -8.5f}};
static void drawAnt() {
  const float K = 1.15f;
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
  float mo = st ? .5f : O.carry ? .12f : .05f * max(0.f, sinf(t * 3));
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
  if (O.carry == 1) g.fillRect(mth.x - 2, mth.y - 2, 5, 4, rgb(246, 238, 216));
  else if (O.carry == 2) g.fillRect(mth.x - 2.5f, mth.y - 2.5f, 5, 5, rgb(255, 255, 250));
  else if (O.carry == 3) { Pt lp = B(17, -38), s2 = B(24, -9); g.drawLine(s2.x, s2.y, lp.x, lp.y + 5, rgb(96, 150, 60)); drawLeaf(lp.x, lp.y, O.ang - .2f * ad + sinf(t * 3) * .08f, 1.7f); }
}
