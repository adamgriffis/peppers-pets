// Simulation: stats, actions, and the three pets' behaviour.
// Ported from step(), octoAI(), wolfAI() and dragonAI() in emulator/index.html.
#include "world.h"
#include "ui.h"
#include "config.h"
#include "gfx.h"
#include "assets.h"
#include "audio.h"
#include "net.h"
#include "ui.h"
#include <stdarg.h>

PetKind kind = OCTO;
Stats pets[3] = {{80, 75, 90}, {80, 75, 90}, {80, 75, 90}};
Stats* S = &pets[0];
Pet O;
ColHist hist;
bool lights = true, holo = DEFAULT_HOLO, hudOn = DEFAULT_HUD, captionOn = DEFAULT_CAPTION;
float timeScale = DEFAULT_TIME_SCALE, t = 0;
Pool<Food, 12> food;
Pool<Toy, 6> toys;
Pool<Heart, 16> hearts;
Pool<Spark, 48> sparks;
Pool<Ink, 28> ink;
Pool<Bubble, 24> bubbles;
Pool<Zz, 8> zs;
Crab crabs[MAX_CRABS]; int nCrabs = 0, huntI = -1;
CamoSpot camo[6]; int camoN = 0;
char caption[96] = ""; float msgT = 0; bool captionHearts = false;
static float crabT = 0;
static uint32_t nextFoodId = 1;
extern void armsUpdate(float dt);   // draw.cpp
extern void wolfMouth(float& mx, float& my);  // draw.cpp
extern void playHowl();             // audio.cpp

float rnd(float a, float b) { return a + (esp_random() / 4294967296.0f) * (b - a); }
uint16_t rgbf(Col c, float k) {
  return rgb((int)clampf(c.r * k, 0, 255), (int)clampf(c.g * k, 0, 255), (int)clampf(c.b * k, 0, 255));
}
static const char* NAMES[3] = {PET_NAME_OCTOPUS, PET_NAME_WOLF, PET_NAME_DRAGON};
const char* nm() { return NAMES[kind]; }

static void say(const char* fmt, ...) {
  va_list ap; va_start(ap, fmt);
  vsnprintf(caption, sizeof caption, fmt, ap);
  va_end(ap);
  msgT = 3.5f; captionHearts = false;
  Serial.println(caption);
}

struct Txt { const char *food, *rest, *poked, *toy; };
static const Txt TXT[3] = {
  {"pellet", "curls up by the rock", "inked! Too many pokes.", "Bubbles! %s wants to pop them."},
  {"chunk of meat", "howls at the moon, then curls up by the den", "growls. Too many pokes!", "Ball! %s is off like a shot."},
  {"cricket", "heads for its burrow and settles down for the night", "flares a black beard and gapes. Too many pokes!", "A fly! %s is tracking it."},
};

// ---------- helpers ----------
static int nearestFood() {
  int b = -1; float bd = 1e9f;
  for (int i = 0; i < food.n; i++) { float d = hypotf(food[i].x - O.x, food[i].y - O.y); if (d < bd) { bd = d; b = i; } }
  return b;
}
static int nearestToy() {
  int b = -1; float bd = 1e9f;
  for (int i = 0; i < toys.n; i++) { float d = hypotf(toys[i].x - O.x, toys[i].y - O.y); if (d < bd) { bd = d; b = i; } }
  return b;
}
static void addSpark(float x, float y, float vx, float vy, Col c) {
  Spark* s = sparks.add(); if (s) { s->x = x; s->y = y; s->vx = vx; s->vy = vy; s->l = 1; s->c = c; }
}
static void idleWander(float lo, float hi, float yl, float yh) {
  if (O.mode != M_IDLE && O.mode != M_WANDER) { O.mode = M_IDLE; O.timer = rnd(1, 3); }
  if (O.mode == M_IDLE && O.timer <= 0) { O.mode = M_WANDER; O.tx = rnd(lo, hi); O.ty = rnd(yl, yh); O.timer = 8; }
  if (O.mode == M_WANDER && (hypotf(O.tx - O.x, wolfLike() ? 0 : O.ty - O.y) < 8 || O.timer <= 0)) { O.mode = M_IDLE; O.timer = rnd(2, 5); }
  if (O.mode == M_IDLE) { O.tx = O.x; O.ty = O.y; }
}
bool octoBedded() { return O.mode == M_SLEEP && hypotf(O.x - O.restX, O.y - 176) < 12; }
bool wolfBedded() { return fabsf(O.x - O.restX) < 5 && fabsf(O.vx) < .2f; }
bool dragonBedded() { return O.mode == M_SLEEP && fabsf(O.x - 112) < 5 && fabsf(O.vx) < .2f; }
float rockTop(float x) {
  float e = clampf((1 - fabsf((x - 244) / 58)) / .28f, 0, 1);
  return GY - 22 * e * e * (3 - 2 * e);
}
float groundY(float x) { return rockTop(x); }

// ---------- actions ----------
void sleepNow() {
  if (O.mode != M_SLEEP) { O.mode = M_SLEEP; O.restX = wolfLike() ? 60 : 250; }
}
static void wake() { O.mode = M_IDLE; O.timer = 1; }

void actFeed(float x) {
  if (O.mode == M_SLEEP) say("%s is asleep. The food will wait.", nm());
  else if (S->full > 95) say("%s is full and ignores the food.", nm());
  int n = x < 0 ? (wolfLike() ? 1 : 3) : 1;
  for (int i = 0; i < n; i++) {
    Food* p = food.add(); if (!p) break;
    p->x = clampf(x < 0 ? rnd(70, 250) : x, 12, 308);
    p->y = x < 0 ? rnd(-20, 0) : 8;
    p->vy = rnd(.28f, .4f) * (wolfLike() ? 2 : 1);
    p->ph = rnd(0, TAU); p->rest = 0; p->id = nextFoodId++;
  }
}
static void spawnCrab(bool manual);
void actPlay() {
  if (O.mode == M_SLEEP) { say("%s is asleep. Turn the lights on first.", nm()); return; }
  if (S->energy < 12) { say("%s is too tired to play.", nm()); return; }
  if (isDragon()) {
    toys.clear(); bool l = rnd(0, 1) < .5f; Toy* p = toys.add();
    p->kind = T_FLY; p->x = l ? -6 : 326; p->y = rnd(60, 120); p->r = 3; p->ph = rnd(0, TAU); p->life = 16;
  } else if (wolfLike()) {
    toys.clear(); bool l = O.x > 160; Toy* p = toys.add();
    p->kind = T_BALL; p->x = l ? 24 : 296; p->y = 110; p->vx = l ? 2.6f : -2.6f; p->vy = -3; p->r = 4;
  } else {
    spawnCrab(true);  // Play sends Pip a crab to hunt (crabs no longer wander in on their own)
    return;
  }
  say(TXT[kind].toy, nm());
}
static void setLights(bool on, bool bedtime = false) {
  lights = on;
  if (!on) {
    if (wolfLike() && O.mode != M_SLEEP) { O.mode = M_HOWL; O.timer = 2.4f; } else sleepNow();
    say("%s. %s %s.", bedtime ? "Bedtime" : "Lights out", nm(), TXT[kind].rest);
  } else if (O.mode == M_SLEEP || O.mode == M_HOWL) {
    if (S->energy > 25) { wake(); say("Good morning, %s.", nm()); }
    else say("%s is too tired to wake up yet.", nm());
  }
}
void actLights() { setLights(!lights); }
void clockLights(bool on) { if (on != lights) setLights(on, true); }

