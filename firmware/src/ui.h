// The touch toolbar: a bar of five buttons along the bottom edge (Feed, Play, Treat,
// Lights and Next pet). By default it always shows. With UI_BAR_ALWAYS 0, a small tab
// sits in the bottom-right corner instead, and the bar slides up for a few seconds. Taps on the pet stroke it, and taps on the scene drop food
// (see tapAt in world.cpp). The emulator draws the same bar (search for "toolbar").
#pragma once

void uiStep(float dt);
// Returns true when the tap hit the tab or the bar, so the scene must not use it.
bool uiTap(float x, float y);
void uiDraw();
bool uiOpen();
void nextPet();  // in main.cpp (the sim has its own)
