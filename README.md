# Peppers Pets

A touchscreen desk pet. The screen sits in a small desk stand, leaning back a little.
Tap the pet to stroke it. Tap the scene to drop food. Tap with two fingers to play. A bar along the bottom has
five buttons: Feed, Play, Treat, Lights and Next pet. Tap the small arrow on top of the
bar to collapse it. Tap the tab in the bottom-right corner to bring it back.

(It started as a Pepper's ghost "hologram" cube. The reflection was too faint, so the
screen now faces you. Old saves from the cube switch to the desk view by themselves.)

There are three pets:

- **Pip**, an octopus on a reef. Pip swims by jet, hunts crabs, hides by changing colour, and inks if you poke too much.
- **Ash**, a wolf pup in a forest. Ash chases a ball, howls, and sleeps in the den.
- **Spike**, a bearded dragon in a desert. Spike basks on a rock, bobs, waves, and catches crickets and flies.

This repository has two parts:

| Folder | What it is |
|---|---|
| `emulator/` | The web emulator. It is one HTML file. It is live at **https://peppers-pets.adamgriffis.me** |
| `firmware/` | The ESP32-S3 firmware. It is a PlatformIO project. |
| `tools/` | A script that turns the emulator's art into firmware files, and a PC frame renderer for testing. |

The firmware is a C++ port of the emulator's script. Behaviour, colours and art match.
If you change a pet in the emulator, make the same change in `firmware/src/`.

## Hardware

- Hosyond / LCDWIKI **2.8" ESP32-S3 display** (ES3C28P): ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM), 320x240 IPS, ILI9341V on SPI.
- The 3D-printed desk stand. See the case files in the project folder.
- Buttons are optional now. The firmware still reads them if you wire them.

### Wiring the buttons (optional)

Each switch goes between a GPIO and GND. The firmware turns on the internal pull-ups,
so you do not need resistors.

| Button | GPIO | Where |
|---|---|---|
| Feed | 2 | Expansion connector (1.25 mm, 4-pin) |
| Play | 3 | Expansion connector |
| Pet | 14 | Expansion connector |

The expansion connector carries GPIO 2, 3, 14 and 21. Take GND from a GND pin on
another connector, for example the UART or I2C connector. Check the silkscreen on
your board before you solder. GPIO 21 is free for a later addition.

You can test everything before you wire the buttons. The BOOT button, the touch
screen and the serial monitor all work.

## Flash the firmware

You do this once. After that, the pet runs every time the board gets power.

### 1. Install PlatformIO

Pick one:

- **VS Code:** install the "PlatformIO IDE" extension.
- **Command line:** `pip install platformio`

### 2. Get the code

```sh
git clone https://github.com/adamgriffis/peppers-pets.git
cd peppers-pets/firmware
```

In VS Code, open the `firmware` folder (File > Open Folder).

### 3. Connect the board

Use a USB-C **data** cable. Some cables only charge. The board uses the ESP32-S3's
own USB port, so you do not need a driver.

### 4. Build and upload

```sh
pio run -t upload
```

In VS Code, click the right-arrow "Upload" button in the blue status bar.

The first build downloads the ESP32 toolchain. This takes a few minutes. Later builds take about 20 seconds.

**If the upload cannot find the board or fails to connect:** put the board in download mode.

1. Hold the **BOOT** button.
2. Press and release **RESET**.
3. Release **BOOT**.
4. Run the upload again.
5. When the upload is done, press **RESET** once to start the pet.

### 5. Open the serial monitor (optional)

```sh
pio device monitor
```

Type `?` and press Enter to see the commands. The pet's messages also show here.

## WiFi setup (each tank, once)

The tank needs WiFi for the clock, the weather, love notes and the alarm. Without WiFi the pets still work.

1. Power the tank. With no WiFi saved, it opens a hotspot named **PeppersPets-Setup**. The caption says so every 45 seconds.
2. On a phone, join **PeppersPets-Setup**. A setup page opens. If it does not, go to `http://192.168.4.1`.
3. Tap **Configure WiFi**. Pick your home WiFi and type its password.
4. Type the **tank name** exactly as it shows on the notes page (for example the name of the person the tank belongs to).
5. Type the **love note passcode**. Tap **Save**.