// ---------- love notes, weather and time away (net.cpp feeds these from main.cpp) ----------
static float noteAgain = 0; static int noteRepeats = 0; static char noteText[64] = "";
static void heartBurst(int n) {
  for (int i = 0; i < n; i++) { Heart* h = hearts.add(); if (!h) break; *h = {O.x + rnd(-24, 24), O.y - rnd(10, 40), rnd(.8f, 1.4f)}; }
}
Pool<Heart, 40> rainHearts;  // hearts falling from the top when a note arrives
static void heartRain(int n) {
  for (int i = 0; i < n; i++) { Heart* h = rainHearts.add(); if (!h) break; *h = {rnd(8, 312), rnd(-120, -6), rnd(.6f, 1)}; }  // l: speed
}
void showNote(const char* text) {
  strlcpy(noteText, text, sizeof noteText);
  heartRain(28); playChime();
  strlcpy(caption, text, sizeof caption); captionHearts = true; msgT = 9;
  Serial.printf("Love note: %s\n", text);
  heartBurst(6); O.joy = 1.5f; S->happy = clampf(S->happy + 10);
  noteRepeats = 2; noteAgain = 45;  // show it twice more, in case nobody was looking
}
static const char* sceneName() {
  static char b[32];
  if (isDragon()) return "the desert";
  if (isWolf()) { snprintf(b, sizeof b, "%s's forest", nm()); return b; }
  return "the water";
}
// The alarm clock: the lights come on and the pet wakes. Ash howls; the others beep (main.cpp repeats this).
void alarmRing(bool first) {
  if (first) { lights = true; if (O.mode == M_SLEEP) wake(); say("Wake up! Time to get up."); msgT = 8; }
  if (isWolf()) { if (O.mode != M_HOWL) { O.mode = M_HOWL; O.timer = 2.4f; } }  // entering the howl pose plays the howl
  else playAlarm();
}
void alarmStop() { say("Good morning! The alarm is off."); heartBurst(4); }
void sayWeather(int w) {
  static const char* const L[WX_COUNT] = {
    "The sky is clear over %s.", "Clouds roll over %s.", "Fog drifts over %s.", "A light drizzle falls on %s.",
    "It is raining on %s.", "Snow is falling on %s.", "A thunderstorm rolls over %s."};
  if (w >= 0 && w < WX_COUNT) say(L[w], sceneName());
}
// mins: how long the tank was off. The stats change as if the pets slept through it.
void applyAway(float mins) {
  mins = clampf(mins, 0, 720);
  for (auto& p : pets) {
    p.full = clampf(p.full - mins * AWAY_FULL_PER_MIN);
    p.happy = clampf(p.happy - mins * AWAY_HAPPY_PER_MIN);
    p.energy = clampf(p.energy + mins * AWAY_ENERGY_PER_MIN);
  }
  if (mins < 30) return;
  int h = (int)(mins / 60 + .5f), m = (int)mins;
  char away[24];
  if (mins < 60) snprintf(away, sizeof away, "%d minutes", m);
  else if (h == 1) snprintf(away, sizeof away, "an hour");
  else snprintf(away, sizeof away, "%d hours", h);
  say("%s missed you. You were away for %s.", nm(), away);
}

static void spawnCrab(bool manual) {
  if (wolfLike()) return;
  if (nCrabs >= MAX_CRABS) { if (manual) say("The tank is full of crabs!"); return; }
  bool l = rnd(0, 1) < .5f;
  crabs[nCrabs++] = {l ? -14.f : 334.f, 228 + rnd(-2, 2), l ? 1.f : -1.f, rnd(0, TAU), 0, rnd(.5f, .62f), 0, 0, l ? 1.f : -1.f};
  if (huntI < 0) huntI = 0;
  if (nCrabs > 1) { say("%d crabs in the tank!", nCrabs); return; }
  if (O.mode == M_SLEEP) say("A crab sneaks past while %s sleeps.", nm());
  else say("A crab scuttles in. %s has noticed.", nm());
}
void actCrab() {
  if (wolfLike()) { say("Crabs only live in the octopus tank."); return; }
  spawnCrab(true);
}
static void removeCrab(int i) {
  crabs[i] = crabs[--nCrabs];
  if (huntI == i) huntI = -1; else if (huntI == nCrabs) huntI = i;
}
static void eatCrab() {
  for (int i = 0; i < 10; i++) addSpark(crabs[huntI].x, crabs[huntI].y, rnd(-1.4f, 1.4f), rnd(-1.6f, .4f), {255, 110, 80});
  removeCrab(huntI); S->full = clampf(S->full + 30); S->happy = clampf(S->happy + 6);
  O.mode = M_EAT; O.timer = 1.5f; O.crabEat = 1.5f;
  say("%s caught the crab and eats it. Fullness up.", nm()); crunch(1);
}

