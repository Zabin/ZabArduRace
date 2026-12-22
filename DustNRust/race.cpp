#include "race.h"
#include "feedback.h"
#include <string.h>

Race race;
Kart kart[KARTS];

bool offRoad(const Kart& k) { return !roadAt(k.x, k.y); }

// ---------------------------------------------------------------- driving

static void drive(Kart& k, uint8_t b, bool player) {
  int8_t want = 0;
  if (b & BTN_LEFT) want = -16;
  if (b & BTN_RIGHT) want += 16;
  if (k.steer < want) k.steer += 4;
  if (k.steer > want) k.steer -= 4;

  // Drift: hold A in a bend. The side is fixed until A is let go; steering
  // with it tightens the turn, steering against it opens it.
  if ((b & BTN_A) && !(b & BTN_DOWN) && k.speed > TOP_SPEED / 3) {
    if (!k.drift && want) {
      k.drift = want > 0 ? 1 : -1;
      k.charge = 0;
    }
  } else if (k.drift) {
    if (k.charge >= DRIFT_CHARGE) {
      k.boost = DRIFT_BOOST;
      if (player) fbBoost();
    }
    k.drift = 0;
  }
  bool rough = offRoad(k);
  if (k.drift) {
    if (rough) k.charge = 0;             // no charging in the sand
    else if (k.charge < 255 && ++k.charge == DRIFT_CHARGE && player) fbCharged();
    if (player && !(k.charge & 7)) fbSkid();
    k.ang += k.drift * 500 + k.steer * 16;
  } else {
    // Turning needs some speed, and is full from a third of the top speed.
    int16_t t = k.speed > TOP_SPEED / 3 ? 28 : k.speed / 36;
    k.ang += k.steer * t;
  }
  // The rig's motion swings round to where it points: fast on grip, slowly
  // in a drift.
  int16_t slip = k.ang - k.mov;
  k.mov += k.drift ? slip >> 3 : slip >> 1;

  int16_t top = TOP_SPEED / 100 * k.top;
  if (k.boost) { k.boost--; top += BOOST_SPEED; }
  else if (rough) top >>= 1;
  if (b & BTN_DOWN) top = TOP_SPEED / 4;
  if (top > SPEED_CAP) top = SPEED_CAP;
  if (k.speed < top) {
    k.speed += k.boost ? 160 : 24 + ((top - k.speed) >> 5);
    if (k.speed > top) k.speed = top;
  } else if (k.speed > top) {
    k.speed -= (b & BTN_DOWN) ? 110 : 60;
    if (k.speed < top) k.speed = top;
  }
  uint8_t v = k.speed >> 4, dir = k.mov >> 8;     // at most 250
  k.x += (cos8(dir) * v) >> 7;
  k.y += (sin8(dir) * v) >> 7;
}

// Rigs that touch are pushed apart, and the one behind loses speed.
static void bump(Kart& a, Kart& b, bool player) {
  int16_t dx = b.x - a.x, dy = b.y - a.y;
  if (dx > 400 || dx < -400 || dy > 400 || dy < -400) return;
  int16_t px = dx >> 3, py = dy >> 3;
  if (!px && !py) px = 40;
  a.x -= px; a.y -= py;
  b.x += px; b.y += py;
  uint8_t dir = a.mov >> 8;
  Kart& behind = (int32_t)dx * cos8(dir) + (int32_t)dy * sin8(dir) > 0 ? a : b;
  behind.speed -= behind.speed >> 4;
  if (player) fbBump();
}

// ---------------------------------------------------------------- progress

static uint16_t wayDist(const Kart& k, uint8_t i) {   // squared, coarse
  int16_t dx = (int16_t)(wayX(i) - k.x) >> 7, dy = (int16_t)(wayY(i) - k.y) >> 7;
  if (dx < 0) dx = -dx;
  if (dy < 0) dy = -dy;
  if (dx > 180 || dy > 180) return 65535;
  return (uint16_t)(dx * dx) + (uint16_t)(dy * dy);
}

// Moves on to the next waypoints once they are nearer. Only a few ahead
// count, so cutting across the middle of the circuit gains nothing.
static void progress(Kart& k) {
  uint16_t best = wayDist(k, k.wp);
  uint8_t to = 0;
  for (uint8_t i = 1; i <= 3; i++) {
    uint16_t d = wayDist(k, k.wp + i);
    if (d < best) { best = d; to = i; }
  }
  k.wp += to;
  if (k.wp >= WAYPOINTS) { k.wp -= WAYPOINTS; k.lap++; }
}

static uint16_t distance(const Kart& k) { return (uint16_t)k.lap * WAYPOINTS + k.wp; }

