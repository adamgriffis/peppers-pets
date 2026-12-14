#include "net.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Preferences.h>

const char* const WX_NAMES[WX_COUNT] = {"clear", "cloudy", "foggy", "drizzle", "rain", "snow", "a thunderstorm"};

static WiFiManager wm;
static char tank[24] = "", note[64] = DEFAULT_LOVE_NOTE, pass[40] = "";
static WiFiManagerParameter pTank("tank", "Tank name (who it belongs to, as on the notes page)", tank, sizeof tank - 1);
static WiFiManagerParameter pPass("pass", "Love note passcode", pass, sizeof pass - 1);

static volatile bool clockSet = false, wxKnown = false;
static volatile uint8_t wx = WX_CLEAR;
static volatile float tempC = 0;
static int wxTest = -1;
static float lat = WEATHER_LAT, lon = WEATHER_LON;
static bool haveLoc = WEATHER_LAT != 0 || WEATHER_LON != 0;
static uint64_t lastNoteId = 0;
static volatile bool alarmOn = false; static volatile int alarmMin = 7 * 60; static volatile uint8_t alarmDays = 0;
// notes waiting to be shown (written by the net task, read by the main loop)
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static char queue[3][64]; static int qn = 0;

static void loadSettings() {
  Preferences p; p.begin("net", true);
  p.getString("tank", tank, sizeof tank); p.getString("note", note, sizeof note); p.getString("pass", pass, sizeof pass);
  if (!note[0]) strlcpy(note, DEFAULT_LOVE_NOTE, sizeof note);
  lastNoteId = p.getULong64("noteId", 0);
  alarmOn = p.getBool("alOn", false); alarmMin = p.getInt("alMin", 7 * 60); alarmDays = p.getUChar("alDays", 0);
  p.end();
}
static void saveSettings() {
  strlcpy(tank, pTank.getValue(), sizeof tank); strlcpy(pass, pPass.getValue(), sizeof pass);
  Preferences p; p.begin("net", false); p.putString("tank", tank); p.putString("pass", pass); p.end();
  Serial.printf("Tank settings saved: name '%s', passcode %s\n", tank, pass[0] ? "set" : "not set");
}

// The local clock follows the UTC offset Open-Meteo reports for this place (it includes summer time).
static void setOffset(long sec) {
  char tz[24]; long m = labs(sec) / 60;
  // POSIX TZ strings count west of UTC as positive, so the sign flips.
  snprintf(tz, sizeof tz, "LOC%c%ld:%02ld", sec > 0 ? '-' : '+', m / 60, m % 60);
  setenv("TZ", tz, 1); tzset();
}

static bool getJson(const char* url, JsonDocument& doc, bool secure) {
  HTTPClient http; WiFiClientSecure tls; WiFiClient plain;
  if (secure) { tls.setInsecure(); if (!http.begin(tls, url)) return false; }
  else if (!http.begin(plain, url)) return false;
  http.setTimeout(8000);
  int code = http.GET();
  bool ok = code == 200 && !deserializeJson(doc, http.getStream());
  if (!ok) Serial.printf("GET failed (%d): %.60s\n", code, url);
  http.end();
  return ok;
}

static Wx fromWmo(int c) {
  if (c <= 1) return WX_CLEAR;
  if (c <= 3) return WX_CLOUDY;
  if (c == 45 || c == 48) return WX_FOG;
  if (c >= 51 && c <= 57) return WX_DRIZZLE;
  if ((c >= 61 && c <= 67) || (c >= 80 && c <= 82)) return WX_RAIN;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return WX_SNOW;
  if (c >= 95) return WX_STORM;
  return WX_CLOUDY;
}

