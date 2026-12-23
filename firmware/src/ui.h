// The touch toolbar: a bar of five buttons along the bottom edge (Feed, Play, Treat,
// Lights and Next pet). A small handle on top of the bar, at the right, collapses it.
// Then a tab sits in the bottom-right corner: tap it to bring the bar back.
// With UI_BAR_ALWAYS 1 (the default) the bar starts open and stays open until collapsed.
// With UI_BAR_ALWAYS 0 it starts collapsed and hides by itself after UI_HIDE_S seconds. Taps on the pet stroke it, and taps on the scene drop food
// (see tapAt in world.cpp). The emulator draws the same bar (search for "toolbar").
#pragma once

void uiStep(float dt);
// Returns true when the tap hit the tab or the bar, so the scene must not use it.
bool uiTap(float x, float y);
void uiDraw();
bool uiOpen();
// While the bar is up the finished scene moves up by this many rows, so the bar covers only the ground (see draw()).
int uiLift();
void nextPet();  // in main.cpp (the sim has its own)
