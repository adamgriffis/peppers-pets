// Peppers Pets: a touchscreen desk pet for the 2.8" ESP32-S3 display.
// The pet logic and drawing mirror the web emulator in ../emulator/index.html.
#include <Arduino.h>
#include <Preferences.h>
#include <rom/rtc.h>
#include "config.h"
#include "display.h"
#include "gfx.h"
#include "assets.h"
#include "world.h"
#include "audio.h"
#include "net.h"
#include "ui.h"

// The scenes build 1.3 KB Poly objects on the stack; the default 8 KB loop stack
// overflowed in the desert scene. 32 KB leaves plenty of headroom.
SET_LOOP_TASK_STACK_SIZE(32 * 1024);

static Preferences prefs;
static LGFX* lcd = nullptr;
static LGFX_Sprite* frame = nullptr;
static bool mirror = DEFAULT_MIRROR, invertPanel = LCD_INVERT_DEFAULT;
// Some boards have the touch panel turned half a turn against the screen (a tap at the bottom left reads as the
// top right). Saved per board; toggle with the serial command F.
static bool touchFlip = false;
// Touch calibration, per board: screen = cal[0] * x + cal[1] across, cal[2] * y + cal[3] down. Serial command K
// starts it: tap the cross at the top left, then the one at the bottom right.
static float cal[4] = {1, 0, 1, 0};
static int calStep = 0;  // 0 off, 1 waiting for the top-left cross, 2 for the bottom-right one
static float calP[2][2];
static const int CAL_T[2][2] = {{24, 24}, {SCR_W - 24, SCR_H - 24}};
static uint32_t lastSave = 0;
static uint32_t savedAt = 0;  // UTC time of the last save, to work out how long the tank was off
static int bootReason = 0, bootRtcReason = 0;
// Double-tap RST to change pets. The RST button reports the same reset reason as plugging in
// power, and it clears all RAM (RTC memory too, tested on the board), so one press cannot be told
// from a power-up. Instead a flag in flash is set at each power-on boot and cleared once the board
// has run for DOUBLE_RST_MS: a power-on boot that still finds it set came within that window.
#define DOUBLE_RST_MS 2500
static bool quickFlag = false, quickPending = false;

// ---------- saved settings and stats (NVS) ----------
// Version 2: the desk pet. A version 1 save (the hologram cube) keeps its pet, stats and
// sound, but drops the cube's mirror and hologram art settings.
#define PREFS_VER 2
static void save() {
  prefs.begin("pets", false);
  prefs.putUChar("ver", PREFS_VER);
  prefs.putUChar("pet", kind);
  prefs.putBool("mirror", mirror);
  prefs.putBool("invert", invertPanel);
  prefs.putBool("tflip", touchFlip);
  prefs.putBytes("tcal", cal, sizeof cal);
  prefs.putBool("holo", holo);
  prefs.putBool("hud", hudOn);
  prefs.putBool("caption", captionOn);
  prefs.putFloat("tscale", timeScale);
  prefs.putBool("sound", soundOn);
  prefs.putFloat("volume", volume);
  prefs.putBytes("stats", pets, sizeof pets);
  if (netNow()) prefs.putULong("savedAt", (uint32_t)netNow());
  prefs.end();
  lastSave = millis();
}
static void load() {
  prefs.begin("pets", true);
  uint8_t ver = prefs.getUChar("ver", 0);
  if (ver == 1 || ver == PREFS_VER) {
    kind = (PetKind)min<uint8_t>(2, prefs.getUChar("pet", DEFAULT_PET));
    mirror = prefs.getBool("mirror", DEFAULT_MIRROR);
    invertPanel = prefs.getBool("invert", LCD_INVERT_DEFAULT);
    touchFlip = prefs.getBool("tflip", false);
    if (prefs.getBytesLength("tcal") == sizeof cal) prefs.getBytes("tcal", cal, sizeof cal);
    holo = prefs.getBool("holo", DEFAULT_HOLO);
    hudOn = prefs.getBool("hud", DEFAULT_HUD);
    captionOn = prefs.getBool("caption", DEFAULT_CAPTION);
    timeScale = prefs.getFloat("tscale", DEFAULT_TIME_SCALE);
    soundOn = prefs.getBool("sound", true);
    volume = prefs.getFloat("volume", 1);
    if (prefs.getBytesLength("stats") == sizeof pets) prefs.getBytes("stats", pets, sizeof pets);
    savedAt = prefs.getULong("savedAt", 0);
    if (ver == 1) { mirror = DEFAULT_MIRROR; holo = DEFAULT_HOLO; Serial.println("Old hologram settings found: switched to the desk pet view"); }
  } else kind = (PetKind)DEFAULT_PET;
  prefs.end();
}