// ---------- Feed and Play together: a surprise for each pet ----------
Jar jar; Rope rope; PoolT pool;
extern void armTip(int i, float& x, float& y);  // draw.cpp
static float jarTop() { return jar.y - JAR_H; }
void shrimpPos(float& x, float& y, float& d) {
  if (jar.held) { armTip(3, x, y); d = 1; return; }
  x = jar.x + 7 * sinf(t * .9f); y = jarTop() + 26 + 4 * sinf(t * 1.4f); d = cosf(t * .9f) > 0 ? 1 : -1;
}
// The jar: Pip works out the lid, eats the shrimp, then squeezes inside for a while.
static void dropJar() {
  if (jar.on) { say("There is already a jar in the tank."); return; }
  jar = Jar(); jar.on = true; jar.x = rnd(70, 200); jar.y = -4;
  say("A jar with a little shrimp inside sinks into the tank. %s is curious.", nm());
}
static void jarAI(float dt) {
  Jar& J = jar; float jt = jarTop(); O.mode = M_JAR;
  switch (J.ph) {
    case JP_APPROACH:
      O.tx = J.x; O.ty = jt - 25;
      if (hypotf(O.tx - O.x, O.ty - O.y) < 8) { J.ph = JP_TWIST; J.t = J.dur = rnd(4.5f, 6.5f); say("%s wraps his arms around the jar and tries to work out the lid.", nm()); }
      break;
    case JP_TWIST:  // fumbles for a while, then works it out and turns the lid in little twists
      O.tx = J.x; O.ty = jt - 25; J.t -= dt; J.prog = 1 - J.t / J.dur;
      if (J.prog > .45f) {
        if (!J.said) { J.said = true; say("%s has worked it out. He is twisting the lid!", nm()); }
        J.lidA += dt * 14 * max(0.f, sinf(t * 5)); J.lidUp = min(5.f, (J.prog - .45f) / .55f * 5);
      }
      if (J.t <= 0) { J.lidOff = true; J.lx = J.x; J.ly = jt - J.lidUp; J.lvx = (J.x > 160 ? -1 : 1) * rnd(.6f, .9f); J.lvy = -1.2f; J.ph = JP_REACH; J.t = 1.8f; say("Off comes the lid!"); }
      break;
    case JP_REACH:
      O.tx = J.x; O.ty = jt - 6; J.t -= dt; if (J.t < 1) J.held = true;
      if (J.t <= 0) {
        float x, y, d; shrimpPos(x, y, d);
        for (int i = 0; i < 8; i++) addSpark(x, y, rnd(-1, 1), rnd(-1.2f, .3f), {255, 140, 120});
        crunch(.4f); S->full = clampf(S->full + 12); S->happy = clampf(S->happy + 20);
        J.held = false; J.eaten = true; J.ph = JP_SQUEEZE; say("%s pulls out the shrimp and gobbles it up.", nm());
      }
      break;
    case JP_SQUEEZE:
      O.tx = J.x; O.ty = J.y - 12;
      if (hypotf(O.tx - O.x, O.ty - O.y) < 5) { J.ph = JP_INSIDE; J.t = rnd(5, 7); say("%s squeezes into the jar and makes himself at home.", nm()); }
      break;
    case JP_INSIDE: O.tx = J.x; O.ty = J.y - 12; J.t -= dt; if (J.t <= 0) { J.ph = JP_LEAVE; say("%s squeezes back out of the jar.", nm()); } break;
    case JP_LEAVE: O.tx = J.x; O.ty = jt - 50; if (O.y < jt - 40) { J.ph = JP_FADE; O.mode = M_IDLE; O.timer = 1; } break;
    default: break;
  }
}
static void updJar(float dt, float f) {
  Jar& J = jar; if (!J.on) return;
  if (J.ph == JP_SINK) { J.vy = min(J.vy + .05f * f, 2.4f); J.y += J.vy * f; if (J.y >= 234) { J.y = 234; J.ph = JP_APPROACH; } }
  if (J.lidOff && !J.lrest) { J.lvy += .04f * f; J.lx += J.lvx * f; J.ly += J.lvy * f; J.lvx *= powf(.98f, f); if (J.ly >= 232) { J.ly = 232; J.lrest = true; } }
  if (J.ph == JP_FADE) {
    J.fade -= dt * .5f;
    if (J.fade <= 0) { for (int i = 0; i < 10; i++) { Bubble* b = bubbles.add(); if (b) *b = {J.x + rnd(-20, 20), J.y - rnd(0, JAR_H), rnd(1, 2.6f), rnd(0, TAU)}; } J.on = false; }
  }
}
// The rope: tug of war with someone offscreen; Ash wins after 10 seconds.
static void dropRope() {
  if (rope.on) { say("The rope is already down."); return; }
  rope = Rope(); rope.on = true; rope.side = rnd(0, 1) < .5f ? -1 : 1; rope.x = rope.side > 0 ? rnd(200, 230) : rnd(90, 120);
  rope.ey = -8; rope.ax = rope.x; rope.ay = -2;
  say("A rope drops down from above. Someone wants to play tug of war with %s!", nm());
}
static void ropeAI() {
  Rope& R = rope; O.mode = M_TUG;
  if (R.ph == RP_WAIT) {
    O.tx = clampf(R.x - R.side * 44, 50, 270);
    if (fabsf(O.tx - O.x) < 4 && fabsf(O.vx) < .3f) { O.dir = R.side; R.ph = RP_PULL; R.t = 10; R.base = O.x; say("%s grabs the rope in his teeth and pulls!", nm()); }
  }
}
static void updRope(float dt, float f) {
  Rope& R = rope; if (!R.on) return;
  if (R.ph == RP_DROP) { R.ey = min(R.ey + 2.2f * f, GY - 48.f); if (R.ey >= GY - 48) R.ph = RP_WAIT; }
  else if (R.ph == RP_PULL) {
    R.t -= dt; R.k = min(1.f, R.k + dt * 1.6f);
    float fx = R.side > 0 ? 336 : -16, fy = GY - 62, e = min(1.f, .12f * f); R.ax += (fx - R.ax) * e; R.ay += (fy - R.ay) * e;
    if (R.t <= 0) {
      R.ph = RP_WON; R.t = 3; R.vx = -R.side * 3; R.vy = -1; S->happy = clampf(S->happy + 20); O.joy = 3; O.mode = M_HOWL; O.timer = 2.4f;
      say("%s gives one last heave and wins the tug of war!", nm());
    }
  } else if (R.ph == RP_WON) {
    R.t -= dt; R.ax += R.vx * f; R.ay += R.vy * f; R.vy += .15f * f; R.vx *= powf(.95f, f);
    if (R.ay > GY - 2) { R.ay = GY - 2; R.vy = 0; }
    if (R.t <= 0) R.ph = RP_FADE;
  } else if (R.ph == RP_FADE) { R.fade -= dt; if (R.fade <= 0) R.on = false; }
}
// The pool: Spike hops in and splashes about with the inflatable flamingo.
static void dropPool() {
  if (pool.on) { say("The pool is already out."); return; }
  pool = PoolT(); pool.on = true; pool.fx = pool.x + rnd(-20, 20); pool.fv = rnd(-.25f, .25f);
  say("A little paddling pool with an inflatable flamingo pops up. %s looks interested.", nm());
}
static void poolAI(float dt) {
  PoolT& P = pool; O.mode = M_POOL;
  switch (P.ph) {
    case PP_APPROACH:
      O.tx = P.x + P.side * 78;
      if (fabsf(O.tx - O.x) < 5 && fabsf(O.vx) < .4f) { O.dir = -P.side; P.ph = PP_HOP; O.jvy = 3.6f; say("%s climbs into the pool.", nm()); }
      break;
    case PP_HOP: O.tx = P.x; if (fabsf(O.x - P.x) < 6 && O.jy == 0) { P.ph = PP_SPLASH; P.t = 8; say("%s splashes around in the pool!", nm()); } break;
    case PP_SPLASH:
      P.t -= dt; O.tx = P.x + sinf(t * 1.3f) * 12;
      if (rnd(0, 1) < dt * 6) for (int i = 0; i < 4 && P.nd < 24; i++) P.d[P.nd++] = {O.x + rnd(-30, 30), GY - 11.f, rnd(-1.2f, 1.2f), -rnd(1.6f, 3)};
      if (rnd(0, 1) < dt * .7f && O.jy == 0) O.jvy = 1.8f;
      if (rnd(0, 1) < dt * .5f) O.dir = -O.dir;
      if (P.t <= 0) { P.ph = PP_OUT; S->happy = clampf(S->happy + 20); O.joy = 2; O.jvy = 3.6f; O.dir = P.side; say("%s hops out of the pool, dripping and happy.", nm()); }
      break;
    case PP_OUT: O.tx = P.x + P.side * 82; if (fabsf(O.tx - O.x) < 6 && O.jy == 0) { P.ph = PP_DEFLATE; O.mode = M_IDLE; O.timer = 1; } break;
    default: break;
  }
}
static void updPool(float dt, float f) {
  PoolT& P = pool; if (!P.on) return;
  if (P.ph == PP_APPEAR) { P.s = min(1.f, P.s + dt * 1.5f); if (P.s >= 1) P.ph = PP_APPROACH; }
  if (P.ph == PP_SPLASH) P.fv += rnd(-.06f, .06f) * f;
  for (int i = P.nd - 1; i >= 0; i--) { Drop& d = P.d[i]; d.vy += .15f * f; d.x += d.vx * f; d.y += d.vy * f; if (d.y > GY - 8 && d.vy > 0) P.d[i] = P.d[--P.nd]; }
  P.fx += P.fv * f; P.fv *= powf(.99f, f);
  if (fabsf(P.fx - P.x) > 36) { P.fx = P.x + sgn(P.fx - P.x) * 36; P.fv = -P.fv; }
  if (P.ph == PP_DEFLATE) { P.s -= dt * .8f; if (P.s <= 0) P.on = false; }
}
void actCombo() {
  if (isDragon()) dropPool(); else if (isWolf()) dropRope(); else dropJar();
}

static uint32_t taps[4]; static int tapN = 0;
static void petCentre(float& cx, float& cy) {
  cx = wolfLike() ? O.x + O.dir * 8 : O.x;
  cy = wolfLike() ? GY - 36 - O.jy : O.y + 4;
}
static void stroke(float x, float y) {
  float cx, cy; petCentre(cx, cy);
  if (O.mode == M_SLEEP) { Heart* h = hearts.add(); if (h) { h->x = cx; h->y = cy - 30; h->l = 1; } say("%s is asleep. Shh.", nm()); return; }
  uint32_t now = millis(); int k = 0;
  for (int i = 0; i < tapN; i++) if (now - taps[i] < 1600) taps[k++] = taps[i];
  tapN = k; if (tapN < 4) taps[tapN++] = now;
  if (tapN >= 4) {
    tapN = 0; O.mode = M_STARTLED; O.timer = 1.4f;
    if (wolfLike()) { O.dir = sgn(x - O.x); O.tx = clampf(O.x - O.dir * 70, 50, 270); }
    else {
      float a = atan2f(O.y - y, O.x - x); if (a == 0) a = -PI / 2;
      O.tx = clampf(O.x + cosf(a) * 110, 30, 290); O.ty = clampf(O.y + sinf(a) * 90, 40 + uiLift(), 180);
      for (int i = 0; i < 16; i++) { Ink* p = ink.add(); if (!p) break; *p = {O.x + rnd(-8, 8), O.y + rnd(0, 16), rnd(3, 7), rnd(.25f, .6f), rnd(-.4f, .4f), rnd(-.3f, .3f), 1}; }
    }
    S->happy = clampf(S->happy - 6); say("%s %s", nm(), TXT[kind].poked);
  } else {
    S->happy = clampf(S->happy + 6); O.flash = 1; O.joy = 1.2f;
    for (int i = 0; i < 2; i++) { Heart* h = hearts.add(); if (h) { h->x = cx + rnd(-12, 12); h->y = cy - 28; h->l = 1; } }
    say("%s likes that.", nm());
  }
}
// The PET button strokes the pet from just above, like a gentle tap.
void actPet() { float cx, cy; petCentre(cx, cy); stroke(cx, cy - 10); }
void tapAt(float x, float y) {
  y += uiLift();
  float cx, cy; petCentre(cx, cy);
  if (hypotf(x - cx, y - cy) < (wolfLike() ? 36 : 30)) stroke(x, y);
  else if (y < 225 + uiLift()) actFeed(x);
}

