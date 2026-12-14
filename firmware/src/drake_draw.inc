// ---------- sea cove and black dragon ----------
// Included by draw.cpp. Ported from drawCove() and drawDrake() in emulator/index.html.
extern bool drakeBedded();
static float ck = 0, cLast = 0;
static const Pt STACK_A[7] = {{14, 190}, {18, 164}, {26, 150}, {36, 146}, {44, 156}, {48, 176}, {52, 190}};
static const Pt STACK_B[5] = {{70, 190}, {74, 176}, {80, 171}, {87, 177}, {90, 190}};
static const Pt CLIFF[9] = {{226, GY + 2}, {232, 176}, {240, 136}, {250, 104}, {264, 80}, {282, 68}, {304, 64}, {324, 68}, {324, GY + 2}};
static const Pt CAVE[7] = {{244, GY + 1}, {248, 190}, {258, 170}, {276, 160}, {296, 164}, {310, 182}, {314, GY + 1}};
static float SEAGL[22][4], SHORE[12][3]; static bool coveReady = false;
static void coveInit() {
  for (auto& s : SEAGL) { s[0] = rnd(0, W); s[1] = rnd(154, GY - 6); s[2] = rnd(6, 18); s[3] = rnd(0, TAU); }
  for (int i = 0; i < 12; i++) { SHORE[i][0] = i * 28 + rnd(-6, 6); SHORE[i][1] = GY + rnd(6, 20); SHORE[i][2] = rnd(5, 10); }
  coveReady = true;
}
static void drawCove() {
  if (!coveReady) coveInit();
  float dt = min(.1f, max(0.f, t - cLast)); cLast = t; ck += ((lights ? 0 : 1) - ck) * min(1.f, dt * 1.5f);
  auto N = [&](Col a, Col b) { return rgbf(mix(a, b, ck)); };
  if (!holo) {
    for (int i = 0; i < 15; i++) { float k = i / 14.f; g.fillRect(0, i * 10, W, 10, N(mix({58, 64, 128}, {236, 150, 118}, powf(k, 1.5f)), mix({6, 8, 24}, {26, 30, 62}, k))); }
    if (ck < .95f) g.fillCircleA(150, 150, 30, rgb(255, 190, 120), .3f * (1 - ck));
  }
  if (ck > .05f) for (auto& s : STARS) if (s[1] < 140) g.drawPixel(s[0], s[1], rgbf({230, 236, 255}, ck * s[2] * (.6f + .4f * sinf(t * 2 + s[3]))));
  if (ck > .05f) { g.fillCircleA(62, 38, 14, rgb(200, 210, 255), .15f * ck); g.fillCircleA(62, 38, 9, rgb(244, 240, 224), .95f * ck); g.fillCircleA(59, 35, 2, rgb(206, 204, 190), .8f * ck); }
  uint16_t gl = N({250, 190, 150}, {150, 170, 230});
  if (!holo) { g.fillRect(0, 150, W, GY - 150, N({70, 74, 130}, {12, 16, 40})); g.fillRect(0, 176, W, GY - 176, N({36, 42, 84}, {8, 10, 28})); g.drawLine(0, 150, W, 150, N({250, 200, 160}, {60, 70, 120})); }
  else g.drawLine(0, 150, W, 150, N({120, 100, 160}, {60, 70, 130}));
  for (auto& s : SEAGL) { float xx = fmodf(s[0] + t * 6, W + 20) - 10, k = .5f + .5f * sinf(t * 1.5f + s[3]); if (k > .3f) g.drawLine(xx, s[1], xx + s[2] * k, s[1], holo ? N({90, 110, 170}, {60, 80, 140}) : gl); }
  uint16_t st = N({44, 40, 62}, {14, 14, 28}), cl = N({74, 64, 78}, {24, 22, 36}), clL = N({140, 116, 120}, {70, 76, 116});
  if (!holo) {
    g.fillPolygon(toPoly(STACK_A, 7), st); g.fillPolygon(toPoly(STACK_B, 5), st);
    g.fillPolygon(toPoly(CLIFF, 9), cl); g.drawLine(240, 140, 300, 128, N({60, 52, 66}, {18, 16, 28})); g.drawLine(236, 160, 320, 150, N({60, 52, 66}, {18, 16, 28})); pline(CLIFF + 1, 7, clL);
    g.fillPolygon(toPoly(CAVE, 7), N({20, 18, 28}, {8, 8, 14}));
    static const float PINE[3][2] = {{272, 22}, {290, 28}, {310, 20}};
    for (auto& p : PINE) { float x = p[0]; g.fillTriangle(x - 7, 72, x + 7, 72, x, 72 - p[1], N({30, 40, 40}, {10, 14, 18})); g.fillRect(x - 1, 70, 2, 4, N({30, 26, 26}, {10, 10, 12})); }
    g.fillRect(0, GY - 2, W, H - GY + 2, N({66, 60, 66}, {22, 20, 30}));
    for (auto& s : SHORE) { float x = s[0], y = s[1], r = s[2]; g.fillEllipse(x, y, r, r * .55f, N({90, 84, 90}, {30, 28, 40})); g.drawLine(x - r * .6f, y - r * .4f, x + r * .2f, y - r * .5f, N({130, 124, 128}, {50, 50, 68})); }
  } else {
    pline(STACK_A + 1, 5, N({90, 80, 130}, {60, 60, 120})); pline(STACK_B + 1, 3, N({90, 80, 130}, {60, 60, 120}));
    pline(CLIFF + 1, 7, clL); pline(CAVE, 7, N({110, 140, 220}, {80, 110, 200}));
    g.drawLine(0, GY + 1, W, GY + 1, N({120, 110, 150}, {70, 80, 130}));
    for (auto& s : SHORE) { float x = s[0], y = s[1], r = s[2]; g.drawLine(x - r * .6f, y - r * .4f, x + r * .4f, y - r * .5f, N({80, 76, 100}, {46, 50, 80})); }
  }
  static const float GR[3][2] = {{8, 1}, {120, .8f}, {190, 1.1f}};
  for (auto& gq : GR) for (int j = 0; j < 5; j++) { float x = gq[0], a = -PI / 2 + (j - 2) * .3f + sinf(t * 1.3f + x + j) * .08f, l = (10 + (j % 3) * 3) * gq[1]; g.drawLine(x, GY + 3, x + cosf(a) * l, GY + 3 + sinf(a) * l, N({90, 130, 80}, {40, 60, 60})); }
}
static void drawFish(const Food& p) {
  float d = cosf(p.ph) > 0 ? 1 : -1, x = p.x, y = p.y;
  g.fillTriangle(x - d * 5, y, x - d * 9, y - 3.5f, x - d * 9, y + 3.5f, rgb(120, 160, 190)); g.fillEllipse(x, y, 6, 3, rgb(170, 200, 220));
  g.drawLine(x - d * 3, y + 1, x + d * 4, y + 1, rgb(230, 240, 250)); g.drawPixel(x + d * 3.5f, y - 1, rgb(20, 20, 30));
}
static void drawBalloon(const Toy& b) {
  for (int i = 0; i < 5; i++) g.drawLine(b.x + sinf(i + t * 3) * 1.5f * (i > 0), b.y + b.r + i * 3, b.x + sinf(i + 1 + t * 3) * 1.5f, b.y + b.r + i * 3 + 3, rgb(220, 220, 220));
  uint16_t c = rgbf(b.c);
  g.fillEllipse(b.x, b.y, b.r, b.r * 1.2f, c); g.fillTriangle(b.x - 2, b.y + b.r * 1.2f + 2, b.x + 2, b.y + b.r * 1.2f + 2, b.x, b.y + b.r * 1.2f - 1, c);
  g.fillEllipse(b.x - b.r * .35f, b.y - b.r * .45f, 1.6f, 2.6f, rgb(255, 236, 236));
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
static const Pt DK_TORSO[11] = {{-24, -31}, {-10, -35}, {6, -36}, {17, -34}, {23, -28}, {21, -20}, {11, -17}, {-3, -18}, {-17, -18}, {-27, -21}, {-31, -26}};
static const Pt DK_HEAD[11] = {{-6, -4}, {-3, -10}, {4, -12.5f}, {11, -11}, {16, -7}, {20, -3}, {21.5f, 1}, {19, 3.5f}, {11, 4}, {3, 4.5f}, {-4, 3.5f}};
static const Pt DK_JAW[8] = {{-2, 3}, {3, 4.5f}, {11, 4}, {19, 3.5f}, {17, 6}, {10, 7.5f}, {2, 7}, {-3, 5.5f}};
static const Pt DK_FIN[2][5] = {{{-3, -8}, {-12, -13}, {-22, -15}, {-12, -8.5f}, {-4, -3}}, {{-4, -1}, {-12, -1.5f}, {-19, 1}, {-11, 2.5f}, {-4, 3}}};
// wing outline: shoulder, wrist, then finger tips with scalloped membrane between, back to the body
static const Pt WSPREAD[9] = {{0, 0}, {-4, -38}, {-42, -66}, {-42, -42}, {-68, -44}, {-52, -23}, {-64, -12}, {-40, -7}, {-22, 0}};
static const Pt WFOLD[9] = {{0, 0}, {-6, -7}, {-32, -4}, {-26, -2}, {-38, 0}, {-30, 1}, {-40, 3}, {-24, 1}, {-12, 1}};
static void drawDrake() {
  const float K = 1.1f, HK = K * 1.25f;
  float d = O.dir; bool sl = drakeBedded(), st = O.mode == M_STARTLED, fl = O.flying;
  float sit = fl || sl ? 0 : O.sitK, fk = O.fk, lie = sl ? 1 : 0;
  Col pB, pFar, pBel, pMem, pMemF, pBone, pSh, pOc;
  if (holo) { pB = {56, 64, 94}; pFar = {36, 42, 66}; pBel = {72, 80, 110}; pMem = {44, 52, 84}; pMemF = {30, 36, 60}; pBone = {110, 140, 200}; pSh = {150, 180, 240}; pOc = {90, 150, 240}; }
  else { pB = {42, 44, 58}; pFar = {26, 28, 38}; pBel = {58, 60, 76}; pMem = {54, 56, 78}; pMemF = {34, 36, 50}; pBone = {78, 82, 106}; pSh = {104, 112, 146}; pOc = {6, 6, 12}; }
  uint16_t C = rgbf(pB), far = rgbf(pFar), oc = rgbf(pOc), bel = rgbf(pBel);
  float q = fl ? clampf(O.va * .12f, -.35f, .35f) : sit * .22f, cq = cosf(q), sq = sinf(q), PVx = fl ? 0 : -22, PVy = fl ? -26 : -14, oy = GY - O.jy, br = sinf(t * 2) * .4f;
  auto W2 = [&](float x, float y) { return Pt{O.x + d * x * K, oy + y * K}; };
  auto P = [&](float x, float y) { y += lie * 12 + (x > -24 && x < 24 ? br : 0); float u = x - PVx, v = y - PVy; return W2(PVx + u * cq + v * sq, PVy - u * sq + v * cq); };
  if (!holo) g.fillEllipse(O.x, GY + 2, (34 - min(O.jy, 120.f) * .15f) * K, 3, rgbf(mix({40, 36, 44}, {12, 12, 18}, ck)));
  // wings: spread when flying (flapping), half raised when cross, folded along the back otherwise
  float v = st ? 1 : .2f + .8f * sinf(O.flap);
  auto wing = [&](bool isFar, Pt* w) {
    float s0x = isFar ? 13 : 10, s0y = isFar ? -37 : -34, sc = isFar ? .85f : 1;
    for (int i = 0; i < 9; i++) { Pt F = WFOLD[i]; float x = F.x + (WSPREAD[i].x * sc - F.x) * fk, y = F.y + (WSPREAD[i].y * sc * v - F.y) * fk; w[i] = P(s0x + x, s0y + y); }
  };
  auto wbones = [&](const Pt* w, uint16_t c) { for (int j : {2, 4, 6}) g.drawLine(w[1].x, w[1].y, w[j].x, w[j].y, c); g.drawLine(w[0].x, w[0].y, w[1].x, w[1].y, c); };
  Pt fw[9]; wing(true, fw); g.fillPolygon(toPoly(fw, 9), rgbf(pMemF)); if (fk > .2f) wbones(fw, far);
  // legs
  float mv = fl ? 0 : min(1.f, fabsf(O.vx) / 1.1f), ph = O.walk;
  auto lift = [&](float p) { return max(0.f, -cosf(p)) * 4 * mv; };
  auto fLeg = [&](float phz, bool isFar) {
    float o = isFar ? -3 : 0; Pt S0 = P(16 + o, -24), F;
    if (fl) F = P(8 + o, -12); else if (lie) F = W2(34 + o, -1); else if (sit > .3f) F = W2(20 + o, 0); else F = W2(18 + o + sinf(phz) * 7 * mv, -lift(phz));
    Pt pts[4] = {S0, {(S0.x + F.x) / 2 - d * 2 * K, (S0.y + F.y) / 2}, F, {F.x + d * 4.5f * K, F.y}};
    float ws[4] = {9 * K, 6.5f * K, 4.6f * K, 4.6f * K}; return stroke(pts, ws, 4);
  };
  auto hLeg = [&](float phz, bool isFar) {
    float o = isFar ? -3 : 0; Pt H0 = P(-20 + o, -25), Kn, Hk, F;
    if (fl) { Kn = P(-14 + o, -15); Hk = P(-26 + o, -11); F = P(-33 + o, -11); }
    else if (lie) { Kn = W2(-6 + o, -6); Hk = W2(-20 + o, -3); F = W2(-6 + o, -1); }
    else {
      bool s = sit > .3f; float fx = -19 + o + (s ? 8 : sinf(phz) * 7 * mv), fy = s ? 0 : -lift(phz); F = W2(fx, fy);
      Kn = s ? W2(-6 + o, -9) : P(-13 + o + sinf(phz) * 3 * mv, -13); Hk = s ? W2(-22 + o, -3) : W2(fx - 5, fy - 7);
    }
    Pt pts[5] = {H0, Kn, Hk, F, {F.x + d * 4.5f * K, F.y}}; float ws[5] = {13 * K, 8 * K, 5.5f * K, 4.6f * K, 4.6f * K}; return stroke(pts, ws, 5);
  };
  Poly LF = fLeg(ph + PI, true), LH = hLeg(ph, true), NF = fLeg(ph, false), NH = hLeg(ph + PI, false);
  { Poly ps[2] = {LF, LH}; uint16_t cs[2] = {far, far}; group(ps, cs, 2, oc); }
  // tail
  float tw = sinf(t * 1.4f) * (sl ? .3f : 1);
  const Pt TW[6] = {{-28, -27}, {-40, -22}, {-52, -16 + tw}, {-64, -13 + tw * 2}, {-76, -14 + tw * 3}, {-86, -18 + tw * 4}};
  const Pt TFL[6] = {{-28, -27}, {-42, -27}, {-56, -26 + tw * 2}, {-70, -25 + tw * 4}, {-82, -24 + tw * 6}, {-93, -23 + tw * 7}};
  const Pt TSIT[6] = {{-28, -22}, {-38, -8}, {-50, -2}, {-63, -1}, {-75, -2 + tw}, {-86, -5 + tw * 2}};
  const Pt TLIE[6] = {{-28, -14}, {-40, -6}, {-42, -1}, {-30, 1}, {-12, 2}, {6, 1 + tw}};
  Pt TP[6];
  for (int i = 0; i < 6; i++) {
    if (fl) TP[i] = P(TFL[i].x, TFL[i].y); else if (lie) TP[i] = W2(TLIE[i].x, TLIE[i].y);
    else { Pt a = P(TW[i].x, TW[i].y), b = W2(TSIT[i].x, TSIT[i].y); TP[i] = {a.x + (b.x - a.x) * sit, a.y + (b.y - a.y) * sit}; }
  }
  float tws[6] = {12 * K, 9 * K, 7 * K, 5 * K, 3.6f * K, 2.2f * K};
  Pt T1 = TP[5], T0 = TP[4]; float tl = hypotf(T1.x - T0.x, T1.y - T0.y); if (tl == 0) tl = 1; float ux = (T1.x - T0.x) / tl, uy = (T1.y - T0.y) / tl;
  Pt fin[4] = {{T1.x - uy * 6 * K - ux * 3 * K, T1.y + ux * 6 * K - uy * 3 * K}, {T1.x + ux * 9 * K, T1.y + uy * 9 * K}, {T1.x + uy * 6 * K - ux * 3 * K, T1.y - ux * 6 * K - uy * 3 * K}, {T1.x - ux * 5 * K, T1.y - uy * 5 * K}};
  // head
  bool hasAim = false; float aimX = 0, aimY = 0;
  if (O.mode == M_AIM) { for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_BALLOON) { hasAim = true; aimX = toys[i].x; aimY = toys[i].y; break; } }
  else if (O.mode == M_LANTERN && lanterns.on && lanterns.i < 3) { hasAim = true; aimX = lanterns.L[lanterns.i].x; aimY = lanterns.L[lanterns.i].y; }
  Pt A0 = sl ? W2(36, -9) : P(31, -45); float ha = 0;
  if (sl) ha = .3f; else if (O.mode == M_EAT) ha = max(0.f, sinf(PI * clampf(1 - O.timer, 0, 1)));
  else if (hasAim) ha = clampf(atan2f(aimY - A0.y, (aimX - A0.x) * d), -.8f, .6f) + q; else if (O.mode == M_HUNT) ha = .25f; else if (st) ha = -.1f;
  if (!sl) ha += sinf(t * .8f) * .04f;
  float a = ha - q, hcs = cosf(a), hsn = sinf(a);
  auto Hd = [&](float x, float y) { return Pt{A0.x + d * (x * hcs - y * hsn) * HK, A0.y + (x * hsn + y * hcs) * HK}; };
  float ga = O.gape * .45f, cg = cosf(ga), sg = sinf(ga);
  auto Jw = [&](float x, float y) { float u = x + 2, w = y - 3; return Hd(-2 + u * cg - w * sg, 3 + u * sg + w * cg); };
  float tw2 = st ? -.35f : powf(max(0.f, sinf(t * .7f)), 12) * .25f;
  auto finP = [&](int j) { Poly p; float r = tw2 * (j ? .6f : 1), c = cosf(r), s = sinf(r); for (auto& F : DK_FIN[j]) { float u = F.x + 3, w = F.y + (j ? -1 : 5); Pt h = Hd(-3 + u * c - w * s, (j ? 1 : -5) + u * s + w * c); p.add(h.x, h.y); } return p; };
  auto mapP = [&](const Pt* c, int m, bool head) { Poly p = spl(c, m); for (int i = 0; i < p.n; i++) { Pt r = head ? Hd(p.x[i], p.y[i]) : P(p.x[i], p.y[i]); p.x[i] = r.x; p.y[i] = r.y; } return p; };
  {
    Poly parts[8]; uint16_t cols[8] = {C, C, C, C, far, C, C, C};
    parts[0] = stroke(TP, tws, 6); parts[1] = toPoly(fin, 4); parts[2] = mapP(DK_TORSO, 11, false);
    Pt nk[4] = {P(13, -34), Hd(-5, -8), Hd(-3, 4), P(23, -22)}; parts[3] = toPoly(nk, 4);
    parts[4] = finP(1); for (auto& q2 : DK_JAW) { Pt r = Jw(q2.x, q2.y); parts[5].add(r.x, r.y); }
    parts[6] = mapP(DK_HEAD, 11, true); parts[7] = finP(0);
    group(parts, cols, 8, oc);
  }
  { static const Pt BL[6] = {{-18, -20}, {-4, -19.5f}, {12, -18.5f}, {19, -21}, {10, -22}, {-6, -22}}; Poly q2; for (auto& b : BL) { Pt r = P(b.x, b.y); q2.add(r.x, r.y); } g.fillPolygon(q2, bel); }
  if (O.gape > .15f) { Pt m4[4] = {Hd(-1, 3), Hd(20, 3), Jw(19, 3.5f), Jw(-1, 3)}; g.fillPolygon(toPoly(m4, 4), holo ? rgb(90, 160, 255) : rgb(160, 60, 80)); }
  // back sheen, and spines down the neck and tail that glow blue as the plasma charges
  { Pt sh[4] = {P(-24, -31.5f), P(-10, -35.5f), P(6, -36.5f), P(16, -34.5f)}; pline(sh, 4, rgbf(pSh)); }
  uint16_t sc = rgbf(mix(pFar, {110, 190, 255}, O.glow));
  for (int i = 1; i < 5; i++) {
    Pt p = TP[i], p0 = TP[i - 1]; float s = (5 - i) * .8f + 1.2f, ex = p.x - p0.x, ey = p.y - p0.y, l = hypotf(ex, ey); if (l == 0) l = 1;
    float nx = ey / l, ny = -ex / l, up = ny < 0 ? 1 : -1;
    g.fillTriangle(p.x - ex / l * s * K, p.y - ey / l * s * K, p.x + ex / l * s * K, p.y + ey / l * s * K, p.x + nx * up * (s + 4) * K - ex / l * s * K, p.y + ny * up * (s + 4) * K - ey / l * s * K, sc);
  }
  for (float u : {.25f, .55f}) { Pt a1 = u < .4f ? P(13 + (-5 - 13) * u, -34 + (-8 + 34) * u) : Hd(-5 + (.55f - u) * 20, -8); g.fillTriangle(a1.x - 2.5f * K, a1.y + 1, a1.x + 2.5f * K, a1.y + 1, a1.x - d * 3 * K, a1.y - 4 * K, sc); }
  { Poly ps[2] = {NH, NF}; uint16_t cs[2] = {C, C}; group(ps, cs, 2, oc); }
  // face: big gold eye with a slit pupil (round when relaxed), brow ridge, nostril, smiling mouth line
  Pt E = Hd(7, -3.5f);
  if (sl || O.bl > 0) g.drawLine(E.x - 4 * K, E.y, E.x + 4 * K, E.y + K, oc);
  else {
    g.fillEllipse(E.x, E.y, 4.2f * K, 4.6f * K, oc); g.fillEllipse(E.x, E.y, 3.6f * K, 4 * K, rgb(236, 186, 64)); g.fillEllipse(E.x + d * .6f * K, E.y + .4f * K, 2.2f * K, 2.6f * K, rgb(250, 216, 96));
    float pw = st || O.mode == M_AIM ? .6f : O.joy > 0 || !lights ? 2.4f : 1.3f;
    g.fillEllipse(E.x + d * (.4f + O.lx * .8f) * K, E.y + O.ly * .6f * K, pw * K, 3.4f * K, rgb(8, 6, 6)); g.fillCircle(E.x - d * 1.3f * K, E.y - 1.8f * K, 1, rgb(255, 255, 240));
  }
  { Pt b1 = Hd(2, -8.5f), b2 = Hd(12, -7.8f); g.drawLine(b1.x, b1.y, b2.x, b2.y, rgbf(pSh)); }
  { Pt ns = Hd(18.5f, -1.8f); g.drawPixel(ns.x, ns.y, oc); g.drawPixel(ns.x - d, ns.y, oc); }
  if (O.gape <= .15f) { Pt m1 = Hd(20.5f, 2.6f), m2 = Hd(10, 3.8f), m3 = Hd(5, 2.4f); g.drawLine(m1.x, m1.y, m2.x, m2.y, oc); g.drawLine(m2.x, m2.y, m3.x, m3.y, oc); }
  Pt nw[9]; wing(false, nw); g.fillPolygon(toPoly(nw, 9), rgbf(pMem)); wbones(nw, rgbf(pBone));
  { static const int OF[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; for (auto& o : OF) { Pt e3[3]; for (int i = 0; i < 3; i++) e3[i] = {nw[i].x + o[0] * .5f, nw[i].y + o[1] * .5f}; pline(e3, 3, rgbf(pBone)); } }
  g.fillTriangle(nw[1].x, nw[1].y, nw[1].x + d * 2 * K, nw[1].y - 3 * K, nw[1].x + d * 3 * K, nw[1].y, rgbf(pBone));
  // plasma glow in the mouth while charging
  Pt M = Hd(21, 3), ctr = P(0, -28); O.mx = M.x; O.my = M.y; O.cx = ctr.x; O.cy = ctr.y;
  if (O.glow > .05f) { g.fillCircleA(M.x, M.y, 4 + 7 * O.glow, rgb(80, 150, 255), .35f * O.glow); g.fillCircleA(M.x, M.y, 2 + 2 * O.glow, rgb(220, 240, 255), .85f * O.glow); }
}
