// WiFi, clock, weather and love notes. Everything that waits on the network runs in a
// background task on core 0, so the animation never stalls.
#pragma once
#include <Arduino.h>
#include <time.h>

// Weather, from Open-Meteo's WMO code. Each kind has its own look in every scene.
enum Wx : uint8_t { WX_CLEAR, WX_CLOUDY, WX_FOG, WX_DRIZZLE, WX_RAIN, WX_SNOW, WX_STORM, WX_COUNT };
extern const char* const WX_NAMES[WX_COUNT];

void netInit();   // after the display is up: starts the setup hotspot or joins the saved WiFi
void netLoop();   // call every loop: serves the setup page while it is open
void netForget(); // forget the WiFi and the tank settings, open the setup hotspot again

bool netOnline();
bool netClock(struct tm& local);  // false until the clock has been set over WiFi
time_t netNow();                  // UTC seconds, 0 until the clock is set
bool netSetupOpen();              // the setup hotspot is running

Wx weatherNow();                  // the live weather, or the test override
bool weatherKnown();
float weatherTempC();
void weatherCycleTest();          // serial 'x': step through every kind, then back to live
int weatherTest();                // -1 when showing the live weather

// Love notes: the newest unseen note for this tank, if one has arrived. Returns false otherwise.
bool netTakeNote(char* out, size_t n);
const char* tankName();
// The tank's alarm clock, set on the notes page. days: bit 0 = Sunday ... bit 6 = Saturday.
struct AlarmSet { bool on; int minute; uint8_t days; };
AlarmSet alarmSetting();
const char* builtInNote();        // the note shown every couple of minutes
