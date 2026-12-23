// A race: driving, rivals, laps and places.
#pragma once
#include "track.h"
#include "run.h"

struct Kart {
  uint16_t x, y;          // 1024 a cell
  uint16_t ang, mov;      // where it points and where it moves (256 * angle)
  int16_t speed;          // 1/16 unit a frame
  int8_t steer;           // -16 (left) to 16
  int8_t drift;           // 0, or the side being drifted to (-1, 1)
  uint8_t charge;         // frames of drift
  uint8_t boost;          // frames of boost left
  uint8_t wp;             // the waypoint last passed
  uint8_t lap;            // 0 on the grid, 1 from the first crossing of the line
  int8_t lane;            // rivals: the line they drive, units of 1/16 cell
  uint8_t top;            // top speed, percent of TOP_SPEED
  uint8_t hull;           // 0 = wrecked, out of the race
  uint8_t item, roll;     // the Weapon held; frames until the reel stops
  uint8_t held;           // rivals: how long they have held it
  uint8_t spin;           // over SPIN_GRACE: spinning out; then safe for a while
  uint8_t plate, slow;    // frames left of plating, of a dust storm
};

struct Race {
  uint16_t runSeed;
  uint8_t number;         // 1 = the first race of the run
  uint8_t countdown;      // frames to the flag
  uint8_t place;          // the player's place, 1 to KARTS
  uint16_t time;          // frames since the flag
  uint16_t lapStart, bestLap;
  uint8_t bHeld;          // B fires when let go before it counts as a pause
  bool bDown;             // down was pressed with it: drop it or fire back
  uint8_t scrap;          // found and won in this race, on top of the place's pay
  uint8_t spare;          // Hoarder: the second item
  bool twin;              // Twin: the next shot is the second of two
  uint8_t slip;           // Slipstream: frames left of it
  uint8_t warn;           // frames left of the warning about a shot from behind
  uint8_t note;           // the weapon the line under the item box is about
  uint8_t noteKind;       // a Note
  uint8_t noteTime;       // frames left of it
};

extern Race race;
extern Kart kart[KARTS];

enum RaceResult : uint8_t { RACE_ON, RACE_DONE, RACE_WRECKED };

void raceStart(uint16_t runSeed, uint8_t number);
uint8_t raceUpdate(uint8_t buttons);     // one frame; buttons drive kart 0
uint8_t driveBot(uint8_t i);             // the buttons a rival would press
// Still on the track: not wrecked and not home yet.
inline bool racing(const Kart& k) { return k.hull && k.lap <= LAPS; }
bool offRoad(const Kart& k);
uint8_t placeOf(uint8_t i);
inline bool isDuel(uint8_t number) { return !(number % DUEL_EVERY); }
inline uint8_t warlord(uint8_t number) { return (number / DUEL_EVERY - 1) & 3; }   // which of the four
uint8_t warHull(uint8_t number);
bool raceLost();                         // wrecked, last, or beaten by a warlord
uint8_t driftNeed();                     // frames of drift that earn the player a boost
