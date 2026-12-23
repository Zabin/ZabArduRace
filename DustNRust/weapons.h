// Item boxes, the seven weapons and hull damage.
#pragma once
#include "race.h"

enum Weapon : uint8_t {
  W_NONE, W_HARPOON, W_HOUND, W_SPIKES, W_DRUM, W_NITRO, W_PLATING, W_STORM,
  W_COUNT, W_BLAST = W_COUNT      // a blast in the shot list, only drawn
};

// Everything flying or lying on the track.
struct Shot {             // 9 bytes
  uint8_t type;           // a Weapon; W_NONE = free
  uint8_t owner;
  uint16_t x, y;
  uint8_t dir;
  uint8_t step;           // units of 2 a frame; 0 lies still
  uint8_t life;           // frames left (4 frames each when it lies still)
};
#define SHOTS 8
extern Shot shot[SHOTS];

// Item boxes: BOX_ROWS rows of three across the road, worked out from the
// waypoints. Only the time until each comes back is stored.
#define BOX_ROWS 4
#define BOXES (BOX_ROWS * 3)
extern uint8_t boxTimer[BOXES];
void boxAt(uint8_t i, uint16_t& x, uint16_t& y);

void weaponsReset();
void weaponsUpdate();                    // boxes, shots, storms
void useItem(uint8_t i, bool back);      // fires or drops what rig i holds
uint8_t botFire(uint8_t i);              // the buttons a rival would press: 0, B or B + down
bool hitKart(uint8_t i, uint8_t damage, uint8_t by);   // false: it did no harm

// The line under the item box: what a weapon just picked up does, and which
// one hit the player or was the player's hit.
enum Note : uint8_t { NOTE_GOT, NOTE_HURT, NOTE_HIT };
void note(uint8_t w, uint8_t kind);
void noteHit(uint8_t i, uint8_t by, uint8_t w);
void boostKart(uint8_t i, uint8_t frames);   // in race.cpp
void dropSpikes(uint8_t i);
bool rigAhead(uint8_t i, int16_t r);     // a rig close in front of rig i
bool shotComing();                       // something is about to hit the player from behind

#ifndef __AVR__
extern long statFired[W_COUNT], statHits[W_COUNT], statTaken;   // for the Monte Carlo
#define STAT(x) (x)
#else
#define STAT(x)
#endif
