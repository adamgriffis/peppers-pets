// ---------- black dragon (Feed + Play: paper lanterns) ----------
// Included by world.cpp. Ported from drakeAI() in emulator/index.html.
// An original night dragon: pads about like a big cat, sits, flies round the cove, shoots blue
// plasma bolts at balloons, lights paper lanterns, and sleeps curled up in its cave.
LanternsT lanterns; Bolt bolts[4]; int nBolts = 0;
static const float DK_REACH = 56;
bool drakeBedded() { return O.mode == M_SLEEP && !O.flying && fabsf(O.x - CAVE_X) < 5 && fabsf(O.vx) < .2f; }
static int balloonToy() { for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_BALLOON) return i; return -1; }
static bool boltTarget(const Bolt& b, float& x, float& y) {
  if (b.tg < 0) { const Lantern& L = lanterns.L[-1 - b.tg]; x = L.x; y = L.y; return lanterns.on; }
  int i = balloonToy(); if (i < 0) return false; x = toys[i].x; y = toys[i].y; return true;
}
static void fire(int tg, bool small) {
  if (nBolts >= 4) return;
  Bolt& b = bolts[nBolts++]; b.x = O.mx; b.y = O.my; b.v = small ? 4.5f : 6.5f; b.small = small; b.tg = tg; b.ntr = 0;
  O.glow = 0; O.gape = 1;
}
static void updBolts(float dt, float f) {
  for (int i = nBolts - 1; i >= 0; i--) {
    Bolt& b = bolts[i]; float tx, ty;
    if (!boltTarget(b, tx, ty)) { bolts[i] = bolts[--nBolts]; continue; }
    for (int k = min(b.ntr, 4); k > 0; k--) { b.tr[k][0] = b.tr[k - 1][0]; b.tr[k][1] = b.tr[k - 1][1]; }
    b.tr[0][0] = b.x; b.tr[0][1] = b.y; if (b.ntr < 5) b.ntr++;
    float dx = tx - b.x, dy = ty - b.y, d = hypotf(dx, dy); if (d == 0) d = 1;
    float s = min(d, b.v * f); b.x += dx / d * s; b.y += dy / d * s;
    if (d < 6) {
      for (int k = 0; k < (b.small ? 8 : 16); k++) addSpark(tx, ty, rnd(-1.8f, 1.8f), rnd(-1.8f, 1.4f), b.small ? Col{255, 200, 120} : Col{130, 200, 255});
      if (b.tg < 0) lanterns.L[-1 - b.tg].lit = true;
      else { int bi = balloonToy(); if (bi >= 0) { pop(bi, {130, 200, 255}); say("Pop! %s hit the balloon with a plasma bolt.", nm()); } }
      bolts[i] = bolts[--nBolts];
    }
  }
}
static void dropLanterns() {
  if (lanterns.on) { say("The lanterns are already out."); return; }
  lanterns = LanternsT(); lanterns.on = true;
  float xs[3] = {80, 160, 240};
  for (int i = 2; i > 0; i--) { int j = (int)rnd(0, i + .99f); float tmp = xs[i]; xs[i] = xs[j]; xs[j] = tmp; }
  for (int j = 0; j < 3; j++) lanterns.L[j] = {xs[j] + rnd(-14, 14), -24.f - j * 26, rnd(44, 84), 0, 0, rnd(0, TAU), false};
  say("Three paper lanterns drift into the cove. %s wants to light them.", nm());
}
static void updLanterns(float dt, float f) {
  LanternsT& LS = lanterns; if (!LS.on) return;
  bool allIn = true, allGone = true;
  for (auto& L : LS.L) {
    if (L.lit) { L.k = min(1.f, L.k + dt * 2); L.y -= .3f * f; } else L.y += (L.hy + sinf(t * 1.2f + L.ph) * 4 - L.y) * min(1.f, .03f * f);
    L.x += sinf(t * .8f + L.ph) * .15f * f;
    if (fabsf(L.y - L.hy) >= 10) allIn = false;
    if (L.y >= -30) allGone = false;
  }
  if (LS.ph == 0 && allIn) LS.ph = 1;
  if (LS.ph == 2 && allGone) LS.on = false;
}
static void lanternAI(float dt) {
  LanternsT& LS = lanterns; O.mode = M_LANTERN;
  if (LS.i >= 3) {
    O.ta = 0; O.tx = O.x;
    if (!O.flying) { LS.ph = 2; S->happy = clampf(S->happy + 20); O.joy = 3; O.mode = M_IDLE; O.timer = 2; say("All three lanterns glow as they float up into the night. %s is delighted.", nm()); }
    return;
  }
  Lantern& L = LS.L[LS.i];
  if (L.lit) { LS.i++; if (LS.i < 3) say("%s lit a lantern. On to the next one.", nm()); return; }
  if (!O.flying) { O.flying = true; O.va = 2.4f; say("%s takes off to light the lanterns.", nm()); }
  float side = O.x < L.x ? 1 : -1; O.tx = clampf(L.x - side * 58, 40, 280); O.ta = clampf(GY - 50 - L.y, 20, 170);
  if (fabsf(O.tx - O.x) < 12 && fabsf(O.ta - O.jy) < 12 && !nBolts) { O.dir = side; L.ch += dt; O.glow = min(1.f, L.ch * 1.6f); if (L.ch > .7f) fire(-1 - LS.i, true); }
}
static void drakeAI(float dt, float f) {
  if (O.mode == M_HOWL) sleepNow();
  O.glow = max(0.f, O.glow - dt * .8f); O.gape = max(0.f, O.gape - dt * 2.5f);
  updBolts(dt, f); updLanterns(dt, f);
  // the balloon drifts up, swaying, and floats away if it is not hit
  for (int i = toys.n - 1; i >= 0; i--) {
    Toy& p = toys[i]; if (p.kind != T_BALLOON) continue;
    p.y += p.vy * f; p.x = clampf(p.x + sinf(t * 1.3f + p.ph) * .35f * f, 20, 300);
    if (p.y < -24) { toys.erase(i); say("The balloon floated away."); }
  }
  int bl = balloonToy();
  if (O.mode == M_SLEEP) {
    O.ta = 0; O.tx = CAVE_X; if (!O.flying && fabsf(O.x - CAVE_X) < 5 && fabsf(O.vx) < .1f) O.dir = -1;
    if (lights && S->energy >= 95) { wake(); say("%s stretches its wings and pads out of the cave.", nm()); }
  } else if (!lights || S->energy < 6) { sleepNow(); say("%s heads back to its cave for the night.", nm()); }
  else if (O.mode == M_STARTLED || O.mode == M_EAT) { O.ta = 0; if (O.mode == M_EAT) O.tx = O.x; if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; } }
  else if (lanterns.on && lanterns.ph == 1) lanternAI(dt);
  else {
    int fd = S->full <= 95 ? nearestFood() : -1;
    if (fd >= 0) {
      Food& p = food[fd]; O.mode = M_HUNT; O.ta = 0; float d = sgn(p.x - O.x); O.tx = clampf(p.x - d * DK_REACH, 50, CAVE_X);
      if (fabsf(O.tx - O.x) < 5 && !O.flying) O.dir = d;
      if (!O.flying && p.y >= GY - 6 && fabsf(O.x + d * DK_REACH - p.x) < 14 && fabsf(O.vx) < .6f) { O.dir = d; eat(fd); crunch(.8f, .2f); }
    } else if (bl >= 0) {
      O.mode = M_AIM; O.ta = 0; O.tx = O.x; if (!O.flying) O.dir = sgn(toys[bl].x - O.x);
      if (!O.flying && !nBolts && toys[bl].y < GY - 50) { O.glow = min(1.f, O.glow + dt * 1.8f); if (O.glow >= 1) fire(0, false); }
    } else if (O.mode == M_FLY) {
      if (O.nwp > 0) {
        O.tx = O.wp[0][0]; O.ta = O.wp[0][1];
        if (fabsf(O.x - O.wp[0][0]) < 14 && fabsf(O.jy - O.wp[0][1]) < 12) { for (int k = 1; k < O.nwp; k++) { O.wp[k - 1][0] = O.wp[k][0]; O.wp[k - 1][1] = O.wp[k][1]; } O.nwp--; }
      } else { O.ta = 0; O.tx = O.x; if (!O.flying) { O.mode = M_IDLE; O.timer = rnd(2, 4); } }
    } else {
      O.ta = 0;
      if (O.mode == M_IDLE && O.timer <= 0 && rnd(0, 1) < .2f && S->energy > 25) {
        O.mode = M_FLY; O.flying = true; O.va = 2.4f; O.nwp = 3;
        for (auto& w : O.wp) { w[0] = rnd(50, 270); w[1] = rnd(60, 125); }
        say("%s spreads its wings and takes a flight round the cove.", nm());
      } else idleWander(60, 250, 0, 0);
    }
  }
  if (O.flying) {
    float dx = O.tx - O.x, da = O.ta - O.jy;
    O.vx += (clampf(dx * .035f, -3.2f, 3.2f) - O.vx) * min(1.f, .05f * f);
    O.va += (clampf(da * .05f, -2.2f, 2.2f) - O.va) * min(1.f, .07f * f);
    O.x = clampf(O.x + O.vx * f, 40, 280); O.jy += O.va * f;
    if (O.jy <= 0 && O.ta <= 0) { O.jy = 0; O.va = 0; O.flying = false; O.vx *= .3f; }
    if (fabsf(O.vx) > .35f && O.mode != M_LANTERN) O.dir = sgn(O.vx);
    O.fk += (1 - O.fk) * min(1.f, dt * 6); O.flap += dt * (O.va > .4f ? 13 : 8);
  } else {
    float dx = O.tx - O.x; bool mv = fabsf(dx) > 3 && O.mode != M_EAT && O.mode != M_AIM;
    float spd = O.mode == M_HUNT ? 2.4f : O.mode == M_STARTLED ? 3 : 1.3f;
    float tv = mv ? sgn(dx) * min(max(fabsf(dx) * .08f, .6f), spd) : 0;
    O.vx += (tv - O.vx) * min(1.f, .2f * f); O.x += O.vx * f;
    if (O.x < 50) { O.x = 50; O.vx = 0; } if (O.x > CAVE_X) { O.x = CAVE_X; O.vx = 0; }
    if (fabsf(O.vx) > .15f && O.mode != M_STARTLED) O.dir = sgn(O.vx);
    O.walk += fabsf(O.vx) * .17f * f;
    O.fk += ((O.mode == M_STARTLED ? .6f : 0) - O.fk) * min(1.f, dt * 5);
    if (O.mode == M_STARTLED) { O.flap = PI / 2; O.glow = 1; O.gape = 1; }
  }
  O.stillT = fabsf(O.vx) < .1f && !O.flying ? O.stillT + dt : 0; O.idleT = O.stillT;
  O.sitK += ((O.stillT > 1.5f && (O.mode == M_IDLE || O.mode == M_AIM) ? 1 : 0) - O.sitK) * min(1.f, dt * 3);
  O.y = GY - 34 - O.jy;
}
