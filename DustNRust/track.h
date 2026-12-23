// Circuits: a seeded closed curve, painted as road into a bitmap and kept
// as waypoints. Also the map PRNG and the sine table.
#pragma once
#include "config.h"

extern uint8_t roadMap[MAP_BYTES];       // row by row, bit 0 = leftmost cell
struct Waypoint { uint8_t x, y; };       // quarter cells
extern Waypoint way[WAYPOINTS];

// Angles: 256 to a turn, 0 = +x, 64 = +y (down on the map).
int8_t sin8(uint8_t a);                  // -127..127
inline int8_t cos8(uint8_t a) { return sin8(a + 64); }

void rngSeed(uint16_t s);
uint16_t rngNext();
uint8_t rngRange(uint8_t n);             // 0..n-1
uint16_t raceSeed(uint16_t runSeed, uint8_t race);

uint8_t trackGenerate(uint16_t seed);    // returns how many tries it took
inline bool roadAt(uint16_t x, uint16_t y) {
  uint8_t cx = x >> 10;
  return roadMap[(uint16_t)((y >> 8) & 0xFC) << 1 | cx >> 3] & (1 << (cx & 7));
}
inline uint16_t wayX(uint8_t i) { return (uint16_t)way[i & (WAYPOINTS - 1)].x << 8; }
inline uint16_t wayY(uint8_t i) { return (uint16_t)way[i & (WAYPOINTS - 1)].y << 8; }
// A point beside waypoint i, out / 10 cells or so from the middle of the road.
void wayBeside(uint8_t i, int8_t out, uint16_t& x, uint16_t& y);
uint16_t wayDist(uint16_t x, uint16_t y, uint8_t i);   // squared, coarse
uint8_t wayAngle(uint8_t i);             // direction of the road at a waypoint
