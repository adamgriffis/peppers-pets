# Peppers Pets

A digital pet for a Pepper's ghost "hologram" cube. The screen lies face up under a
clear cube. A sheet of acrylic at 45 degrees reflects the pet, so it seems to float
in the cube.

There are five pets:

- **Pip**, an octopus on a reef. Pip swims by jet, hunts crabs, hides by changing colour, and inks if you poke too much.
- **Ash**, a wolf pup in a forest. Ash chases a ball, howls, and sleeps in the den.
- **Spike**, a bearded dragon in a desert. Spike basks on a rock, bobs, waves, and catches crickets and flies.
- **Atom**, a leafcutter ant in a big ant farm. Atom cuts pieces of leaf, carries them down to the fungus garden and eats the fungus. It parades with a flower petal and sleeps in the nest chamber.
- **Onyx**, a baby dragon in a fjord, with a longhouse on one side and a cliff on the other. Onyx catches tossed fish, swoops on sheep (the crab button), puts on an air show and sleeps in a cave on the cliff.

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
- Three 12 mm tactile switches: Feed, Play and Pet.
- The 3D-printed base, the 3" acrylic cube and the splitter sheet. See the case files in the project folder.

### Wiring the buttons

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

## First start: checks

Do these checks with the board on your desk, before it goes in the cube.

| What you see | What to do |
|---|---|
| Black areas look white and colours look like a negative | Send `i` in the serial monitor. This toggles colour inversion, and the choice is saved. |
| Red and blue are swapped | Set `LCD_RGB_ORDER` to `true` in `firmware/src/config.h` and upload again. |
| The picture is upside down | Change `LCD_ROTATION` from `1` to `3` in `config.h` and upload again. |
| Text reads backwards on the desk | This is correct. The picture is mirrored for the reflector. Hold **BOOT** for one second, or send `m`, to turn the mirror off for desk testing. |
| Red text "No PSRAM" | The PSRAM settings in `platformio.ini` do not match the board. The ES3C28P needs `qio_opi`. |

The serial monitor prints the frame rate every 10 seconds. At the default 40 MHz SPI clock, expect about 20 to 25 fps.
For a smoother picture, set `LCD_SPI_HZ` to `80000000` in `config.h`. Keep it if the picture stays clean.

## Controls

| Control | Short press | Hold (about 1 second) |
|---|---|---|
| Feed (GPIO 2) | Drop food | Send in a crab (octopus only) |
| Play (GPIO 3) | Play (bubbles, ball or fly) | Next pet |
| Pet (GPIO 14) | Stroke the pet. Four fast strokes startle it. | Lights on or off |
| BOOT (on the board) | Next pet | Mirror on or off |

On the desk, the touch screen works like the emulator. Tap the pet to stroke it. Tap
anywhere else to drop food there. Touch does not work through the cube.

Serial commands: `f` feed, `p` play, `t` pet, `l` lights, `c` crab, `n` next pet,
`m` mirror, `v` hologram or screen art, `i` invert colours, `h` meters, `k` captions,
`s` pet time (1x, 10x, 60x), `r` reset the pet, `?` help.

The firmware saves the pet's stats and all settings to flash every minute and after each settings change.

## Settings

`firmware/src/config.h` holds the pins and the defaults:

- **Mirror** (default on). The reflector flips the picture, so the firmware draws it mirrored.
- **Hologram art** (default on). The pet uses the art painted on black. Black is invisible in the cube, so only the pet and its scene glow. Send `v` for the full-colour backdrops.
- **Pet time** (default 1x). Stats change in real time. Use 10x or 60x to test hunger and sleep quickly.
- **Meters and captions** (default on). Three stat bars in the corner and short messages along the bottom.
- **Names.** Pip, Ash, Spike, Atom and Onyx.

## How it works

- `firmware/src/world.cpp`: stats, actions, and each pet's behaviour (`octoAI`, `wolfAI`, `dragonAI`).
- `firmware/src/draw.cpp`: the scenes and the pets, drawn call for call as in the emulator.
- `firmware/src/gfx.cpp`: the drawing layer. It has the same calls as the emulator's `g` object, and it draws into a full-screen 16-bit sprite in PSRAM. The sprite goes to the panel once per frame.
- `firmware/src/display.h`: the LovyanGFX setup for the board (pins, panel, backlight, touch).
- `firmware/assets/*.bin`: the painted backdrops and the wolf sprite sheet, as raw RGB565. PlatformIO links them into flash.

### Update the art

The emulator is the source of the art. After you change an image in `emulator/index.html`, run:

```sh
pip install pillow
python tools/extract_assets.py
```

This rewrites `firmware/assets/*.bin` and `firmware/src/wolf_sheet.h`.

### Check the firmware on a PC

`tools/sim` builds the firmware's pet code for Linux with SDL2. It renders frames to image files, so you can compare the port with the emulator without a board.

```sh
sudo apt install libsdl2-dev
cd firmware && pio pkg install && cd ..   # downloads LovyanGFX into firmware/.pio
tools/sim/build.sh
mkdir -p frames && tools/sim/render frames
```

## Emulator hosting

The emulator is a static site on Vercel (project `peppers-pets`, team `griffis-fun`).
`vercel.json` serves the `emulator/` folder. To deploy by hand:

```sh
vercel deploy --prod
```

## Not done yet

- **Sound.** The board has a speaker amplifier (ES8311 codec). The wolf's howl and the crunch when Pip or Spike eats are silent on the device for now.
- **Time away.** The board has no clock, so stats do not change while it is off. They continue from the last save.
- **Custom wolf sheet.** The emulator's "My sheet" option is not on the device. Put a new sheet in the emulator and run the art script instead.
