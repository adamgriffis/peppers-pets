// The touch toolbar. A small tab sits in the bottom-right corner. Tap it and a bar of
// five buttons slides up: Feed, Play, Treat, Lights and Next pet. It hides again after
// a few seconds without a tap. Taps on the pet stroke it, and taps on the scene drop food
// (see tapAt in world.cpp). The emulator draws the same bar (search for "toolbar").
#pragma once

void uiStep(float dt);
// Returns true when the tap hit the tab or the bar, so the scene must not use it.
bool uiTap(float x, float y);
void uiDraw();
bool uiOpen();
void nextPet();  // in main.cpp (the sim has its own)
