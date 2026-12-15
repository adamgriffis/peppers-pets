// Board and behaviour settings. Change these, then build and flash again.
#pragma once

// ---- Display: ILI9341V on 4-wire SPI (LCDWIKI ES3C28P pinout) ----
#define PIN_LCD_SCLK 12
#define PIN_LCD_MOSI 11
#define PIN_LCD_MISO 13
#define PIN_LCD_DC   46
#define PIN_LCD_CS   10
#define PIN_LCD_BL   45   // backlight, active high, PWM
// SPI write clock. 40 MHz is safe. 80 MHz was tried on a real ES3C28P board and the
// picture shifted around (corrupted data), so keep 40.
#define LCD_SPI_HZ   40000000
// IPS panels usually need colour inversion. If black shows as white, flip this
// (or send 'i' over serial to test it live; the choice is saved).
#define LCD_INVERT_DEFAULT true
// If red and blue look swapped, flip this.
#define LCD_RGB_ORDER false
// Landscape rotation. 1 or 3 (the other way up). The mirror setting adds 4.
#define LCD_ROTATION 1
#define LCD_BRIGHTNESS 255

// ---- Touch: FT6336G on I2C. The main control: tap the pet, the scene, or the toolbar ----
#define TOUCH_ENABLED 1
#define PIN_TP_SDA 16
#define PIN_TP_SCL 15
#define PIN_TP_INT 17
#define PIN_TP_RST 18

#define TOUCH_I2C_PORT 0  // the ES8311 codec shares this bus

// ---- Audio: ES8311 codec on I2S, FM8002E amp to the speaker connector ----
#define PIN_AUDIO_EN  1   // amp enable, active low
#define PIN_I2S_MCLK  4
#define PIN_I2S_BCLK  5
#define PIN_I2S_LRCK  7
#define PIN_I2S_DOUT  8   // ESP32 -> codec. lcdwiki docs disagree (6 or 8); 6 gave silence on a real board
#define AUDIO_CODEC_VOLUME 0xBF  // ES8311 DAC volume, 0xBF = 0 dB, 0.5 dB per step
#define AUDIO_CRUNCH_GAIN  0.6f  // software level of the crunch clip
#define AUDIO_HOWL_GAIN    0.25f  // the howl synth's level (the emulator's 0.16 x this)
#define AUDIO_ALARM_GAIN   0.35f  // the alarm beeps

// ---- Buttons (optional now that touch works): 12 mm tactile switches from the GPIO to GND ----
#define PIN_BTN_FEED 2    // expansion connector
#define PIN_BTN_PLAY 3    // expansion connector
#define PIN_BTN_PET  14   // expansion connector
#define PIN_BTN_BOOT 0    // the BOOT button on the board
#define LONG_PRESS_MS 800

// ---- Defaults (all of these can be changed at run time and are saved) ----
#define DEFAULT_PET 0           // 0 octopus, 1 wolf, 2 bearded dragon
#define DEFAULT_MIRROR false    // only for the old hologram cube, where a 45 degree reflector flipped the picture
#define DEFAULT_HOLO false      // full-colour scenes; true = the old hologram art (bright on black)
#define DEFAULT_HUD true        // meters in the top left corner
#define DEFAULT_CAPTION true    // short messages along the bottom edge
#define DEFAULT_TIME_SCALE 1    // pet time: 1 = real time; 10 or 60 for testing

#define PET_NAME_OCTOPUS "Pip"
#define PET_NAME_WOLF    "Ash"
#define PET_NAME_DRAGON  "Spike"

#define TARGET_FPS 30

// ---- Touch toolbar (ui.cpp) ----
#define UI_BAR_ALWAYS 1   // 1 = the bar starts open and stays until its handle collapses it; 0 = it hides after UI_HIDE_S seconds
#define TWO_FINGER_WAIT_MS 120  // a one-finger tap waits this long for a second finger (two fingers = Play)
#define UI_HIDE_S 6       // with UI_BAR_ALWAYS 0: seconds without a tap before the bar hides again

// ---- WiFi, clock, weather and love notes (see net.cpp) ----
// With no WiFi saved, the tank opens this hotspot. Join it from a phone to pick the home WiFi,
// name the tank (as on the notes page) and enter the love note passcode.
#define WIFI_SETUP_NAME "PeppersPets-Setup"
// The lights follow the clock: off at bedtime, on in the morning (minutes after midnight, local time).
// The Pet button (hold) still switches them by hand until the next scheduled change.
#define LIGHTS_ON_MIN  (7 * 60)        // 7:00 AM
#define LIGHTS_OFF_MIN (20 * 60 + 30)  // 8:30 PM
// Weather comes from Open-Meteo for this place. 0, 0 = work it out from the internet connection.
#define WEATHER_LAT 0.0f
#define WEATHER_LON 0.0f
#define WEATHER_EVERY_MIN 15
#define TEMP_FAHRENHEIT true
#define NOTES_URL "https://peppers-pets.adamgriffis.me/api/notes"
#define NOTE_EVERY_S 60
// Shown every couple of minutes unless the notes server sets one for this tank.
#define DEFAULT_LOVE_NOTE "Daddy loves you"
// While the tank is off, the stats keep changing at these rates per minute (up to 12 hours).
#define AWAY_FULL_PER_MIN   0.1f
#define AWAY_HAPPY_PER_MIN  0.08f
#define AWAY_ENERGY_PER_MIN 0.5f
