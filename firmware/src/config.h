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

// ---- Touch: FT6336G on I2C (used on the bench; it does not work inside the cube) ----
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

// ---- Buttons: 12 mm tactile switches from the GPIO to GND (internal pull-ups) ----
#define PIN_BTN_FEED 2    // expansion connector
#define PIN_BTN_PLAY 3    // expansion connector
#define PIN_BTN_PET  14   // expansion connector
#define PIN_BTN_BOOT 0    // the BOOT button on the board
#define LONG_PRESS_MS 800

// ---- Defaults (all of these can be changed at run time and are saved) ----
#define DEFAULT_PET 0           // 0 octopus, 1 wolf, 2 bearded dragon, 3 ant, 4 black dragon
#define DEFAULT_MIRROR true     // the 45 degree reflector flips the picture
#define DEFAULT_HOLO true       // hologram art (bright on black) instead of full backdrops
#define DEFAULT_HUD true        // meters in the top left corner
#define DEFAULT_CAPTION true    // short messages along the bottom edge
#define DEFAULT_TIME_SCALE 1    // pet time: 1 = real time; 10 or 60 for testing

#define PET_NAME_OCTOPUS "Pip"
#define PET_NAME_WOLF    "Ash"
#define PET_NAME_DRAGON  "Spike"
#define PET_NAME_ANT     "Atom"
#define PET_NAME_DRAKE   "Onyx"

#define TARGET_FPS 30
