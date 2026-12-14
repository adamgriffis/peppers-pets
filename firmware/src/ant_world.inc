// ---------- leafcutter ant (Feed + Play: a leafy sprig) ----------
// Included by world.cpp. Ported from antAI() in emulator/index.html.
// A leafcutter worker in a big ant farm. It cuts pieces of leaf, carries them over its head down to
// the fungus garden, feeds them to the fungus and eats the fungus. Play gives it a flower petal to
// parade with. It sleeps in the nest chamber and rears up and sprays when poked too much.
SugarT sugar; int antStore = 4;  // antStore: how big the fungus garden is (0 to 14)
static float fungT = 0;
enum { TR_WALK, TR_DOWN, TR_WAIT, TR_UP };
enum { CARRY_NONE, CARRY_PIECE, CARRY_SPRIG, CARRY_FORAGE, CARRY_PETAL };
enum { CB_NONE, CB_FUNGUS };
static const P2* tripPts(uint8_t i, int& n) { n = 5; return i ? TUN_STORE : TUN_BED; }
static float plen(const P2* P, int n) { float L = 0; for (int i = 1; i < n; i++) L += hypotf(P[i].x - P[i - 1].x, P[i].y - P[i - 1].y); return L; }
static void pathAt(const P2* P, int n, float u, float& x, float& y, float& a) {
  for (int i = 1; i < n; i++) {
    float ax = P[i - 1].x, ay = P[i - 1].y, dx = P[i].x - ax, dy = P[i].y - ay, l = hypotf(dx, dy);
    if (u <= l || i == n - 1) { float k = clampf(u / l, 0, 1); x = ax + dx * k; y = ay + dy * k; a = atan2f(dy, dx); return; }
    u -= l;
  }
}
static float wrapA(float a) { return atan2f(sinf(a), cosf(a)); }
bool antBedded() { return O.mode == M_SLEEP && O.tripOn && O.tripPath == 0 && O.tripPh == TR_WAIT; }
static void antTrip(uint8_t path, float w, uint8_t cb) {
  int n; const P2* P = tripPts(path, n);
  O.tripOn = true; O.tripPath = path; O.tripPh = TR_WALK; O.tripU = 0; O.tripL = plen(P, n); O.tripW = w; O.tripCb = cb; O.tripTurned = false;
}
static int petalToy() { for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_LEAF) return i; return -1; }
static void antFeedFungus() {  // the leaf piece goes on the fungus garden; the ant eats some of the fungus
  antStore = min(14, antStore + 1); bool sp = O.carry == CARRY_SPRIG, fr = O.carry == CARRY_FORAGE; O.carry = CARRY_NONE; fungT = 0;
  for (int i = 0; i < 6; i++) addSpark(O.ax + rnd(-6, 6), O.ay - rnd(3, 9), rnd(-.6f, .6f), rnd(-.9f, -.2f), {240, 236, 210});
  if (sp && sugar.on) {
    S->full = clampf(S->full + 8);
    if (sugar.n <= 0) { sugar.ph = 2; S->happy = clampf(S->happy + 20); O.joy = 3; say("%s has carried the whole sprig down. The fungus garden is thriving!", nm()); }
    else say("%s feeds the leaf to the fungus garden and heads back for more.", nm());
  } else { S->full = clampf(S->full + (fr ? 8 : 16)); S->happy = clampf(S->happy + 2); say("%s feeds the leaf to the fungus garden, then eats some of the fungus.", nm()); }
}
static void dropSugar() {
  if (sugar.on) { say("There is already a sprig in the farm."); return; }
  sugar = SugarT(); sugar.on = true; sugar.x = rnd(70, 190); sugar.y = -20;
  say("A fresh leafy sprig drops into the farm. %s gets straight to work.", nm());
}
static void updSugar(float dt, float f) {
  SugarT& C = sugar; if (!C.on) return;
  if (C.ph == 0) {
    C.vy = min(C.vy + .3f * f, 6.f); C.y += C.vy * f;
    if (C.y >= AY) { C.y = AY; C.ph = 1; for (int i = 0; i < 8; i++) addSpark(C.x + rnd(-14, 14), AY - 2, rnd(-1.2f, 1.2f), rnd(-1.4f, -.3f), {200, 160, 110}); }
  } else if (C.ph == 2) { C.k += dt; if (C.k > 1) C.on = false; }
}
// cutting: the ant stands with its jaws at x (a leaf on the ground, the sprig or the plant) and saws off a piece.
// Returns true when the piece comes free.
static bool cutAt(float x, float dt) {
  float side = O.x < x ? -1 : 1; O.tx = clampf(x + side * AR, 20, 300);
  if (fabsf(O.tx - O.x) < 3 && fabsf(O.vx) < .3f) {
    O.dir = -side; O.nib += dt;
    if (rnd(0, 1) < dt * 10) addSpark(x + rnd(-3, 3), O.ay - rnd(4, 9), -side * rnd(.2f, .8f), rnd(-.8f, 0), {120, 210, 90});
    if (O.nib > 1.2f) { O.nib = 0; return true; }
  } else O.nib = 0;
  return false;
}
static void antAI(float dt, float f) {
  if (O.mode == M_HOWL) sleepNow();  // lights out: the ant just heads down to the nest
  bool sleepy = !lights || S->energy < 6;
  // leaves and the petal drift down, swaying, and rest on the surface
  for (int i = 0; i < food.n; i++) if (food[i].y < AY - 2) food[i].x = clampf(food[i].x + sinf(t * 2.2f + food[i].ph) * .5f * f, 20, 300);
  for (int i = 0; i < toys.n; i++) { Toy& p = toys[i]; if (p.kind == T_LEAF && !p.held && p.y < AY - 2) { p.y = min(AY - 2.f, p.y + p.vyr * f); p.x = clampf(p.x + sinf(t * 2.2f + p.ph) * .7f * f, 20, 300); } }
  updSugar(dt, f);
  fungT += dt; if (fungT > 60 && antStore > 2) { antStore--; fungT = 0; }  // the colony eats the fungus down slowly
  if (O.mode == M_SLEEP) {
    if (O.carry == CARRY_PETAL) { int l = petalToy(); if (l >= 0) toys.erase(l); O.carry = CARRY_NONE; }
    if (O.carry) antFeedFungus();
    if (!O.tripOn) antTrip(0, 1e9f, CB_NONE);
    else if (O.tripPath != 0) { if (O.tripPh == TR_WALK) O.tripOn = false; else if (O.tripPh != TR_UP) O.tripPh = TR_UP; }  // climb out of the garden first
    if (lights && S->energy >= 95) { wake(); if (O.tripOn && O.tripPh != TR_WALK) O.tripPh = TR_UP; say("%s woke up and climbs out of the nest.", nm()); }
  } else if (sleepy) { sleepNow(); say("%s heads down the tunnel to the nest.", nm()); }
  else if (O.tripOn && O.tripPath == 0 && O.tripPh == TR_WAIT && O.tripW > 1e8f) O.tripPh = TR_UP;  // woken by the lights
  else if (O.mode == M_STARTLED || O.mode == M_GROOM) { if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; } }
  else if (O.tripOn) {}  // busy in a tunnel
  else if (O.carry == CARRY_PIECE || O.carry == CARRY_SPRIG || O.carry == CARRY_FORAGE) { O.mode = M_CARRY; antTrip(1, 1.6f, CB_FUNGUS); }
  else if (sugar.on && sugar.ph == 1 && O.carry != CARRY_PETAL) {
    O.mode = M_SUGAR;
    if (cutAt(sugar.x, dt)) { sugar.n--; O.carry = CARRY_SPRIG; say("%s cuts a leaf off the sprig and lifts it overhead.", nm()); }
  } else {
    int fd = -1, lf = petalToy();
    if (S->full <= 95 && !O.carry) { float bd = 1e9f; for (int i = 0; i < food.n; i++) if (food[i].y >= AY - 4) { float d = fabsf(food[i].x - O.x); if (d < bd) { bd = d; fd = i; } } }
    if (fd >= 0) {
      O.mode = M_HUNT;
      if (cutAt(food[fd].x, dt)) { food.erase(fd); O.carry = CARRY_PIECE; say("%s cuts the leaf and carries it home over its head.", nm()); }
    } else if (lf >= 0 && O.carry == CARRY_PETAL) {
      O.mode = M_PARADE; O.paradeT -= dt;
      if (fabsf(O.tx - O.x) < 4) O.tx = rnd(30, 290);
      if (O.paradeT <= 0) { O.carry = CARRY_NONE; toys[lf].held = false; toys[lf].y = AY - 2; pop(lf, {255, 150, 200}); O.timer = 1; say("%s puts the petal down. What a parade!", nm()); }
    } else if (lf >= 0 && toys[lf].y >= AY - 3) {
      Toy& L = toys[lf]; O.mode = M_PLAY; float d = sgn(L.x - O.x); O.tx = clampf(L.x - d * AR, 20, 300);
      if (fabsf(O.x + d * AR - L.x) < 7 && fabsf(O.vx) < .5f) { O.dir = d; L.held = true; O.carry = CARRY_PETAL; O.paradeT = rnd(6, 9); O.tx = rnd(30, 290); say("%s lifts the petal high and shows it off.", nm()); }
    } else if (O.mode == M_FORAGE) {
      if (cutAt(PLANT_X, dt)) { O.carry = CARRY_FORAGE; say("%s cuts a piece of leaf from the plant.", nm()); }
    } else {
      if (O.mode == M_IDLE && O.timer <= 0) {
        float r = rnd(0, 1);
        if (r < .16f) { O.mode = M_GROOM; O.timer = 2.6f; say("%s cleans its antennae with a front leg.", nm()); }
        else if (r < .34f && antStore < 8) { O.mode = M_FORAGE; O.nib = 0; say("%s heads to the plant to cut a leaf for the fungus garden.", nm()); }
        else if (r < .44f) { O.mode = M_EXPLORE; uint8_t P = rnd(0, 1) < .5f; antTrip(P, rnd(1.5f, 3), CB_NONE); say(P ? "%s goes down to tend the fungus garden." : "%s goes down to tidy the nest.", nm()); }
      }
      if (!O.tripOn && O.mode != M_GROOM && O.mode != M_FORAGE) idleWander(24, 296, 0, 0);
    }
  }
  // walking: on the surface, then down a tunnel and back up again
  int n; const P2* P = tripPts(O.tripPath, n); float qx, qy, qa;
  if (O.tripOn && O.tripPh == TR_WALK) {
    O.tx = P[0].x;
    if (fabsf(O.tx - O.x) < 2.5f && fabsf(O.vx) < .6f) { O.x = O.tx; O.vx = 0; O.tripPh = TR_DOWN; pathAt(P, n, 1, qx, qy, qa); O.ang = qa; }
  }
  if (!O.tripOn || O.tripPh == TR_WALK) {
    float dx = O.tx - O.x; bool mv = fabsf(dx) > 2 && O.mode != M_GROOM && O.mode != M_STARTLED && !(O.nib > 0);
    float spd = O.mode == M_HUNT || O.mode == M_PLAY ? 1.7f : O.mode == M_CARRY || O.mode == M_SLEEP || O.mode == M_FORAGE ? 1.3f : O.mode == M_SUGAR ? 1.5f : O.mode == M_PARADE ? 1.1f : .9f;
    float tv = mv ? sgn(dx) * min(max(fabsf(dx) * .08f, .5f), spd) : 0;
    O.vx += (tv - O.vx) * min(1.f, .25f * f); O.x += O.vx * f;
    if (O.x < 20) { O.x = 20; O.vx = 0; } if (O.x > 300) { O.x = 300; O.vx = 0; }
    if (fabsf(O.vx) > .12f && O.mode != M_STARTLED) O.dir = sgn(O.vx);
    O.walk += fabsf(O.vx) * .3f * f; O.ax = O.x; O.ay = AY; O.ang = O.dir > 0 ? 0 : PI; O.ad = O.dir;
  } else {
    float sp = 1.05f * f;
    if (O.tripPh == TR_DOWN) { O.tripU += sp; O.walk += sp * .3f; if (O.tripU >= O.tripL) { O.tripU = O.tripL; O.tripPh = TR_WAIT; if (O.tripCb == CB_FUNGUS) { antFeedFungus(); O.tripCb = CB_NONE; } } }
    else if (O.tripPh == TR_WAIT) { O.tripW -= dt; if (O.tripW <= 0) O.tripPh = TR_UP; }
    else if (O.tripPh == TR_UP) {
      if (!O.tripTurned) { O.tripTurned = true; pathAt(P, n, O.tripU - 1, qx, qy, qa); O.ang = wrapA(qa + PI); }
      O.tripU -= sp; O.walk += sp * .3f;
      if (O.tripU <= 0) { O.tripOn = false; O.x = P[0].x; O.vx = 0; O.dir = cosf(O.ang) >= 0 ? 1 : -1; if (O.mode == M_EXPLORE || O.mode == M_CARRY) { O.mode = M_IDLE; O.timer = rnd(1, 3); } }
    }
    if (O.tripOn) {
      pathAt(P, n, clampf(O.tripU, 0, O.tripL - .01f), qx, qy, qa); O.ax = qx; O.ay = qy;
      if (O.tripPh != TR_WAIT) { float fa = O.tripPh == TR_UP ? qa + PI : qa; O.ang += wrapA(fa - O.ang) * min(1.f, dt * 7); }
      O.ad = cosf(O.ang) >= 0 ? 1 : -1; O.dir = O.ad;
    }
  }
  O.ug = O.tripOn && O.tripPh != TR_WALK;
  O.chew = O.ug && O.tripPath == 1 && O.tripPh == TR_WAIT;  // chewing fungus in the garden after dropping off a leaf
  O.rear = clampf(O.rear + ((O.mode == M_STARTLED && !O.ug ? 1 : 0) - O.rear) * min(1.f, dt * 8), 0, 1);
  if (O.mode == M_STARTLED && !O.ug && rnd(0, 1) < dt * 14) { float c = cosf(O.ang); addSpark(O.ax - c * AR, O.ay - 4, -c * rnd(.6f, 1.6f), rnd(-1.4f, -.2f), {250, 240, 170}); }
  O.stillT = fabsf(O.vx) < .1f ? O.stillT + dt : 0; O.idleT = O.stillT;
  O.y = O.ay - 7;
}