// ---------- camouflage spots, found from the reef backdrop ----------
static void addCol(Col& c, uint16_t v) {
  c.r += ((v >> 11) & 31) * 255 / 31.f; c.g += ((v >> 5) & 63) * 255 / 63.f; c.b += (v & 31) * 255 / 31.f;
}
void computeCamoSpots() {
  static CamoSpot cand[900]; int nc = 0;
  const uint16_t* A = art.reefScr; const uint16_t* B = art.reefHolo;
  for (int cy = 150; cy <= 204; cy += 4)
    for (int cx = 36; cx <= 284; cx += 4) {
      int n = 0, ok = 0, hn = 0; Col c{0, 0, 0}, h{0, 0, 0};
      for (int yy = cy - 14; yy <= cy + 14; yy += 2)
        for (int xx = cx - 14; xx <= cx + 14; xx += 2) {
          uint16_t v = A[yy * SCR_W + xx]; n++;
          float rr0 = ((v >> 11) & 31) * 255 / 31.f, gg0 = ((v >> 5) & 63) * 255 / 63.f, bb0 = (v & 31) * 255 / 31.f;
          if (!(bb0 > rr0 + 60) && (rr0 + gg0 + bb0) / 3 > 35) { ok++; addCol(c, v); }
          uint16_t w = B[yy * SCR_W + xx];
          float mx = max(max(((w >> 11) & 31) * 255 / 31.f, ((w >> 5) & 63) * 255 / 63.f), (w & 31) * 255 / 31.f);
          if (mx > 30) { hn++; addCol(h, w); }
        }
      if ((float)ok / n >= .8f && nc < 900) {
        CamoSpot& s = cand[nc++];
        s.x = cx; s.y = cy; s.s = (float)ok / n; s.c = {c.r / ok, c.g / ok, c.b / ok};
        s.hasH = hn > n * .3f; s.h = s.hasH ? Col{h.r / hn, h.g / hn, h.b / hn} : Col{0, 0, 0};
      }
    }
  // best coverage first, at least 40 px apart, at most 6
  camoN = 0;
  bool used[900] = {false};
  while (camoN < 6) {
    int best = -1;
    for (int i = 0; i < nc; i++) {
      if (used[i]) continue;
      if (best < 0 || cand[i].s > cand[best].s) best = i;
    }
    if (best < 0) break;
    used[best] = true;
    bool farOK = true;
    for (int k = 0; k < camoN; k++) if (hypotf(camo[k].x - cand[best].x, camo[k].y - cand[best].y) <= 40) farOK = false;
    if (farOK) camo[camoN++] = cand[best];
  }
}

// ---------- octopus ----------
static void eat(int i) {
  Food fd = food[i]; food.erase(i);
  S->full = clampf(S->full + 16); S->happy = clampf(S->happy + 2); O.mode = M_EAT; O.timer = wolfLike() ? 1 : .7f;
  for (int k = 0; k < 6; k++) addSpark(fd.x, fd.y, rnd(-1, 1), rnd(-1, .3f), {255, 190, 90});
  say("Yum. %s ate a %s.", nm(), TXT[kind].food);
}
static void pop(int i, Col c) {
  Toy ty = toys[i]; toys.erase(i);
  S->happy = clampf(S->happy + 7); S->energy = clampf(S->energy - 2); O.joy = .8f;
  for (int k = 0; k < 10; k++) addSpark(ty.x, ty.y, rnd(-1.4f, 1.4f), rnd(-1.4f, 1.4f), c);
}