static uint8_t placeOf(uint8_t me) {
  uint8_t p = 1;
  uint16_t mine = distance(kart[me]);
  for (uint8_t i = 0; i < KARTS; i++) {
    if (i == me) continue;
    uint16_t d = distance(kart[i]);
    if (d > mine || (d == mine && wayDist(kart[i], kart[i].wp + 1) < wayDist(kart[me], kart[me].wp + 1))) p++;
  }
  return p;
}

// ---------------------------------------------------------------- rivals

// Steers for a point two waypoints on, moved sideways to the rig's own
// line, using cross and dot products instead of an arctangent.
uint8_t driveBot(uint8_t i) {
  const Kart& k = kart[i];
  uint8_t t = k.wp + 2, dir = k.ang >> 8;
  const Waypoint a = way[t & (WAYPOINTS - 1)], b = way[(t + 1) & (WAYPOINTS - 1)];
  // Across the road here: the step to the next waypoint, a quarter turn on.
  int16_t dx = (int16_t)(wayX(t) - k.x) >> 5, dy = (int16_t)(wayY(t) - k.y) >> 5;
  dx -= ((int8_t)(b.y - a.y) * k.lane) >> 3;
  dy += ((int8_t)(b.x - a.x) * k.lane) >> 3;
  int16_t c = cos8(dir), s = sin8(dir);
  int16_t ahead = ((int32_t)dx * c + (int32_t)dy * s) >> 7;
  int16_t side = ((int32_t)dy * c - (int32_t)dx * s) >> 7;
  int16_t off = side < 0 ? -side : side;
  uint8_t out = 0;
  if (off * 10 > ahead) out = side < 0 ? BTN_LEFT : BTN_RIGHT;
  if (k.drift) {                        // hold a drift while the bend lasts
    if ((side < 0) == (k.drift < 0) && off * 6 > ahead) out |= BTN_A;
  } else if (off * 5 > ahead * 3) {
    out |= BTN_A;
  }
  if (off > ahead + (ahead >> 1)) out = (out & ~BTN_A) | BTN_DOWN;
  return out;
}

// Catch-up: a few percent faster behind the player, slower ahead.
static void setPace(uint8_t i) {
  int8_t gap = 0;
#if CATCHUP
  int16_t d = distance(kart[0]) - distance(kart[i]);
  gap = d > 24 ? 6 : d < -24 ? -6 : d / 4;
#endif
  uint8_t base = RIVAL_SPEED + (race.number > 40 ? 40 : race.number) + i * 2 - 3;
  kart[i].top = base + gap;
}

// ---------------------------------------------------------------- race

void raceStart(uint16_t runSeed, uint8_t number) {
  memset(&race, 0, sizeof(race));
  memset(kart, 0, sizeof(kart));
  race.runSeed = runSeed;
  race.number = number;
  race.countdown = COUNTDOWN;
  race.place = KARTS;
  trackGenerate(raceSeed(runSeed, number));
  for (uint8_t i = 0; i < KARTS; i++) {
    Kart& k = kart[i];
    // The grid: two by two before the line, the player at the back.
    uint8_t slot = KARTS - 1 - i;
    k.wp = WAYPOINTS - 1 - (slot >> 1);
    uint8_t a = wayAngle(k.wp);
    int8_t across = slot & 1 ? 5 : -5;
    k.x = wayX(k.wp) - sin8(a) * across;
    k.y = wayY(k.wp) + cos8(a) * across;
    k.ang = k.mov = (uint16_t)a << 8;
    k.top = 100;
    k.lane = (int8_t)rngRange(33) - 16;
  }
}

uint8_t raceUpdate(uint8_t buttons) {
  if (race.countdown) {
    race.countdown--;
    if (race.countdown % FPS == 0) fbCount(!race.countdown);
    return RACE_ON;
  }
  race.time++;
  uint8_t lap = kart[0].lap;
  for (uint8_t i = 0; i < KARTS; i++) {
    if (i) setPace(i);
    drive(kart[i], i ? driveBot(i) : buttons, !i);
  }
  for (uint8_t i = 0; i < KARTS; i++)
    for (uint8_t j = i + 1; j < KARTS; j++) bump(kart[i], kart[j], !i);
  for (uint8_t i = 0; i < KARTS; i++) progress(kart[i]);
  race.place = placeOf(0);
  if (kart[0].lap != lap) {
    if (lap) {
      uint16_t t = race.time - race.lapStart;
      if (!race.bestLap || t < race.bestLap) race.bestLap = t;
    }
    race.lapStart = race.time;
    if (kart[0].lap > LAPS) return RACE_DONE;
    if (lap) fbLap();
  }
  return RACE_ON;
}
