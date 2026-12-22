// A race: driving, rivals, laps and places.
#pragma once
#include "track.h"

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
};

struct Race {
  uint16_t runSeed;
  uint8_t number;         // 1 = the first race of the run
  uint8_t countdown;      // frames to the flag
  uint8_t place;          // the player's place, 1 to KARTS
  uint16_t time;          // frames since the flag
  uint16_t lapStart, bestLap;
};

extern Race race;
extern Kart kart[KARTS];

enum RaceResult : uint8_t { RACE_ON, RACE_DONE };

void raceStart(uint16_t runSeed, uint8_t number);
uint8_t raceUpdate(uint8_t buttons);     // one frame; buttons drive kart 0
uint8_t driveBot(uint8_t i);             // the buttons a rival would press
bool offRoad(const Kart& k);
