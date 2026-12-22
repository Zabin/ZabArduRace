#include "track.h"
#include <string.h>

uint8_t roadMap[MAP_BYTES];
Waypoint way[WAYPOINTS];

static uint16_t rngState = 1;

// ---------------------------------------------------------------- maths

static const int8_t SINE[65] ROM = {
  0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, 49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88, 90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127 };

int8_t sin8(uint8_t a) {
  uint8_t i = a & 63;
  if (a & 64) i = 64 - i;
  int8_t v = romS8(SINE[i]);
  return a & 128 ? -v : v;
}

void rngSeed(uint16_t s) { rngState = s ? s : 0xACE1; }

uint16_t rngNext() {
  // 16-bit xorshift (7, 9, 8): full period of 65535.
  rngState ^= rngState << 7;
  rngState ^= rngState >> 9;
  rngState ^= rngState << 8;
  return rngState;
}

uint8_t rngRange(uint8_t n) { return n ? rngNext() % n : 0; }

uint16_t raceSeed(uint16_t runSeed, uint8_t race) {
  uint16_t s = runSeed + (uint16_t)race * 40503u;
  return s ? s : 1;
}

// ---------------------------------------------------------------- circuits

#define CORNERS 16                         // control points round the ring
#define STEPS (WAYPOINTS / CORNERS)       // waypoints from one to the next
#define ROAD_R 9                          // road half width, quarter cells
#define ROAD_GAP 30                       // closest two stretches may come

// Catmull-Rom weights of the 4 control points around each step, in 64ths.
static const int8_t SPLINE[STEPS][4] ROM = {
{ 0, 64, 0, 0 },
  { -4, 56, 14, -2 },
  { -4, 36, 36, -4 },
  { -2, 14, 56, -4 } };

static int16_t gap(uint8_t a, uint8_t b) { return a > b ? a - b : b - a; }

// The curve must stay on the map, not come near itself and not double back
// in a needle too sharp to drive.
static bool trackOk() {
  for (uint8_t i = 0; i < WAYPOINTS; i++) {
    const Waypoint a = way[i];
    if (a.x < 14 || a.y < 14 || a.x > 241 || a.y > 241) return false;
    const Waypoint b = way[(i + 2) & (WAYPOINTS - 1)], c = way[(i + 4) & (WAYPOINTS - 1)];
    if ((b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y) < 0) return false;
    for (uint8_t j = i + 9; j < WAYPOINTS && j < i + WAYPOINTS - 8; j++) {
      int16_t dx = gap(a.x, way[j].x), dy = gap(a.y, way[j].y);
      if (dx < ROAD_GAP && dy < ROAD_GAP && dx * dx + dy * dy < ROAD_GAP * ROAD_GAP) return false;
    }
  }
  return true;
}

// A disc of road around a point (quarter cells): every cell whose centre is
// inside it.
static void paint(uint8_t x, uint8_t y) {
  for (uint8_t cy = (y - ROAD_R) >> 2; cy <= (y + ROAD_R) >> 2; cy++)
    for (uint8_t cx = (x - ROAD_R) >> 2; cx <= (x + ROAD_R) >> 2; cx++) {
      int8_t dx = cx * 4 + 2 - x, dy = cy * 4 + 2 - y;
      if (dx * dx + dy * dy <= ROAD_R * ROAD_R)
        roadMap[(uint16_t)cy << 3 | cx >> 3] |= 1 << (cx & 7);
    }
}

uint8_t trackGenerate(uint16_t seed) {
  rngSeed(seed);
  int8_t px[CORNERS], py[CORNERS];       // half cells from the middle
  uint8_t tries = 0;
  do {
    // Each new try is tamer, so one is soon found, and seeds whose random
    // numbers fall in step still give different circuits.
    uint8_t wild = tries < 12 ? 31 - 2 * tries : 7;
    tries++;
    for (uint8_t i = 0; i < CORNERS; i++) {
      uint8_t a = i * (256 / CORNERS) + rngRange(9) - 4;
      uint8_t r = 39 - (wild >> 1) + rngRange(wild);   // 12 to 27 cells out
      px[i] = (cos8(a) * r) >> 7;
      py[i] = (sin8(a) * r) >> 7;
    }
    for (uint8_t i = 0; i < WAYPOINTS; i++) {
      int16_t x = 0, y = 0;
      for (uint8_t k = 0; k < 4; k++) {
        int8_t w = romS8(SPLINE[i % STEPS][k]);
        uint8_t c = (i / STEPS + k + CORNERS - 1) % CORNERS;
        x += w * px[c];
        y += w * py[c];
      }
      x = 128 + (x >> 5);
      y = 128 + (y >> 5);
      way[i].x = x < 0 ? 0 : x > 255 ? 255 : x;   // off the map: trackOk says no
      way[i].y = y < 0 ? 0 : y > 255 ? 255 : y;
    }
  } while (!trackOk() && tries < 250);

  memset(roadMap, 0, sizeof(roadMap));
  for (uint8_t i = 0; i < WAYPOINTS; i++) {
    const Waypoint a = way[i], b = way[(i + 1) & (WAYPOINTS - 1)];
    for (uint8_t k = 0; k < 8; k++)
      paint(a.x + ((b.x - a.x) * k >> 3), a.y + ((b.y - a.y) * k >> 3));
  }
  return tries;
}

void wayBeside(uint8_t i, int8_t out, uint16_t& x, uint16_t& y) {
  const Waypoint a = way[(i - 1) & (WAYPOINTS - 1)], b = way[(i + 1) & (WAYPOINTS - 1)];
  int8_t dx = b.x - a.x, dy = b.y - a.y;     // along the road, 8 to 50 long
  uint8_t len = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
  x = wayX(i) - dy * out / len * 100;
  y = wayY(i) + dx * out / len * 100;
}

uint16_t wayDist(uint16_t x, uint16_t y, uint8_t i) {
  int16_t dx = (int16_t)(wayX(i) - x) >> 7, dy = (int16_t)(wayY(i) - y) >> 7;
  if (dx < 0) dx = -dx;
  if (dy < 0) dy = -dy;
  if (dx > 180 || dy > 180) return 65535;
  return (uint16_t)(dx * dx) + (uint16_t)(dy * dy);
}

uint8_t wayAngle(uint8_t i) {
  const Waypoint a = way[(i - 1) & (WAYPOINTS - 1)], b = way[(i + 1) & (WAYPOINTS - 1)];
  int8_t dx = b.x - a.x, dy = b.y - a.y;
  uint8_t best = 0;
  int16_t top = -32767;
  for (uint8_t t = 0; t < 128; t++) {     // the angle that points most along it
    uint8_t ang = t * 2;
    int16_t d = (dx * cos8(ang) >> 1) + (dy * sin8(ang) >> 1);
    if (d > top) { top = d; best = ang; }
  }
  return best;
}
