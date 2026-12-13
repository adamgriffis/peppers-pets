// Pet state and simulation, ported from the emulator's script (emulator/index.html).
// Names follow the emulator so the two can be read side by side.
#pragma once
#include <Arduino.h>
#include <math.h>

#define TAU 6.28318530718f
#define GY 214  // ground line for the wolf and the dragon

enum PetKind : uint8_t { OCTO = 0, WOLF = 1, DRAGON = 2 };
enum Mode : uint8_t { M_IDLE, M_WANDER, M_HUNT, M_PLAY, M_SLEEP, M_STARTLED, M_EAT, M_STALK, M_POUNCE, M_CAMO, M_HOWL, M_BASK, M_BOB, M_WAVE, M_PANIC, M_WALL };

struct Stats { float full, happy, energy; };
struct Col { float r, g, b; };

template <typename T, int N>
struct Pool {
  T a[N];
  int n = 0;
  T* add() { if (n >= N) return nullptr; a[n] = T(); return &a[n++]; }
  void erase(int i) { for (int k = i; k < n - 1; k++) a[k] = a[k + 1]; n--; }
  void clear() { n = 0; }
  T& operator[](int i) { return a[i]; }
};

struct Food { float x = 0, y = 0, vx = 0, vy = 0, ph = 0, rest = 0, hop = -1, d = 1; uint32_t id = 0; };
enum ToyKind : uint8_t { T_BUBBLE, T_BALL, T_FLY };
struct Toy {
  ToyKind kind = T_BUBBLE;
  float x = 0, y = 0, vx = 0, vy = 0, r = 4, ph = 0;
  bool held = false; float hold = 0, lift = 0, gx = 0, gy = 0;  // ball in the mouth
  float life = 0, wt = 0, wx = 0, wy = 0;                       // fly
};
struct Heart { float x = 0, y = 0, l = 1; };
struct Spark { float x = 0, y = 0, vx = 0, vy = 0, l = 1; Col c{255, 255, 255}; };
struct Ink { float x = 0, y = 0, r = 0, vr = 0, vx = 0, vy = 0, l = 1; };
struct Bubble { float x = 0, y = 0, r = 1, ph = 0; };
struct Zz { float x = 0, y = 0, l = 1; };
struct Crab { float x, y, dir, ph, pause, spd, age, def, d0; };  // d0: the way it walked in
struct CamoSpot { float x, y, s; Col c, h; bool hasH; };

struct Pet {
  float sw = 0, hd = PI / 2, crabEat = 0, x = 160, y = 110, vx = 0, vy = 0, tx = 160, ty = 110;
  Mode mode = M_IDLE, prevMode = M_IDLE;
  float timer = 1, pulse = 0, blink = 3, bl = 0, lean = 0;
  Col col{255, 130, 70};
  float flash = 0, joy = 0, restX = 252, lx = 0, ly = 0, bub = 1, zz = 1, dir = 1, walk = 0, jy = 0, jvy = 0, idleT = 0, wag = 0;
  // octopus
  float camoK = 0, camoT = 0, hideLen = 0, nextHide = -1, mot = 0.6f, ma = 0; int spot = -1;
  float wallK = 0, wallT = 0, wallY = 110, wallPh = 0, wallS = 1, nextWall = -1;  // exploring a side wall
  float rot = 0;  // octopus body turn: 0 mantle up, +-PI mantle down (flips before swimming down)
  // wolf
  float stillT = 0, dayHowlT = -1; int wrow = 0;
  // dragon
  float ht = 0.45f, bd = 0, bk = 0, gape = 0, tongue = 0, aim = 0; bool hasAim = false;
  float baskT = 0, gait = 0, tg[2] = {0, 0}; uint32_t prey = 0;
};

// colour history so a colour change can travel down the octopus (colAt)
struct ColHist { float t[64]; Col c[64]; int n = 0; };

extern PetKind kind;
extern Stats pets[3];
extern Stats* S;
extern Pet O;
extern ColHist hist;
extern bool lights, holo, hudOn, captionOn;
extern float timeScale, t;
extern Pool<Food, 12> food;
extern Pool<Toy, 6> toys;
extern Pool<Heart, 16> hearts;
extern Pool<Spark, 48> sparks;
extern Pool<Ink, 28> ink;
extern Pool<Bubble, 24> bubbles;
extern Pool<Zz, 8> zs;
const int MAX_CRABS = 12;
extern Crab crabs[MAX_CRABS]; extern int nCrabs, huntI;  // huntI: the crab Pip is hunting, -1 if none
extern CamoSpot camo[6]; extern int camoN;
extern char caption[96]; extern float msgT; extern bool captionHearts;

static inline bool wolfLike() { return kind != OCTO; }  // any pet that walks on the ground
static inline bool isWolf() { return kind == WOLF; }
static inline bool isDragon() { return kind == DRAGON; }
static inline float clampf(float v, float a = 0, float b = 100) { return v < a ? a : v > b ? b : v; }
static inline float sgn(float v) { return v < 0 ? -1.f : 1.f; }
float rnd(float a, float b);
static inline Col mix(Col a, Col b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
uint16_t rgbf(Col c, float k = 1);
const char* nm();

void worldInit();
void setPet(PetKind k);
void step(float dt);
void draw();
void computeCamoSpots();

// actions (buttons, touch, serial)
void actFeed(float x = -1);
void actPlay();
void actLights();
void actCrab();
void actPet();
void tapAt(float x, float y);
void resetPet();