The tank joins the WiFi and remembers it. To start again (new router, new tank name), send `W` in the serial monitor.
Send `T` to see the time, the weather and the tank's settings.

## Love notes and alarms

Open `https://peppers-pets.adamgriffis.me/notes` on a phone. Enter the passcode once; the browser remembers it.

- **Notes.** Send to one tank or to every tank. Within a minute or two, hearts fall from the top of the screen, a chime plays, and the note shows. It shows twice more, 45 seconds apart.
- **Alarm clocks.** Each tank has its own time and days. At alarm time the lights come on and the pet wakes. Ash howls; Pip and Spike beep. Any button stops it. It stops by itself after 3 minutes. The tank keeps the alarm if the WiFi goes down.

The server settings are Vercel environment variables on the `peppers-pets` project:
`NOTES_PASSCODE` (the passcode), `NOTES_TANKS` (the tank names, comma-separated) and
`NOTES_BUILTIN` (a tank's every-two-minutes note, as `Name=text;Name=text`; the others say "Daddy loves you").
The notes live in the Vercel Blob store `peppers-pets-notes`. After you change a variable, redeploy.

## Clock and weather

- **Lights.** They go off at 8:30 PM and come on at 7 AM (`LIGHTS_OFF_MIN` and `LIGHTS_ON_MIN` in `config.h`). The Lights button on the toolbar (or holding a wired Pet button) switches them by hand. The hand switch holds until the next scheduled change.
- **Time away.** When the tank starts, it works out how long it was off (up to 12 hours). The pets get hungrier and less happy as if they slept through it. While a pet sleeps, hunger and boredom build ten times slower than when it is awake.
- **Weather.** The tank finds its place from the internet connection and asks Open-Meteo every 15 minutes. To set the place by hand, put the latitude and longitude in `WEATHER_LAT` and `WEATHER_LON`. Clouds, fog, rain, snow and thunderstorms show in every scene. In Pip's tank the rain shows as ripples on the surface. Send `x` to step through every kind of weather for testing.
- **Clock on screen.** The time and the outside temperature show under the meters.

## First start: checks

Do these checks with the board on your desk, before it goes in the stand.

| What you see | What to do |
|---|---|
| Black areas look white and colours look like a negative | Send `i` in the serial monitor. This toggles colour inversion, and the choice is saved. |
| Red and blue are swapped | Set `LCD_RGB_ORDER` to `true` in `firmware/src/config.h` and upload again. |
| The picture is upside down | Change `LCD_ROTATION` from `1` to `3` in `config.h` and upload again. |
| Text reads backwards | The mirror setting is on (it was for the old cube). Send `m`, or hold **BOOT** for one second, to turn it off. |
| Taps land in the wrong place | Check that the mirror is off (`m`). If taps are still flipped, the rotation is the other way up: see the row above about `LCD_ROTATION`. |
| Red text "No PSRAM" | The PSRAM settings in `platformio.ini` do not match the board. The ES3C28P needs `qio_opi`. |

The serial monitor prints the frame rate every 10 seconds. At the default 40 MHz SPI clock, expect about 20 to 25 fps.
For a smoother picture, set `LCD_SPI_HZ` to `80000000` in `config.h`. Keep it if the picture stays clean.

## Controls

The touch screen is the main control:

| Tap | What happens |
|---|---|
| The pet | Stroke it. Four fast taps startle it. |
| Anywhere, with two fingers | Play, the same as the **Play** button |
| The scene | Drop food where you tapped |
| The arrow on top of the toolbar | Collapse the toolbar |
| The tab in the bottom-right corner | Bring the toolbar back |
| **Feed** on the toolbar | Drop food from the top |
| **Play** on the toolbar | Play: a crab to hunt (Pip), a ball (Ash) or a fly (Spike) |
| **Treat** on the toolbar | A surprise: a shrimp jar (Pip), a tug rope (Ash) or a paddling pool (Spike) |
| **Lights** on the toolbar | Lights on or off. The icon is a sun when they are on and a moon when they are off. |
| **Next pet** on the toolbar | Switch to the next pet |

While the toolbar is open, the scene moves up so the bar covers only the ground.

The toolbar starts open and stays open until you collapse it. Set `UI_BAR_ALWAYS` to `0` in
`config.h` to start it collapsed and have it hide by itself after 6 seconds (`UI_HIDE_S`).

Wired buttons still work, if you add them:

| Control | Short press | Hold (about 1 second) |
|---|---|---|
| Feed (GPIO 2) | Drop food | Send in a crab (octopus only) |
| Play (GPIO 3) | Play (bubbles, ball or fly) | Next pet |
| Pet (GPIO 14) | Stroke the pet. Four fast strokes startle it. | Lights on or off |
| BOOT (on the board) | Next pet | Mirror on or off |

Serial commands: `f` feed, `p` play, `t` pet, `l` lights, `c` crab, `n` next pet,
`m` mirror, `v` hologram or screen art, `i` invert colours, `h` meters, `k` captions,
`s` pet time (1x, 10x, 60x), `r` reset the pet, `a` sound on or off, `+` / `-` volume,
`T` clock and weather, `x` test weather, `A` test the alarm, `W` forget WiFi, `?` help.

While the alarm rings, any tap or button stops it and does nothing else.

The firmware saves the pet's stats and all settings to flash every minute and after each settings change.

## Settings

`firmware/src/config.h` holds the pins and the defaults:

- **Mirror** (default off). Only for the old hologram cube, where the reflector flipped the picture.
- **Hologram art** (default off). The full-colour scenes show by default. Send `v` for the old art painted on black.
- **Pet time** (default 1x). Stats change in real time. Use 10x or 60x to test hunger and sleep quickly.
- **Meters and captions** (default on). Three stat bars in the top-left corner and short messages along the top.
- **Names.** Pip, Ash and Spike.

## How it works

- `firmware/src/world.cpp`: stats, actions, and each pet's behaviour (`octoAI`, `wolfAI`, `dragonAI`).
- `firmware/src/draw.cpp`: the scenes and the pets, drawn call for call as in the emulator.
- `firmware/src/toon.cpp`: the cartoon bodies of Pip and Spike. It melts tapered shapes into one part, then draws the part with an outline, flat colour and one band of shade.
- `firmware/src/light.cpp`: the light ripples on the reef sand and the soft shadows on the ground.
- `firmware/src/gfx.cpp`: the drawing layer. It has the same calls as the emulator's `g` object, and it draws into a full-screen 16-bit sprite in PSRAM. The sprite goes to the panel once per frame.
- `firmware/src/display.h`: the LovyanGFX setup for the board (pins, panel, backlight, touch).
- `firmware/assets/*.bin`: the painted backdrops and the wolf sprite sheet, as raw RGB565. `wolf_alpha.bin` holds the wolf's soft edges (4 bits per pixel). PlatformIO links them into flash.

### Update the art

The emulator is the source of the art. After you change an image in `emulator/index.html`, run:

```sh
pip install pillow
python tools/extract_assets.py
```

The wolf sheet has 4 rows (trot, sit, howl, sleep) of up to 8 square frames.

This rewrites `firmware/assets/*.bin` and `firmware/src/wolf_sheet.h`.

### Check the firmware on a PC

`tools/sim` builds the firmware's pet code for Linux with SDL2. It renders frames to image files, so you can compare the port with the emulator without a board.

```sh
sudo apt install libsdl2-dev
cd firmware && pio pkg install && cd ..   # downloads LovyanGFX into firmware/.pio
tools/sim/build.sh
mkdir -p frames && tools/sim/render frames
mkdir -p wx && tools/sim/render wx firmware/assets/ wx   # every weather in each scene, and a love note
```

## Emulator hosting

The emulator is a static site on Vercel (project `peppers-pets`, team `griffis-fun`).
`vercel.json` serves the `emulator/` folder. To deploy by hand:

```sh
vercel deploy --prod
```

## Not done yet

- **Custom wolf sheet.** The emulator's "My sheet" option is not on the device. Put a new sheet in the emulator and run the art script instead.