static void octoAI(float dt, float f) {
  if (O.mode == M_SLEEP) { O.tx = O.restX; O.ty = 176; if (lights && S->energy >= 95) { wake(); say("%s woke up refreshed.", nm()); } }
  else if (!lights || S->energy < 6) { sleepNow(); say("%s dozed off.", nm()); }
  else if (O.mode == M_PANIC) {  // hides at the top of the tank until every crab has gone
    O.ty = 40 + uiLift(); O.tx = clampf(O.x, 60, 260);
    if (!nCrabs) { O.mode = M_IDLE; O.timer = 1; say("The crabs have gone. %s creeps back down.", nm()); }
  } else if (nCrabs > 5) {  // more than five crabs: panic, ink and flee upward
    O.mode = M_PANIC;
    for (int i = 0; i < 22; i++) { Ink* p = ink.add(); if (!p) break; *p = {O.x + rnd(-10, 10), O.y + rnd(0, 18), rnd(3, 8), rnd(.25f, .6f), rnd(-.5f, .5f), rnd(-.3f, .4f), 1}; }
    say("Too many crabs! %s panics, squirts ink and flees to the top.", nm());
  }
  else if (jar.on && jar.ph != JP_SINK && jar.ph != JP_FADE && O.mode != M_STARTLED) jarAI(dt);
  else if (O.mode == M_STARTLED || O.mode == M_EAT) { if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; } }
  else {
    int fd = S->full <= 95 ? nearestFood() : -1, ty = nearestToy();
    if (fd >= 0) {
      O.mode = M_HUNT; O.tx = food[fd].x; O.ty = food[fd].y - 14;
      if (hypotf(food[fd].x - O.x, food[fd].y - (O.y + 14)) < 11) eat(fd);
    } else if (huntI >= 0 && crabs[huntI].x > 4 && crabs[huntI].x < 316) {
      const Crab& crab = crabs[huntI];
      float cdx = crab.x - O.x, cd = hypotf(cdx, crab.y - (O.y + 14));
      if (O.mode != M_POUNCE) {
        O.mode = M_STALK; O.tx = crab.x - sgn(cdx) * 8; O.ty = crab.y - 60;
        if (cd < 88 && fabsf(cdx) < 50) { O.mode = M_POUNCE; O.timer = 1.3f; say("%s pounces!", nm()); }
      } else { O.tx = crab.x; O.ty = crab.y - 16; if (O.timer <= 0) O.mode = M_STALK; }
      if (cd < 17) eatCrab();
    } else if (ty >= 0) {
      O.mode = M_PLAY; O.tx = toys[ty].x; O.ty = toys[ty].y - 4;
      if (hypotf(toys[ty].x - O.x, toys[ty].y - O.y) < toys[ty].r + 16) pop(ty, {150, 240, 255});
    } else if (O.mode == M_CAMO) {
      const CamoSpot& sp = camo[O.spot]; O.tx = sp.x; O.ty = g.bgY(sp.y);
      bool near = hypotf(sp.x - O.x, g.bgY(sp.y) - O.y) < 8;
      O.camoK = clampf(O.camoK + (near ? dt * .6f : 0), 0, 1); if (near) O.camoT -= dt;
      if (O.blink > 1.8f) O.blink = rnd(.5f, 1.8f);
      if (O.camoT <= 0) { O.mode = M_IDLE; O.timer = rnd(2, 4); say("%s drops the disguise and goes back to exploring.", nm()); }
    } else if (O.mode == M_WALL) {  // exploring the side of the tank: clings to the glass, arms spread along it, and creeps up and down
      float wx = O.wallS < 0 ? 30 : 290;
      if (O.wallK > 0 || (fabsf(wx - O.x) < 8 && fabsf(O.wallY - O.y) < 12)) {
        O.wallK = clampf(O.wallK + dt * 1.2f, 0, 1); O.wallT -= dt;
        O.wallY = clampf(O.wallY + sinf(t * .35f + O.wallPh) * .8f * f * (.2f + 1.6f * max(0.f, sinf(t * 15.7f))), 60 + uiLift(), 170);  // moves in pulls, each time a set of arms has planted O.tx = O.x; O.ty = O.y;
      } else { O.tx = wx; O.ty = O.wallY; }
      if (O.wallT <= 0) { O.mode = M_IDLE; O.wallK = 0; O.timer = rnd(2, 4); say("%s lets go of the glass and swims off.", nm()); }
    } else {
      // hides about a fifth of the time
      if (O.nextHide < 0) O.nextHide = t + rnd(25, 45);
      if (O.mode == M_IDLE && O.timer <= 0 && t >= O.nextHide && rnd(0, 1) < .6f && camoN) {
        O.spot = (int)rnd(0, camoN) % camoN; O.mode = M_CAMO; O.camoK = 0; O.camoT = O.hideLen = rnd(9, 15); O.nextHide = t + O.hideLen * 5;
        say("%s settles against the reef and starts changing color to match it.", nm());
      }
      // and every so often goes to explore one of the side walls
      if (O.nextWall < 0) O.nextWall = t + rnd(8, 15);
      if (O.mode == M_IDLE && O.timer <= 0 && t >= O.nextWall && rnd(0, 1) < .5f) {
        O.mode = M_WALL; O.wallS = rnd(0, 1) < .5f ? -1 : 1; O.wallY = rnd(70 + uiLift(), 150); O.wallT = rnd(8, 13); O.wallK = 0; O.wallPh = rnd(0, TAU); O.nextWall = t + rnd(25, 45);
        say("%s swims over to explore the side of the tank.", nm());
      }
      if (O.mode != M_CAMO && O.mode != M_WALL) idleWander(40, 280, max(55, 46 + uiLift()), 175);
    }
  }
  // jet propulsion: thrust comes in pulses
  float dx = O.tx - O.x, dy = O.ty - O.y, d = hypotf(dx, dy); if (d == 0) d = 1;
  // close to his bed he stops jetting and just settles in (jetting at that range overshot, so he rocked to and fro all night)
  bool settle = (O.mode == M_SLEEP || (O.mode == M_JAR && jar.on && jar.ph != JP_LEAVE)) && d < 24, mv = d > 5 && O.mode != M_EAT && !settle;
  O.pulse += dt * (mv ? (O.mode == M_STARTLED || O.mode == M_POUNCE || O.mode == M_PANIC ? 11 : O.mode == M_STALK ? 3.5f : 7.5f) : 2.2f);
  // Before swimming down Pip turns over so the mantle leads (as a real octopus jets
  // mantle-first), and turns back upright once he stops or heads up again.
  bool down = mv && dy / d > .55f && O.mode != M_JAR && O.mode != M_STALK && O.mode != M_POUNCE && O.mode != M_CAMO && !octoBedded();
  float rotT = down ? (O.rot < 0 || (O.rot == 0 && dx < 0) ? -PI : PI) : O.mode == M_WALL && O.wallK > 0 ? -O.wallS * .95f : 0;  // on the glass he turns his arms toward it
  O.rot += (rotT - O.rot) * min(1.f, dt * 3.2f);
  if (fabsf(O.rot - rotT) < .01f) O.rot = rotT;
  bool aligned = fabsf(O.rot - rotT) < .35f;
  if (mv && aligned) {
    float s = max(0.f, sinf(O.pulse)), k;
    switch (O.mode) { case M_STARTLED: k = 1.9f; break; case M_PANIC: k = 1.7f; break; case M_POUNCE: k = 2; break; case M_STALK: k = .5f; break; case M_HUNT: k = .85f; break; case M_PLAY: k = .8f; break; default: k = .55f; }
    float th = s * s * k; O.vx += dx / d * th * f; O.vy += dy / d * th * f;
  }
  if (O.mode == M_CAMO && O.camoK > 0) {
    O.vx = O.vy = 0; const CamoSpot& sp = camo[O.spot];
    O.x += (sp.x - O.x) * min(1.f, .08f * f); O.y += (g.bgY(sp.y) - O.y) * min(1.f, .08f * f);
  } else if (O.mode == M_JAR && jar.on && jar.ph == JP_INSIDE) {
    O.vx = O.vy = 0; O.x += (jar.x - O.x) * min(1.f, .1f * f); O.y += (jar.y - 12 - O.y) * min(1.f, .1f * f);
  } else if (O.mode == M_WALL && O.wallK > 0) {
    O.vx = O.vy = 0; O.x += ((O.wallS < 0 ? 30 : 290) - O.x) * min(1.f, .08f * f); O.y += (O.wallY - O.y) * min(1.f, .12f * f);
  } else O.vy += sinf(t * 1.6f) * .012f * f * (O.mode == M_SLEEP ? .3f : 1);
  float dr = powf(settle ? .8f : .9f, f); O.vx *= dr; O.vy *= dr; O.x += O.vx * f; O.y += O.vy * f;
  if (settle) { float e = min(1.f, .03f * f); O.x += dx * e; O.y += dy * e; }
  if (O.x < 30) { O.x = 30; O.vx = 0; } if (O.x > 290) { O.x = 290; O.vx = 0; } float top = 38 + uiLift(); if (O.y < top) { O.y += (top - O.y) * min(1.f, .2f * f); O.vy = max(0.f, O.vy); }
  O.crabEat = max(0.f, O.crabEat - dt);
  float ymax = O.mode == M_JAR ? 224 : O.mode == M_POUNCE || O.crabEat > 0 || O.mode == M_CAMO ? 212 : 182;
  if (O.y > ymax) { O.y += (ymax - O.y) * min(1.f, .12f * f); O.vy = min(O.vy, 0.f); }
  float spd = hypotf(O.vx, O.vy);
  O.sw += (((spd > .35f || (mv && O.mode != M_STALK)) && !octoBedded() && O.mode != M_POUNCE ? 1 : 0) - O.sw) * min(1.f, dt * 3);
  if (spd > .25f) O.hd = atan2f(-O.vy, -O.vx);
  O.lean += (clampf(O.vx * 1.4f, -1, 1) - O.lean) * .1f * f;
  // At rest Pip drifts slowly through bright colours (a new one every 10 to 16 s, a little
  // faster when happy); deep red when pouncing, sandy when stalking, white when scared.
  // Bright colours only; the drab ones are kept for hiding (camouflage) and hunting.
  static const Col PAL[] = {{214, 52, 40}, {234, 122, 48}, {242, 172, 64}, {238, 112, 112}, {176, 60, 152},
                            {124, 72, 186}, {70, 132, 206}, {40, 170, 170}, {200, 70, 60}, {226, 90, 140}};
  static int palI = 0; static float palT = 0;
  palT -= dt;
  if (palT <= 0) { int n; do n = (int)rnd(0, 10) % 10; while (n == palI); palI = n; palT = S->happy > 75 ? rnd(7, 11) : rnd(10, 16); }
  Col tc = PAL[palI]; O.mot = .6f;
  if (octoBedded()) { tc = mix({204, 150, 128}, {170, 70, 48}, powf(max(0.f, sinf(t * .6f)), 10)); O.mot = .25f; }
  else if (O.mode == M_STARTLED) { tc = {240, 176, 150}; O.mot = .1f; }  // pale flush (not white)
  else if (O.mode == M_PANIC) { tc = {96, 34, 44}; O.mot = .2f; }  // dark with fright
  else if (O.mode == M_STALK) { tc = {156, 128, 92}; O.mot = 1; }
  else if (O.mode == M_POUNCE) { tc = {120, 28, 22}; O.mot = .3f; }
  else if (S->full < 25) O.mot = .5f;
  else if (S->happy < 30) O.mot = .4f;
  else if (S->happy > 75) O.mot = .75f;
  if (O.mode == M_CAMO && O.spot >= 0) {
    const CamoSpot& sp = camo[O.spot];
    Col cc = holo ? (sp.hasH ? sp.h : Col{sp.c.r * .4f, sp.c.g * .4f, sp.c.b * .4f}) : sp.c;
    tc = mix(tc, cc, O.camoK); O.mot = .6f + .4f * O.camoK;
  }
  if (O.flash > 0) tc = mix(tc, {205, 60, 48}, O.flash);
  O.col = mix(O.col, tc, min(1.f, dt * 6));
  // history ring for colAt()
  if (hist.n == 64) { memmove(hist.t, hist.t + 1, 63 * sizeof(float)); memmove(hist.c, hist.c + 1, 63 * sizeof(Col)); hist.n = 63; }
  hist.t[hist.n] = t; hist.c[hist.n] = O.col; hist.n++;
  while (hist.n > 2 && t - hist.t[0] > 1.8f) { memmove(hist.t, hist.t + 1, (hist.n - 1) * sizeof(float)); memmove(hist.c, hist.c + 1, (hist.n - 1) * sizeof(Col)); hist.n--; }
}

