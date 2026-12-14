#pragma once
// Call after the display (and so the touch I2C bus) is set up.
void audioInit();
// Play the crunch. size: 1 crab, .6 cricket, .4 fly (as in the emulator). delay in seconds.
void crunch(float size = 1, float delaySec = 0);
extern bool soundOn;
// The wolf's howl (synthesized like the emulator's), starting 0.45 s from now.
void playHowl();
extern float volume;  // master level, 1 = as set in config.h
void playAlarm();  // four quick beeps (the alarm clock repeats it)
void playChime();  // three rising notes when a love note arrives