// ---------- frame push on core 0 ----------
// Drawing (core 1) and the SPI push (~31 ms at 40 MHz) run at the same time: each frame is
// copied to a PSRAM buffer, and a task on core 0 sends that copy while the next frame draws.
// pushDone is held by whoever owns the panel; take it before any other lcd call.
static uint16_t* sendBuf = nullptr;
static SemaphoreHandle_t pushReady = nullptr, pushDone = nullptr;
static void pushTask(void*) {
  for (;;) {
    xSemaphoreTake(pushReady, portMAX_DELAY);
    lcd->pushImage(0, 0, SCR_W, SCR_H, (const lgfx::swap565_t*)sendBuf);
    xSemaphoreGive(pushDone);
  }
}
struct LcdLock {
  LcdLock() { if (pushDone) xSemaphoreTake(pushDone, portMAX_DELAY); }
  ~LcdLock() { if (pushDone) xSemaphoreGive(pushDone); }
};

static void applyRotation() { LcdLock l; lcd->setRotation(LCD_ROTATION + (mirror ? 4 : 0)); }
void nextPet() { setPet((PetKind)((kind + 1) % 3)); save(); }
static void toggleMirror() { mirror = !mirror; applyRotation(); Serial.printf("Mirror %s\n", mirror ? "on" : "off"); save(); }

// ---------- alarm clock (set on the notes page) ----------
#define ALARM_MAX_MS (3 * 60 * 1000UL)  // it gives up after 3 minutes
static bool ringing = false; static uint32_t ringSince = 0, nextRing = 0;
static void startAlarm() { ringing = true; ringSince = millis(); nextRing = millis() + (isWolf() ? 4000 : 2500); alarmRing(true); Serial.println("Alarm!"); }
static void stopAlarm(bool byHand) { ringing = false; if (byHand) alarmStop(); Serial.println("Alarm stopped"); }
static void alarmLoop() {
  if (!ringing) return;
  uint32_t ms = millis();
  if (ms - ringSince > ALARM_MAX_MS) { stopAlarm(false); return; }
  if ((int32_t)(ms - nextRing) >= 0) { alarmRing(false); nextRing = ms + (isWolf() ? 4000 : 2500); }
}

// ---------- buttons ----------
struct Button {
  uint8_t pin; void (*shortPress)(); void (*longPress)();
  bool down = false, longDone = false, disabled = false; uint32_t since = 0, change = 0;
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
    if (b.disabled) continue;
    bool d = digitalRead(b.pin) == LOW;
    if (d != b.down && now - b.change > 30) {  // 30 ms debounce
      b.change = now; b.down = d;
      if (d && ringing) { stopAlarm(true); b.since = now; b.longDone = true; continue; }  // any button stops the alarm, and does nothing else
      if (d) { b.since = now; b.longDone = false; }
      else if (!b.longDone) { Serial.printf("Button GPIO %d short press\n", b.pin); b.shortPress(); }
    }
    if (b.down && !b.longDone && now - b.since >= LONG_PRESS_MS) {
      b.longDone = true; Serial.printf("Button GPIO %d long press\n", b.pin); b.longPress();
    }
  }
  // Feed and Play held together: a surprise for the pet, instead of either button's own action
  static bool chord = false;
  Button &bf = buttons[0], &bp = buttons[1];
  if (bf.down && bp.down && !chord) { chord = true; bf.longDone = bp.longDone = true; Serial.println("Feed + Play together"); actCombo(); }
  if (!bf.down && !bp.down) chord = false;
}