static void locate() {
  JsonDocument d;  // the location of this internet connection (no key needed, plain HTTP)
  if (getJson("http://ip-api.com/json/?fields=status,lat,lon,city", d, false) && d["status"] == "success") {
    lat = d["lat"]; lon = d["lon"]; haveLoc = true;
    Serial.printf("Location: %s (%.2f, %.2f)\n", (const char*)(d["city"] | "?"), lat, lon);
  }
}
static void fetchWeather() {
  char url[200];
  snprintf(url, sizeof url, "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f&current=weather_code,temperature_2m&timezone=auto", lat, lon);
  JsonDocument d;
  if (!getJson(url, d, true)) return;
  setOffset(d["utc_offset_seconds"] | 0L);
  wx = fromWmo(d["current"]["weather_code"] | 0); tempC = d["current"]["temperature_2m"] | 0.f; wxKnown = true;
  Serial.printf("Weather: %s, %.1f C\n", WX_NAMES[wx], tempC);
}
static void fetchNotes() {
  if (!pass[0]) return;
  String url = String(NOTES_URL) + "?passcode=" + pass + "&tank=" + tank + "&after=" + String((unsigned long long)lastNoteId);
  url.replace(" ", "%20");
  JsonDocument d;
  if (!getJson(url.c_str(), d, true)) return;
  uint64_t newest = lastNoteId;
  // The first time a tank checks, skip old notes: only ones from the last 10 minutes still show.
  uint64_t oldest = lastNoteId ? 0 : (uint64_t)netNow() * 1000 - 600000ULL;
  for (JsonObject n : d["notes"].as<JsonArray>()) {
    uint64_t id = n["id"] | 0ULL; if (id <= newest) continue;
    newest = id;
    if (id < oldest) continue;
    portENTER_CRITICAL(&mux);
    if (qn < 3) strlcpy(queue[qn++], n["text"] | "", 64);
    portEXIT_CRITICAL(&mux);
  }
  // The server can set this tank's built-in note (NOTES_BUILTIN); otherwise the default stays.
  const char* b = d["builtIn"] | DEFAULT_LOVE_NOTE;
  if (strcmp(b, note)) { strlcpy(note, b, sizeof note); Preferences p; p.begin("net", false); p.putString("note", note); p.end(); Serial.printf("Built-in note: %s\n", note); }
  JsonObject al = d["alarm"];  // the alarm clock, kept so it still rings if the WiFi is down
  if (!al.isNull()) {
    const char* tm = al["time"] | "07:00"; int hh = 7, mm = 0; sscanf(tm, "%d:%d", &hh, &mm);
    uint8_t days = 0; for (int dd : al["days"].as<JsonArray>()) if (dd >= 0 && dd <= 6) days |= 1 << dd;
    bool on = al["on"] | false; int mn = hh * 60 + mm;
    if (on != alarmOn || mn != alarmMin || days != alarmDays) {
      alarmOn = on; alarmMin = mn; alarmDays = days;
      Preferences p; p.begin("net", false); p.putBool("alOn", on); p.putInt("alMin", mn); p.putUChar("alDays", days); p.end();
      Serial.printf("Alarm %s at %02d:%02d, days mask %02x\n", on ? "on" : "off", mn / 60, mn % 60, days);
    }
  }
  if (newest != lastNoteId) { lastNoteId = newest; Preferences p; p.begin("net", false); p.putULong64("noteId", newest); p.end(); }
}

static void netTask(void*) {
  uint32_t wxAt = 0, noteAt = 0; bool ntp = false;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    if (WiFi.status() != WL_CONNECTED) continue;
    if (!ntp) { configTime(0, 0, "pool.ntp.org", "time.google.com"); ntp = true; }
    if (!clockSet && time(nullptr) > 1700000000) { clockSet = true; Serial.println("Clock set"); }
    uint32_t now = millis();
    if (!haveLoc) locate();
    if (haveLoc && (!wxAt || now - wxAt > WEATHER_EVERY_MIN * 60000UL)) { fetchWeather(); wxAt = now ? now : 1; }
    if (clockSet && (!noteAt || now - noteAt > NOTE_EVERY_S * 1000UL)) { fetchNotes(); noteAt = now ? now : 1; }
  }
}

void netInit() {
  loadSettings();
  pTank.setValue(tank, sizeof tank - 1); pPass.setValue(pass, sizeof pass - 1);
  wm.addParameter(&pTank); wm.addParameter(&pPass);
  wm.setSaveParamsCallback(saveSettings);
  wm.setTitle("Peppers Pets");
  wm.setConfigPortalBlocking(false);
  wm.setConnectTimeout(15);
  wm.setConnectRetries(2);
  WiFi.setSleep(true);
  if (wm.autoConnect(WIFI_SETUP_NAME)) Serial.printf("WiFi connected: %s\n", WiFi.localIP().toString().c_str());
  else Serial.printf("WiFi setup: join the '%s' network from a phone\n", WIFI_SETUP_NAME);
  xTaskCreatePinnedToCore(netTask, "net", 12 * 1024, nullptr, 1, nullptr, 0);
}
void netLoop() { wm.process(); }
void netForget() {
  wm.resetSettings();
  Preferences p; p.begin("net", false); p.clear(); p.end();
  Serial.println("WiFi forgotten. Restarting into setup.");
  delay(300); ESP.restart();
}

bool netOnline() { return WiFi.status() == WL_CONNECTED; }
bool netSetupOpen() { return wm.getConfigPortalActive(); }
bool netClock(struct tm& local) { if (!clockSet) return false; time_t n = time(nullptr); localtime_r(&n, &local); return true; }
time_t netNow() { return clockSet ? time(nullptr) : 0; }

Wx weatherNow() { return wxTest >= 0 ? (Wx)wxTest : (Wx)wx; }
bool weatherKnown() { return wxTest >= 0 || wxKnown; }
float weatherTempC() { return tempC; }
int weatherTest() { return wxTest; }
void weatherCycleTest() { wxTest = wxTest + 1 >= WX_COUNT ? -1 : wxTest + 1; }

bool netTakeNote(char* out, size_t n) {
  bool got = false;
  portENTER_CRITICAL(&mux);
  if (qn > 0) { strlcpy(out, queue[0], n); for (int i = 1; i < qn; i++) memcpy(queue[i - 1], queue[i], 64); qn--; got = true; }
  portEXIT_CRITICAL(&mux);
  return got;
}
const char* tankName() { return tank; }
const char* builtInNote() { return note; }
AlarmSet alarmSetting() { return {alarmOn, alarmMin, alarmDays}; }