// ---------- wolf ----------
static void grabBall(Toy& b, bool caught) { b.held = true; b.hold = 2.6f; b.lift = caught ? 1 : 0; b.gx = b.x; b.gy = b.y; b.vx = b.vy = 0; O.joy = .8f; }
static void wolfAI(float dt, float f) {
  if (O.mode == M_SLEEP) { O.tx = O.restX; if (fabsf(O.vx) < .1f) O.dir = 1; if (lights && S->energy >= 95) { wake(); say("%s woke up refreshed.", nm()); } }
  else if (O.mode == M_HOWL) { O.tx = O.x; if (O.timer <= 0) { if (lights) { O.mode = M_IDLE; O.timer = rnd(1, 3); } else sleepNow(); } }
  else if (!lights || S->energy < 6) { sleepNow(); say("%s dozed off.", nm()); }
  else if (O.mode == M_STARTLED || O.mode == M_EAT) { if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; } }
  else if (isWolf() && rope.on && (rope.ph == RP_WAIT || rope.ph == RP_PULL)) ropeAI();
  else {
    int fd = S->full <= 95 ? nearestFood() : -1;
    if (fd >= 0) {
      Food& p = food[fd];
      O.mode = M_HUNT; float d = sgn(p.x - O.x); O.tx = clampf(p.x - d * 44, 50, 270); if (fabsf(O.tx - O.x) < 4) O.dir = d;
      if (p.y >= GY - 5 && fabsf(O.x + d * 44 - p.x) < 16 && fabsf(O.vx) < .6f) { O.dir = d; eat(fd); }
    } else if (toys.n) {
      Toy& ty = toys[0]; O.mode = M_PLAY;
      if (ty.held) {
        O.tx = O.x; ty.hold -= dt; ty.lift = min(1.f, ty.lift + dt * 4);
        if (ty.hold <= 0) { pop(0, {220, 255, 120}); say("%s drops the ball and wags. Good game!", nm()); }
      } else {
        float d = sgn(ty.x - O.x); O.tx = clampf(ty.x - d * 40, 50, 270); if (fabsf(O.tx - O.x) < 4 && O.jy == 0) O.dir = d;
        float mx, my; wolfMouth(mx, my);
        if (O.jy == 0 && fabsf(ty.x - mx) < 28 && ty.y < GY - 56 && ty.vy > 0) O.jvy = 4.4f;
        if (ty.y < GY - ty.r - 2 && hypotf(ty.x - mx, ty.y - my) < ty.r + 9) { grabBall(ty, true); say("%s caught it in midair!", nm()); }
        else if (ty.y >= GY - ty.r - .5f && fabsf(ty.vy) < .8f && O.jy == 0 && fabsf(ty.vx) < 1.2f && fabsf(ty.x - mx) < 10) { O.dir = d; grabBall(ty, false); say("%s picks up the ball.", nm()); }
      }
    } else {
      idleWander(60, 260, 0, 0);
      if (O.dayHowlT < 0) O.dayHowlT = rnd(30, 60);
      O.dayHowlT -= dt;
      if (O.dayHowlT <= 0 && O.mode == M_IDLE && O.stillT > 1) { O.dayHowlT = rnd(45, 100); O.mode = M_HOWL; O.timer = 2.4f; say("%s lets out a happy howl.", nm()); }
    }
  }
  float dx = O.tx - O.x; bool mv = fabsf(dx) > 3 && O.mode != M_EAT && O.mode != M_HOWL;
  float spd = O.mode == M_HUNT ? 2.2f : O.mode == M_PLAY ? 2.8f : O.mode == M_STARTLED ? 3 : 1;
  float tv = mv ? sgn(dx) * min(max(fabsf(dx) * .08f, .7f), spd) : 0;
  O.vx += (tv - O.vx) * min(1.f, .2f * f); O.x += O.vx * f;
  // tug of war: the far end yanks him toward the edge, he digs in and drags it back, and slowly wins ground
  if (O.mode == M_TUG && rope.on && rope.ph == RP_PULL) {
    Rope& R = rope; float el = 10 - R.t, ox = O.x;
    O.x = clampf(R.base + R.side * ((9 * sinf(el * 1.9f) + 5 * sinf(el * 4.7f + 1)) * R.k - el * 2.2f), 50, 270);
    O.vx = (O.x - ox) / max(f, .01f); O.dir = R.side; R.scroll += O.x - ox;
  }
  if (O.x < 50) { O.x = 50; O.vx = 0; } if (O.x > 270) { O.x = 270; O.vx = 0; }
  if (fabsf(O.vx) > .15f && O.mode != M_STARTLED && !(O.mode == M_TUG && rope.ph == RP_PULL)) O.dir = sgn(O.vx);  // walks round to the rope facing forward, then turns to grab it
  O.walk += fabsf(O.vx) * .2f * f;
  if (O.jy > 0 || O.jvy > 0) { O.jy += O.jvy * f; O.jvy -= .25f * f; if (O.jy <= 0) { O.jy = 0; O.jvy = 0; } }
  O.idleT = O.mode == M_IDLE && fabsf(O.vx) < .1f ? O.idleT + dt : 0;
  O.stillT = fabsf(O.vx) < .1f && O.jy == 0 ? O.stillT + dt : 0;
  O.wag += dt * (O.joy > 0 || S->happy > 70 ? 15 : 6);
  O.y = GY - 32 - O.jy;
  if (O.mode == M_HOWL && O.prevMode != M_HOWL) playHowl();
  O.prevMode = O.mode;
}