// ---------- serial commands, for testing without buttons ----------
static void help() {
  Serial.println(F("Commands: f feed, p play, t pet, l lights, c crab, j surprise, n next pet,\n"
                   "  m mirror, v hologram/screen art, i invert colours, h meters, k captions,\n"
                   "  s pet time 1x/10x/60x, r reset pet, a sound on/off, b test crunch,\n"
                   "  w test howl, + / - volume, R last reset reason, T clock and weather,\n"
                   "  x test weather (steps through each kind, then back to live), A test alarm (again to stop),\n"
                   "  W forget WiFi, F turn the touch half a turn,\n  K calibrate the touch (tap the two crosses), ? this help"));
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
      case 'j': actCombo(); break;
      case 'n': nextPet(); break;
      case 'm': toggleMirror(); break;
      case 'v': holo = !holo; Serial.printf("%s art\n", holo ? "Hologram" : "Screen"); save(); break;
      case 'i': invertPanel = !invertPanel; { LcdLock l; lcd->invertDisplay(invertPanel); } Serial.printf("Invert %s\n", invertPanel ? "on" : "off"); save(); break;
      case 'h': hudOn = !hudOn; save(); break;
      case 'k': captionOn = !captionOn; save(); break;
      case 's': timeScale = timeScale < 5 ? 10 : timeScale < 30 ? 60 : 1; Serial.printf("Pet time %gx\n", timeScale); save(); break;
      case 'r': resetPet(); save(); break;
      case 'a': soundOn = !soundOn; Serial.printf("Sound %s\n", soundOn ? "on" : "off"); save(); break;
      case 'b': crunch(1); Serial.println("Crunch"); break;
      case 'w': playHowl(); Serial.println("Howl"); break;
      case '+': volume = min(4.f, volume * 1.25f); Serial.printf("Volume %.2f\n", volume); save(); break;
      case '-': volume = max(.05f, volume / 1.25f); Serial.printf("Volume %.2f\n", volume); save(); break;
      case 'R': Serial.printf("Last reset reason %d (rtc %d), quick flag %d\n", bootReason, bootRtcReason, quickFlag); break;
      case 'x': weatherCycleTest(); Serial.printf("Weather: %s%s\n", WX_NAMES[weatherNow()], weatherTest() < 0 ? " (live)" : " (test)"); break;
      case 'W': netForget(); break;
      case 'K': calStep = 1; Serial.println("Touch calibration: tap the cross at the top left"); break;
      case 'F': touchFlip = !touchFlip; Serial.printf("Touch flip %s\n", touchFlip ? "on" : "off"); save(); break;
      case 'A': if (ringing) stopAlarm(true); else startAlarm(); break;
      case 'T': {
        struct tm lt; if (netClock(lt)) Serial.printf("%02d:%02d, ", lt.tm_hour, lt.tm_min); else Serial.print("Clock not set, ");
        Serial.printf("WiFi %s, weather %s %.1f C, tank '%s', note '%s'\n", netOnline() ? "on" : netSetupOpen() ? "setup hotspot open" : "off",
                      weatherKnown() ? WX_NAMES[weatherNow()] : "unknown", weatherTempC(), tankName(), builtInNote());
        break;
      }
      case '?': help(); break;
      default: break;
    }
  }
}

