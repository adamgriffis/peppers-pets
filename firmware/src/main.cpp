// Peppers Pets: a hologram desk pet for the 2.8" ESP32-S3 display.
// The pet logic and drawing mirror the web emulator in ../emulator/index.html.
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "display.h"
#include "gfx.h"
#include "assets.h"
#include "world.h"

static Preferences prefs;
static LGFX* lcd = nullptr;
static LGFX_Sprite* frame = nullptr;
static bool mirror = DEFAULT_MIRROR, invertPanel = LCD_INVERT_DEFAULT;
static uint32_t lastSave = 0;

// ---------- saved settings and stats (NVS) ----------
static void save() {
  prefs.begin("pets", false);
  prefs.putUChar("ver", 1);
  prefs.putUChar("pet", kind);
  prefs.putBool("mirror", mirror);
  prefs.putBool("invert", invertPanel);
  prefs.putBool("holo", holo);
  prefs.putBool("hud", hudOn);
  prefs.putBool("caption", captionOn);
  prefs.putFloat("tscale", timeScale);
  prefs.putBytes("stats", pets, sizeof pets);
  prefs.end();
  lastSave = millis();
}
static void load() {
  prefs.begin("pets", true);
  if (prefs.getUChar("ver", 0) == 1) {
    kind = (PetKind)min<uint8_t>(2, prefs.getUChar("pet", DEFAULT_PET));
    mirror = prefs.getBool("mirror", DEFAULT_MIRROR);
    invertPanel = prefs.getBool("invert", LCD_INVERT_DEFAULT);
    holo = prefs.getBool("holo", DEFAULT_HOLO);
    hudOn = prefs.getBool("hud", DEFAULT_HUD);
    captionOn = prefs.getBool("caption", DEFAULT_CAPTION);
    timeScale = prefs.getFloat("tscale", DEFAULT_TIME_SCALE);
    if (prefs.getBytesLength("stats") == sizeof pets) prefs.getBytes("stats", pets, sizeof pets);
  } else kind = (PetKind)DEFAULT_PET;
  prefs.end();
}

void playHowl() {}  // the board has a speaker amp (ES8311 + FM8002E); sound is not wired up yet

static void applyRotation() { lcd->setRotation(LCD_ROTATION + (mirror ? 4 : 0)); }
static void nextPet() { setPet((PetKind)((kind + 1) % 3)); save(); }
static void toggleMirror() { mirror = !mirror; applyRotation(); Serial.printf("Mirror %s\n", mirror ? "on" : "off"); save(); }

// ---------- buttons ----------
struct Button {
  uint8_t pin; void (*shortPress)(); void (*longPress)();
  bool down = false, longDone = false; uint32_t since = 0, change = 0;
};
static Button buttons[] = {
  {PIN_BTN_FEED, [] { actFeed(); }, [] { actCrab(); }},
  {PIN_BTN_PLAY, [] { actPlay(); }, [] { nextPet(); }},
  {PIN_BTN_PET, [] { actPet(); }, [] { actLights(); }},
  {PIN_BTN_BOOT, [] { nextPet(); }, [] { toggleMirror(); }},
};
static void pollButtons() {
  uint32_t now = millis();
  for (auto& b : buttons) {
    bool d = digitalRead(b.pin) == LOW;
    if (d != b.down && now - b.change > 30) {  // 30 ms debounce
      b.change = now; b.down = d;
      if (d) { b.since = now; b.longDone = false; }
      else if (!b.longDone) b.shortPress();
    }
    if (b.down && !b.longDone && now - b.since >= LONG_PRESS_MS) { b.longDone = true; b.longPress(); }
  }
}

// ---------- serial commands, for testing without buttons ----------
static void help() {
  Serial.println(F("Commands: f feed, p play, t pet, l lights, c crab, n next pet,\n"
                   "  m mirror, v hologram/screen art, i invert colours, h meters, k captions,\n"
                   "  s pet time 1x/10x/60x, r reset pet, ? this help"));
}
static void pollSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'f': actFeed(); break;
      case 'p': actPlay(); break;
      case 't': actPet(); break;
      case 'l': actLights(); break;
      case 'c': actCrab(); break;
      case 'n': nextPet(); break;
      case 'm': toggleMirror(); break;
      case 'v': holo = !holo; Serial.printf("%s art\n", holo ? "Hologram" : "Screen"); save(); break;
      case 'i': invertPanel = !invertPanel; lcd->invertDisplay(invertPanel); Serial.printf("Invert %s\n", invertPanel ? "on" : "off"); save(); break;
      case 'h': hudOn = !hudOn; save(); break;
      case 'k': captionOn = !captionOn; save(); break;
      case 's': timeScale = timeScale < 5 ? 10 : timeScale < 30 ? 60 : 1; Serial.printf("Pet time %gx\n", timeScale); save(); break;
      case 'r': resetPet(); save(); break;
      case '?': help(); break;
      default: break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nPeppers Pets");
  load();
  for (auto& b : buttons) pinMode(b.pin, INPUT_PULLUP);

  lcd = new LGFX(invertPanel);
  lcd->init();
  applyRotation();
  lcd->setBrightness(LCD_BRIGHTNESS);
  lcd->fillScreen(TFT_BLACK);

  frame = new LGFX_Sprite(lcd);
  frame->setPsram(true);
  frame->setColorDepth(16);
  if (!frame->createSprite(SCR_W, SCR_H)) {
    lcd->setTextColor(TFT_RED);
    lcd->drawString("No PSRAM: check the PSRAM build settings", 4, 4);
    Serial.println("Could not allocate the frame buffer in PSRAM");
    while (true) delay(1000);
  }
  g.s = frame;
  loadAssets();
  worldInit();
  help();
  Serial.printf("Free heap %u, free PSRAM %u\n", ESP.getFreeHeap(), ESP.getFreePsram());
}

void loop() {
  static uint32_t last = micros(), fpsT = 0; static int fpsN = 0; static bool touching = false;
  pollButtons();
  pollSerial();
#if TOUCH_ENABLED
  int32_t tx, ty;
  bool touch = lcd->getTouch(&tx, &ty);
  if (touch && !touching) tapAt(tx, ty);
  touching = touch;
#endif
  uint32_t now = micros();
  float el = (now - last) / 1e6f;
  if (el < 1.0f / TARGET_FPS - .001f) { delay(1); return; }
  last = now;
  step(min(el, .1f));
  draw();
  frame->pushSprite(0, 0);
  if (millis() - lastSave > 60000) save();
  fpsN++;
  if (millis() - fpsT > 10000) { Serial.printf("%.1f fps, %d draw calls\n", fpsN * 1000.f / (millis() - fpsT), g.n); fpsT = millis(); fpsN = 0; }
}