// ---------- bearded dragon ----------
static int foodById(uint32_t id) { for (int i = 0; i < food.n; i++) if (food[i].id == id) return i; return -1; }
static void dragonAI(float dt, float f) {
  if (O.mode == M_HOWL) sleepNow();
  O.tongue -= dt;
  // crickets hop about on the sand, sometimes away from the dragon
  for (int i = 0; i < food.n; i++) {
    Food& p = food[i]; float fy = groundY(p.x) - 3;
    if (p.y >= fy - 1.5f) {
      p.y = fy; p.vy = 0; p.vx = 0; if (p.hop < 0) p.hop = rnd(.6f, 2); p.hop -= dt;
      if (p.hop <= 0) {
        p.hop = rnd(.9f, 2.6f); bool near = fabsf(p.x - O.x) < 60 && rnd(0, 1) < .5f;
        p.vx = near ? sgn(p.x - O.x) * rnd(1.2f, 2) : rnd(-1.6f, 1.6f); p.vy = -rnd(1.8f, 2.6f); p.y = fy - 1; p.d = sgn(p.vx);
      }
    } else { p.x = clampf(p.x + p.vx * f, 24, 300); if (p.y > fy) { p.y = fy; p.vy = 0; } }
  }
  // the fly zigzags and leaves if not caught
  for (int i = toys.n - 1; i >= 0; i--) {
    Toy& p = toys[i]; if (p.kind != T_FLY) continue;
    p.life -= dt; p.wt -= dt;
    if (p.life < 0) { p.wx = p.x < 160 ? -40 : 360; p.wy = -40; }
    else if (p.wt <= 0) { p.wt = rnd(.8f, 1.6f); p.wx = rnd(30, 290); p.wy = rnd(0, 1) < .5f ? rnd(GY - 40, GY - 22) : rnd(50, 140); }
    p.vx += ((p.wx - p.x) * .006f + rnd(-.25f, .25f)) * f; p.vy += ((p.wy - p.y) * .006f + rnd(-.25f, .25f)) * f;
    float dm = powf(.9f, f); p.vx *= dm; p.vy *= dm; p.x += p.vx * f; p.y += p.vy * f;
    if (p.life < 0 && (p.x < -20 || p.x > 340 || p.y < -20)) { toys.erase(i); say("The fly got away."); }
  }
  int fl = -1; for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_FLY && toys[i].life > 0) { fl = i; break; }
  bool anyFly = false; for (int i = 0; i < toys.n; i++) if (toys[i].kind == T_FLY) anyFly = true;
  if (!anyFly && !(O.tongue > 0)) O.hasAim = false;
  bool st = O.mode == M_STARTLED; float hx = O.x + O.dir * 48, hy = groundY(O.x) - 15 - O.jy;
  if (O.mode == M_SLEEP) {
    O.tx = 112; if (fabsf(O.vx) < .1f) O.dir = 1;
    if (lights && S->energy >= 95) { wake(); O.mode = M_BASK; O.baskT = rnd(8, 12); say("%s wakes up cold and heads for the basking rock.", nm()); }
  } else if (!lights || S->energy < 6) { sleepNow(); say("%s dozed off.", nm()); }
  else if (st || O.mode == M_EAT) { if (O.timer <= 0) { O.mode = M_IDLE; O.timer = 1; } }
  else if (pool.on && pool.ph != PP_APPEAR && pool.ph != PP_DEFLATE) poolAI(dt);
  else {
    int fd = -1;
    if (S->full <= 95 && food.n) {
      fd = foodById(O.prey);
      if (fd < 0) { float bd = 1e9f; for (int i = 0; i < food.n; i++) { float dd = fabsf(food[i].x - hx) + fabsf(food[i].y - hy) * .5f; if (dd < bd) { bd = dd; fd = i; } } O.prey = food[fd].id; }
    }
    if (fd >= 0) {
      Food& p = food[fd];
      O.mode = M_HUNT; float d = sgn(p.x - O.x); O.tx = clampf(p.x - d * 46, 56, 275); if (fabsf(O.tx - O.x) < 5) O.dir = d;
      if (fabsf(p.y - (groundY(p.x) - 3)) < 6 && fabsf(O.x + d * 47 - p.x) < 13 && fabsf(O.vx) < 1) { O.dir = d; O.tg[0] = p.x; O.tg[1] = p.y; O.tongue = .24f; eat(fd); crunch(.6f, .18f); O.timer = .9f; }
    } else if (fl >= 0) {
      Toy& fy = toys[fl];
      O.mode = M_PLAY; float d = sgn(fy.x - O.x); O.tx = clampf(fy.x - d * 48, 56, 275); if (fabsf(O.tx - O.x) < 6) O.dir = d;
      // the head lines up on the fly first; the tongue fires once it is aimed
      float px = O.x + O.dir * 25, py = groundY(O.x) - 13 - O.jy, fx = (fy.x - px) * O.dir;
      float aimT = fx > 2 ? clampf(atan2f(fy.y - py, fx), -.9f, .4f) : -.38f;
      if (!O.hasAim) { O.aim = -.04f; O.hasAim = true; }
      O.aim += (aimT - O.aim) * min(1.f, dt * 7); bool lined = fx > 2 && fabsf(O.aim - aimT) < .1f;
      if (O.jy == 0 && O.dir == d && lined && hypotf(fy.x - px, fy.y - py) < 46) {
        O.jvy = 2.4f; O.tg[0] = fy.x; O.tg[1] = fy.y; O.tongue = .24f; pop(fl, {255, 226, 140}); say("%s snapped up the fly!", nm()); crunch(.4f, .18f);
      }
    } else if (O.mode == M_BASK) { O.tx = 236; O.baskT -= dt; if (O.baskT <= 0) { O.mode = M_IDLE; O.timer = rnd(2, 4); } }
    else if (O.mode == M_BOB || O.mode == M_WAVE) { O.tx = O.x; if (O.timer <= 0) { O.mode = M_IDLE; O.timer = rnd(2, 4); } }
    else {
      if (O.mode == M_IDLE && O.timer <= 0) {
        float r = rnd(0, 1);
        if (r < .3f) { O.mode = M_BASK; O.baskT = rnd(9, 15); say("%s climbs up to bask on the warm rock.", nm()); }
        else if (r < .42f) { O.mode = M_BOB; O.timer = 1.5f; say("%s bobs its head. That means \"my rock\".", nm()); }
        else if (r < .5f) { O.mode = M_WAVE; O.timer = 2.2f; say("%s waves an arm, a lizard way of saying \"I come in peace\".", nm()); }
      }
      if (O.mode != M_BASK && O.mode != M_BOB && O.mode != M_WAVE) idleWander(50, 280, 0, 0);
    }
  }
  // lizards move in short dashes with pauses
  float dx = O.tx - O.x; bool mv = fabsf(dx) > 3 && O.mode != M_EAT && O.mode != M_BOB && O.mode != M_WAVE;
  O.gait += dt; bool dash = O.mode == M_HUNT || O.mode == M_PLAY || O.mode == M_STARTLED || O.mode == M_SLEEP || O.mode == M_POOL || fmodf(O.gait, 1.7f) < 1.15f;
  float spd = O.mode == M_HUNT ? 2.3f : O.mode == M_PLAY || O.mode == M_POOL ? 2.6f : O.mode == M_STARTLED ? 3.2f : 1.4f;
  float tv = mv && dash ? sgn(dx) * min(max(fabsf(dx) * .09f, .7f), spd) : 0;
  O.vx += (tv - O.vx) * min(1.f, .3f * f); O.x += O.vx * f;
  if (O.x < 56) { O.x = 56; O.vx = 0; } if (O.x > 275) { O.x = 275; O.vx = 0; }
  if (fabsf(O.vx) > .15f && !st) O.dir = sgn(O.vx);
  O.walk += fabsf(O.vx) * .24f * f;
  if (O.jy > 0 || O.jvy > 0) { O.jy += O.jvy * f; O.jvy -= .25f * f; if (O.jy <= 0) { O.jy = 0; O.jvy = 0; } }
  O.stillT = fabsf(O.vx) < .1f ? O.stillT + dt : 0; O.idleT = O.stillT;
  bool onRock = fabsf(O.x - 236) < 16; float k = min(1.f, dt * 5);
  O.ht = clampf(O.ht + dt * (O.mode == M_BASK && onRock && lights ? .07f : dragonBedded() ? -.012f : -.005f), .1f, 1);
  O.bd += ((st ? 1 : O.mode == M_BOB ? .55f : 0) - O.bd) * k;
  O.bk += ((st ? 1 : O.mode == M_BOB ? .6f : S->happy < 30 || S->full < 25 ? .35f : 0) - O.bk) * min(1.f, dt * 2.5f);
  O.gape += ((st || (O.mode == M_BASK && onRock && O.ht > .85f && sinf(t * .7f) > .3f) ? 1 : 0) - O.gape) * k;
  O.y = groundY(O.x) - 12 - O.jy;
}

