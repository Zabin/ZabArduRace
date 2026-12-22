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
void fbItem();             // an item box: the reel spins
void fbFire(bool drop);    // someone near fires or drops something
void fbHit();              // the player's weapon hit a rival
void fbHurt();             // the player is hit
void fbClang();            // the player's plating took a hit
void fbPlate();            // plating goes on
void fbStorm();
void fbBlast();            // an explosion near the player: a flash
void fbWarn();             // something is coming from behind
void fbScrap();            // a bit of scrap from a box
void fbBuy();              // paid for something in the garage
void fbDeny();             // can't pay
enum Jingle : uint8_t { JG_TITLE, JG_WIN, JG_LOSE };
void fbJingle(uint8_t j);

// Arduboy only (feedback.cpp).
void fbBegin();
void fbReset();
void fbFrame();            // once a frame
uint16_t fxRand();         // for effects and new seeds (not the map PRNG)
void fxSeed(uint16_t s);
void fbToggleSound();
