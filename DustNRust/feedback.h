// LED and sound. Game logic calls the fb* event functions; feedback.cpp
// (Arduboy) plays them, test/stub_feedback.cpp only counts them.
#pragma once
#include <stdint.h>

void fbBoost();            // a drift boost fires
void fbCharged();          // the drift has earned one
void fbSkid();             // tyres, every few frames of a drift
void fbBump();             // two rigs touch
void fbLap();              // a new lap
void fbCount(bool go);     // countdown beep; go = the flag
enum Jingle : uint8_t { JG_TITLE, JG_WIN, JG_LOSE };
void fbJingle(uint8_t j);

// Arduboy only (feedback.cpp).
void fbBegin();
void fbReset();
void fbFrame();            // once a frame
uint16_t fxRand();         // for effects and new seeds (not the map PRNG)
void fxSeed(uint16_t s);
void fbToggleSound();