// ---------- clock, weather and love notes, checked once a second ----------
static void netTick() {
  static uint32_t lastTick = 0, setupHintAt = 0; static int lastWant = -1, lastWx = -1; static bool awayDone = false;
  uint32_t ms = millis();
  if (ms - lastTick < 1000) return;
  lastTick = ms;
  struct tm lt;
  if (netClock(lt)) {
    if (!awayDone) {  // the first time the clock is known: catch up on the time the tank was off
      awayDone = true;
      if (savedAt > 1700000000 && netNow() > (time_t)savedAt) applyAway((netNow() - savedAt) / 60.f);
      save();
    }
    int mins = lt.tm_hour * 60 + lt.tm_min;
    int want = LIGHTS_ON_MIN < LIGHTS_OFF_MIN ? (mins >= LIGHTS_ON_MIN && mins < LIGHTS_OFF_MIN) : (mins >= LIGHTS_ON_MIN || mins < LIGHTS_OFF_MIN);
    if (want != lastWant) { lastWant = want; clockLights(want); }  // only at the scheduled change, so a hand switch holds until then
    static int firedDay = -1;
    AlarmSet al = alarmSetting();
    if (al.on && (al.days >> lt.tm_wday & 1) && mins == al.minute && lt.tm_yday != firedDay) { firedDay = lt.tm_yday; startAlarm(); }
  }
  int w = weatherKnown() ? weatherNow() : -1;
  if (w != lastWx && (w < 0 || msgT <= 0)) { if (w >= 0) sayWeather(w); lastWx = w; }  // wait for a free caption
  char text[64];
  if (msgT <= 1.5f && netTakeNote(text, sizeof text)) showNote(text);
  if (netSetupOpen() && ms - setupHintAt > 45000 && msgT <= 0) {
    setupHintAt = ms;
    snprintf(caption, sizeof caption, "Set up WiFi: join %s on a phone", WIFI_SETUP_NAME); captionHearts = false; msgT = 8;
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nPeppers Pets");
  bootReason = (int)esp_reset_reason(); bootRtcReason = (int)rtc_get_reset_reason(0);
  Serial.printf("Reset reason %d (rtc %d)\n", bootReason, bootRtcReason);
  load();
  bool rstPressed = false;
  if (bootRtcReason == POWERON_RESET) {
    prefs.begin("pets", false); quickFlag = prefs.getBool("quick", false); rstPressed = quickFlag;
    prefs.putBool("quick", !rstPressed); prefs.end();  // after a double-tap, the next press starts over
    quickPending = !rstPressed;
  }
  if (rstPressed) { kind = (PetKind)((kind + 1) % 3); Serial.println("RST double-tap: next pet"); }
  for (auto& b : buttons) pinMode(b.pin, INPUT_PULLUP);
  delay(5);
  // A button held (or a pin pulled low by something else) at power-up would fire on its
  // own, so ignore it until the next reset. Hold BOOT at power-up does not reach here.
  for (auto& b : buttons) {
    if (digitalRead(b.pin) == LOW) { b.disabled = true; Serial.printf("GPIO %d reads low at start: button ignored\n", b.pin); }
  }

  lcd = new LGFX(invertPanel);
  lcd->init();
  applyRotation();
  lcd->setBrightness(LCD_BRIGHTNESS);
  lcd->fillScreen(TFT_BLACK);
  audioInit();

  frame = new LGFX_Sprite(lcd);
  // Internal RAM first: drawing into PSRAM roughly doubled the draw time. Fall back to PSRAM.
  frame->setPsram(false);
  frame->setColorDepth(16);
  bool ok = frame->createSprite(SCR_W, SCR_H);
  if (!ok) { frame->setPsram(true); ok = frame->createSprite(SCR_W, SCR_H); }
  Serial.printf("Frame buffer in %s\n", ok && esp_ptr_internal(frame->getBuffer()) ? "internal RAM" : "PSRAM");
  if (!ok) {
    lcd->setTextColor(TFT_RED);
    lcd->drawString("No PSRAM: check the PSRAM build settings", 4, 4);
    Serial.println("Could not allocate the frame buffer in PSRAM");
    while (true) delay(1000);
  }
  g.s = frame;
  sendBuf = (uint16_t*)heap_caps_malloc(SCR_W * SCR_H * 2, MALLOC_CAP_SPIRAM);
  if (sendBuf) {
    pushReady = xSemaphoreCreateBinary();
    pushDone = xSemaphoreCreateBinary();
    xSemaphoreGive(pushDone);
    xTaskCreatePinnedToCore(pushTask, "push", 4096, nullptr, 2, nullptr, 0);
  } else Serial.println("No PSRAM for the send buffer: pushing on the main loop");
  loadAssets();
  worldInit();
  netInit();
  if (rstPressed) save();
  help();
  Serial.printf("Free heap %u, free PSRAM %u\n", ESP.getFreeHeap(), ESP.getFreePsram());
}

void loop() {
  static uint32_t last = micros(), fpsT = 0; static int fpsN = 0; static bool touching = false;
  if (quickPending && millis() > DOUBLE_RST_MS) { quickPending = false; prefs.begin("pets", false); prefs.putBool("quick", false); prefs.end(); }
  pollButtons();
  pollSerial();
  netLoop();
  netTick();
  alarmLoop();
#if TOUCH_ENABLED
  // One finger: the toolbar, the pet (stroke) or the scene (food). Two fingers: Play.
  // A touch counts only after it has held for 40 ms, with 300 ms between taps, so single-sample
  // glitches from the touch controller do not drop food. A one-finger tap waits TWO_FINGER_WAIT_MS
  // (or until the finger lifts) in case a second finger lands just after the first.
  static uint32_t touchSince = 0, lastTap = 0; static bool decided = false; static int32_t fx = 0, fy = 0;
  lgfx::touch_point_t tp[2];
  int n = lcd->getTouch(tp, 2);
  for (int i = 0; i < n; i++) {
    if (touchFlip) { tp[i].x = SCR_W - 1 - tp[i].x; tp[i].y = SCR_H - 1 - tp[i].y; }
    if (!calStep) { tp[i].x = constrain((int)lroundf(cal[0] * tp[i].x + cal[1]), 0, SCR_W - 1); tp[i].y = constrain((int)lroundf(cal[2] * tp[i].y + cal[3]), 0, SCR_H - 1); }
  }
  bool touch = n > 0;
  uint32_t ms = millis();
  if (touch && !touching) { touchSince = ms; decided = false; fx = tp[0].x; fy = tp[0].y; }
  auto oneTap = [&] {
    Serial.printf("Tap at %d,%d\n", (int)fx, (int)fy);
    if (calStep) {  // calibrating: this tap is on a cross
      calP[calStep - 1][0] = fx; calP[calStep - 1][1] = fy;
      if (calStep == 1) { calStep = 2; Serial.println("Now the cross at the bottom right"); }
      else {
        calStep = 0;
        float dx = calP[1][0] - calP[0][0], dy = calP[1][1] - calP[0][1];
        if (dx > 60 && dy > 40) {
          cal[0] = (CAL_T[1][0] - CAL_T[0][0]) / dx; cal[1] = CAL_T[0][0] - cal[0] * calP[0][0];
          cal[2] = (CAL_T[1][1] - CAL_T[0][1]) / dy; cal[3] = CAL_T[0][1] - cal[2] * calP[0][1];
          save(); Serial.printf("Touch calibrated: x %.3f %+.1f, y %.3f %+.1f\n", cal[0], cal[1], cal[2], cal[3]);
        } else Serial.println("Those taps did not look right; calibration not changed (send K to try again)");
      }
      decided = true; lastTap = ms; return;
    }
    if (ringing) stopAlarm(true);       // any tap stops the alarm, and does nothing else
    else if (!uiTap(fx, fy)) tapAt(fx, fy);
    decided = true; lastTap = ms;
  };
  if (touch && !decided && ms - lastTap >= 300) {
    uint32_t held = ms - touchSince;
    if (n >= 2 && held >= 40) {
      Serial.println("Two-finger tap");
      if (ringing) stopAlarm(true); else actPlay();
      decided = true; lastTap = ms;
    } else if (held >= TWO_FINGER_WAIT_MS) oneTap();
  }
  if (!touch && touching && !decided && ms - touchSince >= 40 && ms - lastTap >= 300) oneTap();  // a quick tap
  touching = touch;
#endif
  uint32_t now = micros();
  float el = (now - last) / 1e6f;
  if (el < 1.0f / TARGET_FPS - .001f) { delay(1); return; }
  last = now;
  static uint32_t tStep = 0, tDraw = 0, tPush = 0;
  uint32_t t0 = micros();
  step(min(el, .1f));
  uiStep(min(el, .1f));
  uint32_t t1 = micros();
  draw();
  if (calStep) {  // the calibration cross on top of everything
    int cx = CAL_T[calStep - 1][0], cy = CAL_T[calStep - 1][1];
    frame->fillCircle(cx, cy, 9, TFT_RED); frame->drawFastHLine(cx - 16, cy, 33, TFT_WHITE); frame->drawFastVLine(cx, cy - 16, 33, TFT_WHITE);
    frame->setFont(&fonts::Font2); frame->setTextDatum(lgfx::middle_center); frame->setTextColor(TFT_WHITE, TFT_BLACK);
    frame->drawString("Tap the centre of the cross", SCR_W / 2, SCR_H / 2);
  }
  uint32_t t2 = micros();
  if (sendBuf) {
    xSemaphoreTake(pushDone, portMAX_DELAY);  // wait for the previous frame to finish sending
    memcpy(sendBuf, frame->getBuffer(), SCR_W * SCR_H * 2);
    xSemaphoreGive(pushReady);
  } else frame->pushSprite(0, 0);
  uint32_t t3 = micros();
  tStep += t1 - t0; tDraw += t2 - t1; tPush += t3 - t2;
  if (millis() - lastSave > 60000) save();
  fpsN++;
  if (millis() - fpsT > 10000) {
    Serial.printf("%.1f fps, %d draw calls, ms/frame: step %.1f draw %.1f push %.1f\n", fpsN * 1000.f / (millis() - fpsT), g.n,
                  tStep / 1000.f / fpsN, tDraw / 1000.f / fpsN, tPush / 1000.f / fpsN);
    fpsT = millis(); fpsN = 0; tStep = tDraw = tPush = 0;
  }
}