// ---------- step ----------
void step(float dt) {
  t += dt; float f = dt * 30, m = dt / 60 * timeScale; bool asleep = O.mode == M_SLEEP;
  float sk = asleep ? .1f : 1;  // asleep, hunger and boredom build ten times slower, so a night's sleep does not empty the meters
  S->full = clampf(S->full - 1.0f * sk * m);
  S->happy = clampf(S->happy - (.7f + (S->full < 25 ? .8f : 0) + (S->energy < 20 ? .4f : 0)) * sk * m);
  S->energy = clampf(S->energy + (asleep ? 4 : -.6f) * m);
  O.timer -= dt; O.flash = max(0.f, O.flash - dt * 1.2f); O.joy -= dt;
  if (isDragon()) dragonAI(dt, f); else if (wolfLike()) wolfAI(dt, f); else { octoAI(dt, f); armsUpdate(dt); }
  float lkx = O.tx, lky = O.ty; int nf = nearestFood(), nt = nearestToy();
  if (nf >= 0) { lkx = food[nf].x; lky = food[nf].y; } else if (nt >= 0) { lkx = toys[nt].x; lky = toys[nt].y; }
  O.lx += (clampf((lkx - O.x) / 40, -1, 1) - O.lx) * .15f * f; O.ly += (clampf((lky - O.y) / 40, -1, 1) - O.ly) * .15f * f;
  O.blink -= dt; if (O.blink < 0) { O.bl = .13f; O.blink = rnd(2, 5); } O.bl -= dt;

  float floorY = wolfLike() ? GY - 3 : 226;
  for (int i = 0; i < food.n; i++) {
    Food& p = food[i];
    if (p.y < floorY) { if (wolfLike()) p.vy += .12f * f; p.y = min(floorY, p.y + p.vy * f); if (!wolfLike()) p.x += sinf(t * 2 + p.ph) * .25f * f; }
    else p.rest += dt;
  }
  for (int i = food.n - 1; i >= 0; i--) if (food[i].rest > (wolfLike() ? 20 : 6)) food.erase(i);
  for (int i = 0; i < toys.n; i++) {
    Toy& p = toys[i];
    if (p.kind == T_BALL && p.held) { float mx, my; wolfMouth(mx, my); float k = p.lift; p.x = p.gx + (mx - p.gx) * k; p.y = p.gy + (my - p.gy) * k; p.vx = p.vy = 0; }
    else if (p.kind == T_BALL) {
      p.vy += .22f * f; p.x += p.vx * f; p.y += p.vy * f;
      if (p.y > GY - p.r) { p.y = GY - p.r; p.vy *= -.68f; p.vx *= .88f; if (fabsf(p.vy) < .7f) p.vy = 0; }
      if (p.x < 6 || p.x > 314) { p.vx *= -1; p.x = clampf(p.x, 6, 314); }
      if (p.vy == 0) { p.vx *= powf(.96f, f); if (fabsf(p.vx) < .05f) p.vx = 0; }
    } else if (p.kind == T_BUBBLE) { p.x += sinf(t * .7f + p.ph) * .3f * f; p.y += cosf(t * .9f + p.ph) * .2f * f; }
  }
  if (!wolfLike() && !(O.mode == M_CAMO && O.camoK > .3f)) {
    O.bub -= dt;
    if (O.bub < 0) { O.bub = O.mode == M_SLEEP ? rnd(3, 6) : rnd(.8f, 2.2f); Bubble* b = bubbles.add(); if (b) *b = {O.x - O.lean * 10 + rnd(-6, 6), O.y - 28, rnd(1, 2.6f), rnd(0, TAU)}; }
  }
  // The crabs: Pip hunts one at a time; during a panic they all march off the far side.
  bool panic = O.mode == M_PANIC;
  for (int i = nCrabs - 1; i >= 0; i--) {
    Crab& crab = crabs[i];
    bool hunted = i == huntI && (O.mode == M_STALK || O.mode == M_POUNCE), near = hunted && fabsf(crab.x - O.x) < 50; crab.age += dt;
    if (panic) { crab.dir = crab.d0; crab.pause = 0; }
    if (crab.pause > 0 && !near) crab.pause -= dt;
    else { crab.x += crab.dir * (near ? .95f : panic ? crab.spd * 2.5f : crab.spd) * f; crab.ph += dt * (near ? 22 : 14); if (!hunted && !panic && rnd(0, 1) < dt * .35f) crab.pause = rnd(.3f, 1.2f); }
    if (near) crab.dir = sgn(crab.x - O.x);
    if (crab.age < 7 && !panic) crab.x = clampf(crab.x, crab.age < 2 ? -20 : 14, crab.age < 2 ? 340 : 306);
    if (crab.x < -24 || crab.x > 344) { if (hunted) { O.mode = M_IDLE; O.timer = 1; say("The crab got away."); } removeCrab(i); }
  }
  if (huntI < 0 && nCrabs) {  // next target: the crab nearest Pip
    huntI = 0;
    for (int i = 1; i < nCrabs; i++) if (fabsf(crabs[i].x - O.x) < fabsf(crabs[huntI].x - O.x)) huntI = i;
  }
  updJar(dt, f); updRope(dt, f); updPool(dt, f);
  for (int i = 0; i < bubbles.n; i++) { bubbles[i].y -= .55f * f; bubbles[i].x += sinf(t * 3 + bubbles[i].ph) * .2f * f; }
  for (int i = bubbles.n - 1; i >= 0; i--) if (bubbles[i].y < -6) bubbles.erase(i);
  for (int i = 0; i < hearts.n; i++) { hearts[i].y -= .5f * f; hearts[i].l -= dt * .7f; }
  for (int i = 0; i < sparks.n; i++) { Spark& s = sparks[i]; s.x += s.vx * f; s.y += s.vy * f; s.l -= dt * 1.6f; }
  for (int i = 0; i < ink.n; i++) { Ink& k = ink[i]; k.r += k.vr * f * .5f; k.x += k.vx * f; k.y += k.vy * f; k.l -= dt * .32f; }
  bool bedded = isDragon() ? dragonBedded() : wolfLike() ? wolfBedded() : octoBedded();
  if (O.mode == M_SLEEP && bedded) {
    O.zz -= dt;
    if (O.zz < 0) { O.zz = 1.5f; Zz* z = zs.add(); if (z) *z = {O.x + (wolfLike() ? O.dir * 20 : 12), O.y - (wolfLike() ? 4 : 26), 1}; }
  }
  for (int i = 0; i < zs.n; i++) { zs[i].y -= .35f * f; zs[i].x += .15f * f; zs[i].l -= dt * .45f; }
  for (int i = hearts.n - 1; i >= 0; i--) if (hearts[i].l <= 0) hearts.erase(i);
  for (int i = rainHearts.n - 1; i >= 0; i--) { Heart& h = rainHearts[i]; h.y += (.9f + h.l * 1.3f) * f; h.x += sinf(t * 2 + i) * .3f * f; if (h.y > 250) rainHearts.erase(i); }
  for (int i = sparks.n - 1; i >= 0; i--) if (sparks[i].l <= 0) sparks.erase(i);
  for (int i = ink.n - 1; i >= 0; i--) if (ink[i].l <= 0) ink.erase(i);
  for (int i = zs.n - 1; i >= 0; i--) if (zs[i].l <= 0) zs.erase(i);
  if (msgT > 0) msgT -= dt;
  // A note sent from the website shows twice more after it arrives.
  if (noteRepeats > 0 && (noteAgain -= dt) <= 0) {
    strlcpy(caption, noteText, sizeof caption); captionHearts = true; msgT = 9; heartBurst(3); heartRain(12);
    noteRepeats--; noteAgain = 45;
  }
  // Every couple of minutes, the tank's built-in note, framed by hearts.
  static float loveT = 90;
  loveT -= dt;
  if (loveT <= 0) {
    if (noteRepeats > 0) loveT = 30;  // a sent note is still showing: wait
    else { say("%s", builtInNote()); captionHearts = true; msgT = 6; loveT = rnd(110, 150); }
  }
}

void setPet(PetKind k) {
  kind = k; S = &pets[k];
  food.clear(); toys.clear(); hearts.clear(); ink.clear(); sparks.clear(); bubbles.clear(); zs.clear(); nCrabs = 0; huntI = -1; jar.on = rope.on = pool.on = false;
  O = Pet();
  O.y = wolfLike() ? GY - 32 : 110; O.mode = lights ? M_IDLE : M_SLEEP; O.restX = wolfLike() ? 84 : 250;
  hist.n = 0;
  say("%s is here.", nm());
}

void resetPet() {
  *S = {80, 75, 90};
  O.x = 160; food.clear(); toys.clear();
  lights = true; wake();
  say("%s is fresh and new.", nm());
}

void worldInit() {
  crabT = rnd(30, 60);
  computeCamoSpots();
  setPet(kind);
}
