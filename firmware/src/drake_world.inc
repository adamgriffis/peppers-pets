// ---------- Onyx, a baby night dragon (Feed + Play: paper lanterns) ----------
// Included by world.cpp. Ported from drakeAI() in emulator/index.html.
// He lives in a fjord: a longhouse on the left (roof perch), a cliff on the right with his cave on a
// ledge and a perch on top. He walks on a perch and flies between them. Feed tosses a fish that he
// tries to catch in the air. The crab button sends in a sheep: he dives, grabs it and carries it
// off. Play is an air show: he flies off, loops in the distance and makes fast acrobatic passes.
LanternsT lanterns; Bolt bolts[4]; int nBolts = 0; Sheep sheep;
enum { SH_LEAVE, SH_FAR, SH_PASS, SH_HOME };
enum { SW_CLIMB, SW_DIVE, SW_CARRY, SW_AWAY, SW_BACK };
bool drakeBedded() { return O.mode == M_SLEEP && !O.flying && O.perch == 2 && fabsf(O.x - CAVE_X) < 5 && fabsf(O.vx) < .2f; }
void drakeMouth(float& x, float& y) { float s = O.zoom; x = O.x + O.dir * 27 * s; y = O.fy - 28 * s; }
static void fire(int tg, bool small) {
  if (nBolts >= 4) return; float mx, my; drakeMouth(mx, my);
  Bolt& b = bolts[nBolts++]; b.x = mx; b.y = my; b.tg = tg; b.v = small ? 4.5f : 6.5f; b.small = small; b.ntr = 0; O.glow = 0; O.gape = 1;
}
static void updBolts(float dt, float f) {
  for (int i = nBolts - 1; i >= 0; i--) {
    Bolt& b = bolts[i]; Lantern& L = lanterns.L[-1 - b.tg];
    float dx = L.x - b.x, dy = L.y - b.y, d = hypotf(dx, dy); if (d == 0) d = 1;
    for (int k = min(b.ntr, 4); k > 0; k--) { b.tr[k][0] = b.tr[k - 1][0]; b.tr[k][1] = b.tr[k - 1][1]; }
    b.tr[0][0] = b.x; b.tr[0][1] = b.y; b.ntr = min(b.ntr + 1, 5);
    float s = min(d, b.v * f); b.x += dx / d * s; b.y += dy / d * s;
    if (d < 6) {
      for (int k = 0; k < 8; k++) addSpark(L.x, L.y, rnd(-1.8f, 1.8f), rnd(-1.8f, 1.4f), {255, 200, 120});
      L.lit = true; bolts[i] = bolts[--nBolts];
    }
  }
}
// ---- feeding: the keeper tosses a fish in from the side; it lands where you tapped ----
static void tossFish(float x, float y) {
  float tx = clampf(x < 0 ? rnd(70, 230) : x, 20, 300), apex = clampf(y < 0 ? rnd(70, 120) : y, 40, 170), sx = tx < 160 ? 330 : -10, sy = GY - 4;
  float vy = -sqrtf(2 * .12f * (sy - apex)), T = -vy / .12f * 2;
  Food* p = food.add(); if (!p) return;
  p->fish = true; p->x = sx; p->y = sy; p->vx = (tx - sx) / T; p->vy = vy; p->ph = rnd(0, TAU); p->rest = 0; p->spin = rnd(.15f, .3f) * (sx < 0 ? 1 : -1); p->id = nextFoodId++;
}
// ---- the sheep ----
static void sendSheep() {
  if (sheep.on) { say("There is already a sheep in the meadow."); return; }
  bool l = rnd(0, 1) < .5f; sheep = Sheep(); sheep.on = true; sheep.x = l ? -16 : 336; sheep.dir = l ? 1 : -1; sheep.t = rnd(2, 4);
  if (O.mode == M_SLEEP) say("A sheep wanders past while %s sleeps.", nm()); else say("A sheep wanders into the meadow. %s has spotted it.", nm());
}
static void updSheep(float dt, float f) {
  Sheep& s = sheep; if (!s.on || s.held) return;
  s.t -= dt; s.ph += dt;
  bool near = O.flying && O.mode == M_SWOOP && O.swoopPh == SW_DIVE && fabsf(O.x - s.x) < 90;
  if (near && s.st != 2) { s.st = 2; s.dir = O.x < s.x ? 1 : -1; }
  if (s.st == 0) { s.x += s.dir * .45f * f; if (s.t <= 0 && O.mode != M_SLEEP && s.x > 40 && s.x < 220) { s.st = 1; s.t = rnd(2, 4); } }
  else if (s.st == 1) { if (s.t <= 0) { s.st = 0; s.t = rnd(1.5f, 3); if (s.x < 70) s.dir = 1; else if (s.x > 190) s.dir = -1; else if (rnd(0, 1) < .4f) s.dir *= -1; } }
  else s.x += s.dir * 1.7f * f;
  if (s.x < -24 || s.x > 344) {
    if (O.mode == M_SWOOP && !O.swoopGot) { O.mode = M_IDLE; O.timer = 1; O.swoopOn = false; say("The sheep got away."); }
    s.on = false;
  }
}
// ---- lanterns (Feed + Play) ----
static void dropLanterns() {
  if (lanterns.on) { say("The lanterns are already out."); return; }
  float xs[3] = {80, 160, 230};
  for (int i = 2; i > 0; i--) { int j = (int)rnd(0, i + .99f); float tmp = xs[i]; xs[i] = xs[j]; xs[j] = tmp; }
  lanterns = LanternsT(); lanterns.on = true;
  for (int j = 0; j < 3; j++) lanterns.L[j] = {xs[j] + rnd(-14, 14), -24.f - j * 26, rnd(60, 110), 0, 0, rnd(0, TAU), false};
  say("Three paper lanterns drift over the fjord. %s wants to light them.", nm());
}
static void updLanterns(float dt, float f) {
  LanternsT& LS = lanterns; if (!LS.on) return;
  for (auto& L : LS.L) {
    if (L.lit) { L.k = min(1.f, L.k + dt * 2); L.y -= .3f * f; } else L.y += (L.hy + sinf(t * 1.2f + L.ph) * 4 - L.y) * min(1.f, .03f * f);
    L.x += sinf(t * .8f + L.ph) * .15f * f;
  }
  bool all = true; for (auto& L : LS.L) if (fabsf(L.y - L.hy) >= 10) all = false;
  if (LS.ph == 0 && all) LS.ph = 1;
  bool gone = true; for (auto& L : LS.L) if (L.y >= -30) gone = false;
  if (LS.ph == 2 && gone) LS.on = false;
}
// ---- flight helpers ----
static void takeOff() { if (O.flying) return; O.flying = true; O.vy = -2.4f; O.vx = O.dir * .6f; O.perch = -1; O.fmax = 2.6f; }
static void flyTo(float x, float y, float mx) { O.ftx = x; O.fty = y; O.fmax = mx; }
// pick a perch (or the one given) and fly or walk there
static void goPerch(int p = -1, float x = -1) {
  if (p < 0) { int opts[5] = {0, 0, 1, 2, 3}, n = 0, ok[5]; for (int i : opts) if (i != O.perch) ok[n++] = i; p = ok[(int)rnd(0, n - .01f)]; }
  const Perch& P = PERCH[p]; O.landOn = true; O.landP = p; O.landX = clampf(x < 0 ? rnd(P.x0 + 6, P.x1 - 6) : x, P.x0, P.x1);
  if (!O.flying && O.perch == p) { O.tx = O.landX; O.landOn = false; return; }
  takeOff();
}
static void steer(float f) {
  float dx = O.ftx - O.x, dy = O.fty - O.fy, d = hypotf(dx, dy); if (d == 0) d = 1; float sp = min(O.fmax, d * .06f + .3f);
  O.vx += (dx / d * sp - O.vx) * min(1.f, .09f * f); O.vy += (dy / d * sp - O.vy) * min(1.f, .09f * f);
  O.x += O.vx * f; O.fy += O.vy * f;
}
static void lanternAI(float dt) {
  LanternsT& LS = lanterns; O.mode = M_LANTERN;
  if (LS.i >= 3) { LS.ph = 2; S->happy = clampf(S->happy + 20); O.joy = 3; O.mode = M_IDLE; O.timer = 2; goPerch(); say("All three lanterns glow as they float up into the night. %s is delighted.", nm()); return; }
  Lantern& L = LS.L[LS.i];
  if (L.lit) { LS.i++; if (LS.i < 3) say("%s lit a lantern. On to the next one.", nm()); return; }
  if (!O.flying) takeOff();
  O.landOn = false;
  float side = O.x < L.x ? 1 : -1; flyTo(clampf(L.x - side * 52, 30, 290), L.y + 28, 2.6f);
  if (hypotf(O.ftx - O.x, O.fty - O.fy) < 14 && !nBolts) { O.dir = side; O.hover = true; L.ch += dt; O.glow = min(1.f, L.ch * 1.6f); if (L.ch > .7f) fire(-1 - LS.i, true); }
}
// ---- the air show (Play) ----
// Passes are short paths across the screen, u from 0 to 1. Each gives a point; the heading comes from
// the path, and roll (squashing the sprite top to bottom) gives the barrel rolls.
static void passAt(int key, float u, float d, float& x, float& y, float& r) {
  r = 0;
  switch (key) {
    case 0: x = 160 + d * (u - .5f) * 460; y = 118 - 34 * sinf(PI * u); r = u * 4 * PI; break;  // barrel rolls
    case 1: {  // a loop
      const float R = 42, xc = 160, yc = 120, a = .36f, b = .64f, v = 460 / (1 - (b - a));
      if (u < a) { x = xc - d * (a - u) * v; y = yc + R; } else if (u > b) { x = xc + d * (u - b) * v; y = yc + R; }
      else { float th = TAU * (u - a) / (b - a); x = xc + d * R * sinf(th); y = yc + R * cosf(th); }
      break;
    }
    case 2: x = 160 + d * (u - .5f) * 440; y = 20 + 168 * powf(sinf(PI * u), 1.4f); r = u > .7f ? (u - .7f) / .3f * TAU : 0; break;  // dive
    default: x = 160 + d * (u - .5f) * 460; y = 110 + 30 * sinf(u * TAU * 1.5f); r = u * 3 * TAU; break;  // corkscrew
  }
}
static void farAt(float T, float k, float& x, float& y, float& r) {  // far out over the fjord: figure eights with loops
  const float w = .55f; x = 160 + 120 * sinf(w * T + k); y = 92 + 30 * sinf(2 * w * T + k); r = 0;
  float lp = fmodf(T, 5.5f) / 5.5f;
  if (lp > .45f && lp < .75f) { float th = TAU * (lp - .45f) / .3f, cw = cosf(w * T + k) > 0 ? 1 : -1; x += cw * 16 * sinf(th); y += 16 * (cosf(th) - 1); }
  if (lp > .15f && lp < .3f) r = (lp - .15f) / .15f * TAU;
}
static uint8_t showKeys[4];
static void startShow() {
  O.mode = M_SHOW; O.showPh = SH_LEAVE; O.showN = 0; O.showT = 0; O.showD = O.x < 160 ? 1 : -1; O.landOn = false;
  for (int i = 0; i < 4; i++) showKeys[i] = i;
  for (int i = 3; i > 0; i--) { int j = (int)rnd(0, i + .99f); uint8_t tmp = showKeys[i]; showKeys[i] = showKeys[j]; showKeys[j] = tmp; }
  takeOff(); say("%s launches into the sky for an air show.", nm());
}
static void showAI(float dt, float f) {
  O.roll = 0; O.zoom = 1; O.far = false;
  if (O.showPh == SH_LEAVE) { flyTo(O.showD > 0 ? 380 : -60, 10, 5.5f); steer(f); if (O.x < -40 || O.x > 360) { O.showPh = SH_FAR; O.showT = 0; O.showK = rnd(0, TAU); } return; }
  if (O.showPh == SH_FAR) {
    O.showT += dt; O.far = true; O.zoom = .3f;
    float x, y, r, x2, y2, r2; farAt(O.showT, O.showK, x, y, r); farAt(O.showT + .05f, O.showK, x2, y2, r2);
    O.x = x; O.fy = y; O.vx = (x2 - x) * .6f; O.vy = (y2 - y) * .6f; O.roll = r; O.dir = O.vx >= 0 ? 1 : -1;
    if (O.showT > 4.2f) {
      if (O.showN >= 3) { O.showPh = SH_HOME; O.far = false; O.zoom = 1; float d = rnd(0, 1) < .5f ? 1 : -1; O.x = d > 0 ? -50 : 370; O.fy = rnd(50, 110); O.vx = d * 4; O.vy = 0; goPerch(); say("%s comes back in to land.", nm()); }
      else { O.showPh = SH_PASS; O.showU = 0; O.showD = rnd(0, 1) < .5f ? 1 : -1; O.showKey = showKeys[O.showN % 4]; O.showN++; }
    }
    return;
  }
  if (O.showPh == SH_PASS) {
    O.showU += dt / 1.6f; float u = min(1.f, O.showU), x, y, r, x2, y2, r2;
    passAt(O.showKey, u, O.showD, x, y, r); passAt(O.showKey, u + .01f, O.showD, x2, y2, r2);
    O.x = x; O.fy = y; O.vx = (x2 - x) * 1.9f; O.vy = (y2 - y) * 1.9f; O.roll = r; O.dir = O.showD; O.zoom = 1.25f; O.acro = true;
    if (O.showU >= 1) { O.showPh = SH_FAR; O.showT = 0; O.showK = rnd(0, TAU); O.acro = false; }
    return;
  }
  if (O.showPh == SH_HOME && !O.flying) {
    O.mode = M_IDLE; O.timer = 2; S->happy = clampf(S->happy + 15); S->energy = clampf(S->energy - 8); O.joy = 2.5f;
    say("%s lands, out of breath and very pleased with itself.", nm());
  }
}
// ---- the sheep hunt (the crab button) ----
static void swoopAI(float dt, float f) {
  Sheep& s = sheep;
  if (O.swoopPh == SW_CLIMB) {
    if (!s.on) { O.mode = M_IDLE; O.swoopOn = false; goPerch(0); return; }
    float back = s.x < 160 ? -1 : 1; flyTo(clampf(s.x + back * 110, 20, 300), 46, 3.4f); steer(f);
    if (fabsf(O.fy - 46) < 14 && fabsf(O.x - O.ftx) < 20) { O.swoopPh = SW_DIVE; say("%s folds its wings and dives at the sheep!", nm()); }
  } else if (O.swoopPh == SW_DIVE) {
    if (!s.on) { O.mode = M_IDLE; O.swoopOn = false; goPerch(0); return; }
    float dx = s.x - O.x, dy = (GY - 18) - O.fy, d = hypotf(dx, dy); if (d == 0) d = 1;
    O.vx += (dx / d * 6.5f - O.vx) * min(1.f, .18f * f); O.vy += (dy / d * 6.5f - O.vy) * min(1.f, .18f * f);
    O.x += O.vx * f; O.fy += O.vy * f; O.dive = true;
    if (d < 14) { s.held = true; O.swoopGot = true; O.swoopPh = SW_CARRY; O.dive = false; O.dir = O.vx >= 0 ? 1 : -1; say("%s grabs the sheep and flies off with it.", nm()); }
    else if (O.fy > GY - 8) { O.fy = GY - 8; O.vy = -3; }
  } else if (O.swoopPh == SW_CARRY) {
    flyTo(O.dir > 0 ? 400 : -80, -10, 4.5f); steer(f);
    if (O.x < -40 || O.x > 360) { O.swoopPh = SW_AWAY; O.swoopT = 2.6f; s.on = false; }
  } else if (O.swoopPh == SW_AWAY) {
    O.swoopT -= dt; O.away = true;
    if (O.swoopT <= 0) {
      O.away = false; O.swoopPh = SW_BACK; float d = rnd(0, 1) < .5f ? 1 : -1; O.x = d > 0 ? -40 : 360; O.fy = rnd(40, 90); O.vx = d * 3; O.vy = 0;
      S->full = clampf(S->full + 30); S->happy = clampf(S->happy + 6); goPerch(); say("%s flies back, licking its lips. Fullness up.", nm());
    }
  } else if (O.swoopPh == SW_BACK && !O.flying) { O.mode = M_IDLE; O.timer = 1.5f; O.swoopOn = false; }
}
static int nearestFish() {
  int b = -1; float bd = 1e9f;
  for (int i = 0; i < food.n; i++) { float d = hypotf(food[i].x - O.x, food[i].y - O.y); if (d < bd) { bd = d; b = i; } }
  return b;
}
static void drakeAI(float dt, float f) {
  if (O.mode == M_HOWL) sleepNow();
  O.glow = max(0.f, O.glow - dt * .8f); O.gape = max(0.f, O.gape - dt * 2.5f); O.flap += dt; O.hover = false; O.dive = false;
  if (O.mode != M_SHOW) { O.far = false; O.zoom = 1; O.roll = 0; O.acro = false; }
  updBolts(dt, f); updLanterns(dt, f); updSheep(dt, f);
  // tossed fish fly in an arc (gravity comes from the shared food code) and spin while in the air
  for (int i = 0; i < food.n; i++) if (food[i].fish && food[i].y < GY - 3) { food[i].x += food[i].vx * f; food[i].ph += food[i].spin * f; }
  bool busy = O.mode == M_SHOW || O.mode == M_SWOOP;
  if (O.mode == M_SLEEP) {
    if (O.perch != 2 || fabsf(O.x - CAVE_X) > 4) { if (!O.landOn || O.landP != 2) goPerch(2, CAVE_X); if (!O.flying && O.perch == 2) O.tx = CAVE_X; }
    else { O.tx = CAVE_X; O.dir = -1; }
    if (lights && S->energy >= 95) { wake(); say("%s stretches its wings and pads out of the cave.", nm()); }
  } else if ((!lights || S->energy < 6) && !busy) { O.swoopOn = false; O.away = false; sleepNow(); say("%s flies up to its cave for the night.", nm()); }
  else if (O.mode == M_SHOW) showAI(dt, f);
  else if (O.mode == M_SWOOP) swoopAI(dt, f);
  else if (O.mode == M_STARTLED || O.mode == M_EAT) { if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; if (O.flying && !O.landOn) goPerch(); } }
  else if (lanterns.on && lanterns.ph == 1) lanternAI(dt);
  else if (sheep.on && !sheep.held && S->full <= 95 && S->energy > 15 && sheep.x > 20 && sheep.x < 300) {
    O.mode = M_SWOOP; O.swoopOn = true; O.swoopGot = false; O.swoopPh = SW_CLIMB; O.landOn = false; takeOff(); say("%s takes off after the sheep.", nm());
  } else {
    int fd = S->full <= 95 ? nearestFish() : -1;
    if (fd >= 0) {
      Food& p = food[fd]; O.mode = M_HUNT;
      if (p.y < GY - 3) {  // in the air: fly to meet it, aiming a little ahead
        if (!O.flying) takeOff(); O.landOn = false; flyTo(p.x + p.vx * 8, p.y + p.vy * 8 + 10, 4.2f);
        float mx, my; drakeMouth(mx, my);
        if (hypotf(mx - p.x, my - p.y) < 16) { O.dir = p.x >= O.x ? 1 : -1; eat(fd); crunch(.8f, .2f); O.gape = 1; say("Snap! %s caught the fish in mid-air.", nm()); }
      } else {  // on the grass: land beside it and eat
        float side = sgn(p.x - O.x);
        if (O.flying && (!O.landOn || O.landP != 0)) goPerch(0, clampf(p.x - 24 * side, 30, 296));
        else if (!O.flying && O.perch != 0) goPerch(0, clampf(p.x - 24, 30, 296));
        else if (!O.flying) { O.tx = clampf(p.x - side * 24, 30, 296); if (fabsf(O.x + side * 24 - p.x) < 8 && fabsf(O.vx) < .6f) { O.dir = side; eat(fd); crunch(.8f, .2f); } }
      }
    } else if (O.flying && !O.landOn) goPerch();
    else if (!O.flying) {
      const Perch& P = PERCH[O.perch];
      if (O.mode == M_IDLE && O.timer <= 0 && rnd(0, 1) < .25f && S->energy > 20) {
        O.mode = M_FLY; goPerch();
        static const char* where[4] = {"%s glides down to the meadow.", "%s hops up onto the longhouse roof.", "%s flies up to its ledge.", "%s flies up to the top of the cliff."};
        say(where[O.landP], nm());
      } else idleWander(P.x0 + 4, P.x1 - 4, 0, 0);
    }
  }
  // movement
  if (O.flying) {
    bool landing = O.landOn && ((O.mode != M_SHOW && O.mode != M_SWOOP && O.mode != M_LANTERN) || (O.mode == M_SHOW && O.showPh == SH_HOME) || (O.mode == M_SWOOP && O.swoopPh == SW_BACK));
    if (landing) {
      float ly = perchY(O.landP, O.landX); flyTo(O.landX, ly, 3); steer(f);
      if (hypotf(O.landX - O.x, ly - O.fy) < 5) {
        O.flying = false; O.perch = O.landP; O.fy = ly; O.vx *= .3f; O.vy = 0; O.tx = O.landX; O.landOn = false;
        if (O.mode == M_FLY) { O.mode = M_IDLE; O.timer = rnd(2, 4); }
      }
    } else if (O.mode == M_HUNT || O.mode == M_LANTERN || (O.mode == M_EAT && !O.landOn)) steer(f);
    if (!O.far && !O.acro) {
      bool wide = O.mode == M_SWOOP || O.mode == M_SHOW;
      if (fabsf(O.vx) > .4f && !O.hover) O.dir = sgn(O.vx);
      if (!wide) O.x = clampf(O.x, 16, 304);
      O.fy = max(O.fy, wide ? -60.f : 24.f);
    }
  } else {
    const Perch& P = PERCH[O.perch]; float dx = O.tx - O.x; bool mv = fabsf(dx) > 3 && O.mode != M_EAT;
    float spd = O.mode == M_HUNT ? 2 : O.mode == M_STARTLED ? 2.6f : 1.1f;
    float tv = mv ? sgn(dx) * min(max(fabsf(dx) * .08f, .5f), spd) : 0;
    O.vx += (tv - O.vx) * min(1.f, .2f * f); O.x = clampf(O.x + O.vx * f, P.x0, P.x1); O.fy = perchY(O.perch, O.x);
    if (fabsf(O.vx) > .15f && O.mode != M_STARTLED) O.dir = sgn(O.vx);
    O.walk += fabsf(O.vx) * .17f * f;
    if (O.landOn && O.landP == O.perch) { O.tx = O.landX; O.landOn = false; }
  }
  O.stillT = fabsf(O.vx) < .1f && !O.flying ? O.stillT + dt : 0; O.idleT = O.stillT;
  O.jy = GY - O.fy; O.y = O.fy - 24;
  bool vis = !O.away && !O.far && O.x > -20 && O.x < 340; O.cx = vis ? O.x : -999; O.cy = O.fy - 24 * O.zoom;
}
