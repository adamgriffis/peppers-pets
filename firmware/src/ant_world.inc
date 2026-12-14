// ---------- ant (Feed + Play: a sugar cube) ----------
// Included by world.cpp. Ported from antAI() in emulator/index.html.
// A worker ant in an ant farm: walks the surface, carries crumbs down to the food store, parades
// with a leaf, sleeps in the nest chamber, rears up and sprays when poked too much.
SugarT sugar; int antStore = 2;
enum { TR_WALK, TR_DOWN, TR_WAIT, TR_UP };
enum { CARRY_NONE, CARRY_CRUMB, CARRY_GRAIN, CARRY_LEAF };
static const P2* tripPts(uint8_t i, int& n) { n = 4; return i ? TUN_STORE : TUN_BED; }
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
static int leafToy() { for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_LEAF) return i; return -1; }
static void antStoreFood() {  // the crumb (or a grain of the sugar cube) goes on the pile in the store
  antStore = min(9, antStore + 1); bool gr = O.carry == CARRY_GRAIN; O.carry = CARRY_NONE;
  if (gr && sugar.on) {
    if (sugar.n <= 0) { sugar.ph = 2; S->happy = clampf(S->happy + 20); S->full = clampf(S->full + 12); O.joy = 3; say("%s has stored the whole sugar cube. What a feast!", nm()); }
    else say("%s stores a grain of sugar and heads back for more.", nm());
  } else { S->full = clampf(S->full + 16); S->happy = clampf(S->happy + 2); say("%s stores the crumb in the food chamber.", nm()); }
}
static void dropSugar() {
  if (sugar.on) { say("There is already a sugar cube in the farm."); return; }
  sugar = SugarT(); sugar.on = true; sugar.x = rnd(120, 200); sugar.y = -14;
  say("A big sugar cube drops into the farm. %s can't believe its luck!", nm());
}
static void updSugar(float dt, float f) {
  SugarT& C = sugar; if (!C.on) return;
  if (C.ph == 0) {
    C.vy = min(C.vy + .3f * f, 6.f); C.y += C.vy * f;
    if (C.y >= AY) { C.y = AY; C.ph = 1; for (int i = 0; i < 8; i++) addSpark(C.x + rnd(-8, 8), AY - 2, rnd(-1.2f, 1.2f), rnd(-1.4f, -.3f), {200, 160, 110}); }
  } else if (C.ph == 2) { C.k += dt; if (C.k > 1) C.on = false; }
}
static void sugarAI(float dt) {
  SugarT& C = sugar; O.mode = M_SUGAR;
  float side = O.x < C.x ? -1 : 1, hs = 6 + C.n * 3; O.tx = clampf(C.x + side * (hs + 30), 20, 300);
  if (fabsf(O.tx - O.x) < 3 && fabsf(O.vx) < .3f) {
    O.dir = -side; C.nib += dt;
    if (rnd(0, 1) < dt * 8) { Spark* s = sparks.add(); if (s) *s = {C.x + side * hs, AY - rnd(2, hs * 1.6f), side * rnd(.2f, .8f), rnd(-.8f, 0), .7f, {255, 255, 240}}; }
    if (C.nib > 1.2f) { C.nib = 0; C.n--; O.carry = CARRY_GRAIN; say("%s bites off a grain of sugar.", nm()); }
  }
}
static void antAI(float dt, float f) {
  if (O.mode == M_HOWL) sleepNow();  // lights out: the ant just heads down to the nest
  bool sleepy = !lights || S->energy < 6;
  // the leaf drifts down, swaying; it rests on the surface until picked up
  for (int i = 0; i < toys.n; i++) { Toy& p = toys[i]; if (p.kind == T_LEAF && !p.held && p.y < AY - 2) { p.y = min(AY - 2.f, p.y + p.vyr * f); p.x = clampf(p.x + sinf(t * 2.2f + p.ph) * .7f * f, 20, 300); } }
  updSugar(dt, f);
  if (O.mode == M_SLEEP) {
    if (O.carry == CARRY_LEAF) { int l = leafToy(); if (l >= 0) toys.erase(l); O.carry = CARRY_NONE; }
    if (O.carry) antStoreFood();
    if (!O.tripOn) antTrip(0, 1e9f, 0);
    else if (O.tripPath != 0) { if (O.tripPh == TR_WALK) O.tripOn = false; else if (O.tripPh != TR_UP) O.tripPh = TR_UP; }  // climb out of the store first
    if (lights && S->energy >= 95) { wake(); if (O.tripOn && O.tripPh != TR_WALK) O.tripPh = TR_UP; say("%s woke up and climbs out of the nest.", nm()); }
  } else if (sleepy) { sleepNow(); say("%s heads down the tunnel to the nest.", nm()); }
  else if (O.tripOn && O.tripPath == 0 && O.tripPh == TR_WAIT && O.tripW > 1e8f) O.tripPh = TR_UP;  // woken by the lights
  else if (O.mode == M_STARTLED || O.mode == M_EAT || O.mode == M_GROOM) { if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; } }
  else if (O.tripOn) {}  // busy in a tunnel
  else if (O.carry == CARRY_CRUMB || O.carry == CARRY_GRAIN) { O.mode = M_CARRY; antTrip(1, 1, 1); }
  else if (sugar.on && sugar.ph == 1 && O.carry != CARRY_LEAF) sugarAI(dt);
  else {
    int fd = -1, lf = leafToy();
    if (S->full <= 95 && !O.carry) { float bd = 1e9f; for (int i = 0; i < food.n; i++) if (food[i].y >= AY - 4) { float d = hypotf(food[i].x - O.x, food[i].y - O.y); if (d < bd) { bd = d; fd = i; } } }
    if (fd >= 0) {
      O.mode = M_HUNT; float d = sgn(food[fd].x - O.x); O.tx = clampf(food[fd].x - d * 30, 20, 300);
      if (fabsf(O.x + d * 30 - food[fd].x) < 6 && fabsf(O.vx) < .5f) { O.dir = d; food.erase(fd); O.carry = CARRY_CRUMB; O.mode = M_EAT; O.timer = .6f; say("%s grabs the crumb and carries it home.", nm()); }
    } else if (lf >= 0 && O.carry == CARRY_LEAF) {
      O.mode = M_PARADE; O.paradeT -= dt;
      if (fabsf(O.tx - O.x) < 4) O.tx = rnd(30, 290);
      if (O.paradeT <= 0) { O.carry = CARRY_NONE; toys[lf].held = false; toys[lf].y = AY - 2; pop(lf, {140, 230, 100}); O.timer = 1; say("%s puts the leaf down. What a parade!", nm()); }
    } else if (lf >= 0 && toys[lf].y >= AY - 3) {
      Toy& L = toys[lf]; O.mode = M_PLAY; float d = sgn(L.x - O.x); O.tx = clampf(L.x - d * 30, 20, 300);
      if (fabsf(O.x + d * 30 - L.x) < 7 && fabsf(O.vx) < .5f) { O.dir = d; L.held = true; O.carry = CARRY_LEAF; O.paradeT = rnd(6, 9); O.tx = rnd(30, 290); say("%s lifts the leaf high over its head.", nm()); }
    } else {
      if (O.mode == M_IDLE && O.timer <= 0) {
        float r = rnd(0, 1);
        if (r < .18f) { O.mode = M_GROOM; O.timer = 2.6f; say("%s cleans its antennae with a front leg.", nm()); }
        else if (r < .3f) { O.mode = M_EXPLORE; uint8_t P = rnd(0, 1) < .5f; antTrip(P, rnd(1.5f, 3), 0); say(P ? "%s goes down to check the food store." : "%s goes down to tidy the nest.", nm()); }
      }
      if (!O.tripOn && O.mode != M_GROOM) idleWander(24, 296, 0, 0);
    }
  }
  // walking: on the surface, then down a tunnel and back up again
  int n; const P2* P = tripPts(O.tripPath, n); float qx, qy, qa;
  if (O.tripOn && O.tripPh == TR_WALK) {
    O.tx = P[0].x;
    if (fabsf(O.tx - O.x) < 2.5f && fabsf(O.vx) < .6f) { O.x = O.tx; O.vx = 0; O.tripPh = TR_DOWN; pathAt(P, n, 1, qx, qy, qa); O.ang = qa; }
  }
  if (!O.tripOn || O.tripPh == TR_WALK) {
    float dx = O.tx - O.x; bool mv = fabsf(dx) > 2 && O.mode != M_EAT && O.mode != M_GROOM && O.mode != M_STARTLED;
    float spd = O.mode == M_HUNT || O.mode == M_PLAY ? 1.7f : O.mode == M_CARRY || O.mode == M_SLEEP ? 1.3f : O.mode == M_SUGAR ? 1.5f : O.mode == M_PARADE ? 1.1f : .9f;
    float tv = mv ? sgn(dx) * min(max(fabsf(dx) * .08f, .5f), spd) : 0;
    O.vx += (tv - O.vx) * min(1.f, .25f * f); O.x += O.vx * f;
    if (O.x < 20) { O.x = 20; O.vx = 0; } if (O.x > 300) { O.x = 300; O.vx = 0; }
    if (fabsf(O.vx) > .12f && O.mode != M_STARTLED) O.dir = sgn(O.vx);
    O.walk += fabsf(O.vx) * .3f * f; O.ax = O.x; O.ay = AY; O.ang = O.dir > 0 ? 0 : PI; O.ad = O.dir;
  } else {
    float sp = 1.05f * f;
    if (O.tripPh == TR_DOWN) { O.tripU += sp; O.walk += sp * .3f; if (O.tripU >= O.tripL) { O.tripU = O.tripL; O.tripPh = TR_WAIT; if (O.tripCb == 1) { antStoreFood(); O.tripCb = 0; } } }
    else if (O.tripPh == TR_WAIT) { O.tripW -= dt; if (O.tripW <= 0) O.tripPh = TR_UP; }
    else if (O.tripPh == TR_UP) {
      if (!O.tripTurned) { O.tripTurned = true; pathAt(P, n, O.tripU - 1, qx, qy, qa); O.ang = wrapA(qa + PI); }
      O.tripU -= sp; O.walk += sp * .3f;
      if (O.tripU <= 0) { O.tripOn = false; O.x = P[0].x; O.vx = 0; O.dir = cosf(O.ang) >= 0 ? 1 : -1; if (O.mode == M_EXPLORE) { O.mode = M_IDLE; O.timer = rnd(1, 3); } }
    }
    if (O.tripOn) {
      pathAt(P, n, clampf(O.tripU, 0, O.tripL - .01f), qx, qy, qa); O.ax = qx; O.ay = qy;
      if (O.tripPh != TR_WAIT) { float fa = O.tripPh == TR_UP ? qa + PI : qa; O.ang += wrapA(fa - O.ang) * min(1.f, dt * 7); }
      O.ad = cosf(O.ang) >= 0 ? 1 : -1; O.dir = O.ad;
    }
  }
  O.ug = O.tripOn && O.tripPh != TR_WALK;
  O.rear = clampf(O.rear + ((O.mode == M_STARTLED && !O.ug ? 1 : 0) - O.rear) * min(1.f, dt * 8), 0, 1);
  if (O.mode == M_STARTLED && !O.ug && rnd(0, 1) < dt * 14) { float c = cosf(O.ang); addSpark(O.ax - c * 30, O.ay - 6, -c * rnd(.6f, 1.6f), rnd(-1.4f, -.2f), {250, 240, 170}); }
  O.stillT = fabsf(O.vx) < .1f ? O.stillT + dt : 0; O.idleT = O.stillT;
  O.y = O.ay - 12;
}
