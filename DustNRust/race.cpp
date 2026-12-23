#include "weapons.h"
#include "feedback.h"
#include <string.h>

Race race;
Kart kart[KARTS];

bool offRoad(const Kart& k) { return !roadAt(k.x, k.y); }

// ---------------------------------------------------------------- driving

uint8_t driftNeed() { return perk(P_SPARKS) ? DRIFT_CHARGE * 2 / 3 : DRIFT_CHARGE; }

void boostKart(uint8_t i, uint8_t frames) {
  if (!i) {
    if (perk(P_LONGBURN)) frames += frames >> 1;
    fbBoost();
  }
  kart[i].boost = frames;
}

// Every perk here is the player's: rivals have none.
static void drive(uint8_t i, uint8_t b) {
  Kart& k = kart[i];
  bool player = !i;
  uint8_t need = player ? driftNeed() : DRIFT_CHARGE;
  if (k.plate) k.plate--;
  if (k.slow) k.slow--;
  if (k.roll && !--k.roll && player) note(k.item, NOTE_GOT);
  bool spinning = k.spin > SPIN_GRACE;
  if (k.spin) k.spin--;
  if (spinning) b = 0;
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
    if (k.charge >= need) boostKart(i, player && perk(P_DOUBLE) && k.charge >= need * 2 ? DRIFT_BOOST * 2 : DRIFT_BOOST);
    k.drift = 0;
  }
  bool rough = offRoad(k);
  if (k.drift) {
    if (rough) k.charge = 0;             // no charging in the sand
    else if (k.charge < 255) {
      k.charge++;
      if (player && (k.charge == need || (perk(P_DOUBLE) && k.charge == need * 2))) fbCharged();
    }
    if (player && !(k.charge & 7)) fbSkid();
    int16_t t = DRIFT_TURN;
    if (player) t += run.level[CHASSIS] * 8;
    if (!rough && k.charge < DRIFT_EASE) t = t / DRIFT_EASE * k.charge;
    k.ang += k.drift * t + k.steer * DRIFT_STEER;
  } else {
    // Turning needs some speed, and is full from a third of the top speed.
    int16_t t = k.speed > TOP_SPEED / 3 ? 28 : k.speed / 36;
    if (player) t += run.level[CHASSIS];
    k.ang += k.steer * t;
  }
  // The rig's motion swings round to where it points: fast on grip, slowly
  // in a drift.
  int16_t slip = k.ang - k.mov;
  k.mov += k.drift ? (slip >> 4) * DRIFT_GRIP : slip >> 1;

  uint8_t pct = k.top, pull = 24;
  if (player) {
    pull += run.level[ENGINE] * 2;
    if (perk(P_REDLINE) && k.hull * 2 <= runMaxHull()) pct += 8;
    if (race.slip) { race.slip--; pct += SLIP_SPEED; }
  }
  int16_t top = TOP_SPEED / 100 * pct;
  if (k.boost) { k.boost--; top += BOOST_SPEED; }
  else if (rough) top = player && perk(P_DUNE) ? top - (top >> 2) : top >> 1;
  if (b & BTN_DOWN) top = TOP_SPEED / 4;
  if (k.slow) top -= top >> 2;
  if (spinning) top = 0;
  if (top > SPEED_CAP) top = SPEED_CAP;
  if (k.speed < top) {
    k.speed += k.boost ? 160 : pull + ((top - k.speed) >> 5);
    if (k.speed > top) k.speed = top;
  } else if (k.speed > top) {
    k.speed -= (b & BTN_DOWN) ? 110 : 60;
    if (k.speed < top) k.speed = top;
  }
  uint8_t v = k.speed >> 4, dir = k.mov >> 8;     // at most 250
  k.x += (cos8(dir) * v) >> 7;
  k.y += (sin8(dir) * v) >> 7;
  if (!player || (race.time & 7)) return;
  if (perk(P_TRAIL) && k.boost) dropSpikes(0);
  if (perk(P_SLIPSTREAM) && rigAhead(0, 4 * CELL)) race.slip = 10;
}

// Rigs that touch are pushed apart, and the one behind loses speed.
static void bump(uint8_t i, uint8_t j) {
  Kart &a = kart[i], &b = kart[j];
  int16_t dx = b.x - a.x, dy = b.y - a.y;
  if (dx > 400 || dx < -400 || dy > 400 || dy < -400) return;
  int16_t px = dx >> 3, py = dy >> 3;
  if (!px && !py) px = 40;
  a.x -= px; a.y -= py;
  b.x += px; b.y += py;
  uint8_t dir = a.mov >> 8;
  Kart& behind = (int32_t)dx * cos8(dir) + (int32_t)dy * sin8(dir) > 0 ? a : b;
  behind.speed -= behind.speed >> 4;
  if (!i) {
    // Ram: a boosted hit from behind. Rims: a hit from the side.
    int16_t f = (dx * (int32_t)cos8(dir) + dy * (int32_t)sin8(dir)) >> 7;
    if (perk(P_RAM) && f > 0 && a.boost) hitKart(j, 2, 0);
    if (perk(P_RIMS) && f < 220 && f > -220) hitKart(j, 1, 0);
  }
  if (!i) fbBump();
  // Plating makes a ram hurt.
  bool pa = a.plate, pb = b.plate;
  if (pa && !pb) { STAT(statHits[W_PLATING]++); if (hitKart(j, 1, i)) noteHit(j, i, W_PLATING); }
  if (pb && !pa) { STAT(statHits[W_PLATING]++); if (hitKart(i, 1, j)) noteHit(i, j, W_PLATING); }
}

// ---------------------------------------------------------------- progress

// Moves on to the next waypoints once they are nearer. Only a few ahead
// count, so cutting across the middle of the circuit gains nothing.
static void progress(Kart& k) {
  uint16_t best = wayDist(k.x, k.y, k.wp);
  uint8_t to = 0;
  for (uint8_t i = 1; i <= 3; i++) {
    uint16_t d = wayDist(k.x, k.y, k.wp + i);
    if (d < best) { best = d; to = i; }
  }
  k.wp += to;
  if (k.wp >= WAYPOINTS) { k.wp -= WAYPOINTS; k.lap++; }
}

static uint16_t toNext(const Kart& k) { return wayDist(k.x, k.y, k.wp + 1); }

// Wrecks come last.
static uint16_t distance(const Kart& k) { return k.hull ? (uint16_t)k.lap * WAYPOINTS + k.wp : 0; }

uint8_t placeOf(uint8_t me) {
  uint8_t p = 1;
  uint16_t mine = distance(kart[me]);
  for (uint8_t i = 0; i < KARTS; i++) {
    if (i == me) continue;
    uint16_t d = distance(kart[i]);
    if (d > mine || (d == mine && toNext(kart[i]) < toNext(kart[me]))) p++;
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
  uint8_t more = race.number;
  if (more > HARD_RACE) more = more > 30 ? 50 : more * 2 - HARD_RACE;
  uint8_t base = RIVAL_SPEED + more + i * 2 - 3;
  if (isDuel(race.number)) base += WAR_SPEED;
  kart[i].top = base + gap;
}

// ---------------------------------------------------------------- warlords

// The two items each warlord fights with: Grind, Kennel, Bulwark, Sirocco.
static const uint8_t WAR_ITEMS[4][2] ROM = {
  { W_SPIKES, W_DRUM }, { W_HOUND, W_HARPOON }, { W_PLATING, W_HARPOON }, { W_STORM, W_DRUM } };

uint8_t warHull(uint8_t number) { return number > 40 ? WAR_HULL + 40 : WAR_HULL + number; }

bool raceLost() { return !kart[0].hull || race.place > (isDuel(race.number) ? 1 : KARTS - 1); }

// ---------------------------------------------------------------- race

void raceStart(uint16_t runSeed, uint8_t number) {
  memset(&race, 0, sizeof(race));
  memset(kart, 0, sizeof(kart));
  race.runSeed = runSeed;
  race.number = number;
  race.countdown = COUNTDOWN;
  race.place = KARTS;
  trackGenerate(raceSeed(runSeed, number));
  if (!run.hull) run.hull = runMaxHull();     // a test's race outside a run
  weaponsReset();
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
    k.hull = i ? RIVAL_HULL + number / RIVAL_HULL_EVERY : run.hull;
    k.lane = (int8_t)rngRange(33) - 16;
  }
  if (isDuel(number)) {                    // alone with the warlord
    kart[1].hull = warHull(number);
    kart[2].hull = kart[3].hull = 0;
    race.place = 2;
  }
  kart[0].top += run.level[ENGINE] * ENGINE_SPEED / 4;
}

static uint8_t finish() {
  if (isDuel(race.number) && race.place == 1) race.scrap += PAY_WARLORD;
  return RACE_DONE;
}

uint8_t raceUpdate(uint8_t buttons) {
  if (race.countdown) {
    race.countdown--;
    if (race.countdown % FPS == 0) fbCount(!race.countdown);
    if (!race.countdown && perk(P_HOTSTART)) boostKart(0, 60);
    return RACE_ON;
  }
  race.time++;
  uint8_t lap = kart[0].lap, running = 0;

  // B fires when it is let go, so that holding it can mean pause.
  if (buttons & BTN_B) {
    if (race.bHeld < 255) race.bHeld++;
    if (buttons & BTN_DOWN) race.bDown = true;
  } else {
    if (race.bHeld && race.bHeld < HOLD_PAUSE) useItem(0, race.bDown);
    race.bDown = false;
    race.bHeld = 0;
  }
  for (uint8_t i = 0; i < KARTS; i++) {
    Kart& k = kart[i];
    if (!racing(k)) continue;
    if (i) {
      setPace(i);
      running++;
      uint8_t f = botFire(i);
      if (f) useItem(i, f & BTN_DOWN);
    }
    drive(i, i ? driveBot(i) : buttons);
  }
  for (uint8_t i = 0; i < KARTS; i++)
    for (uint8_t j = i + 1; j < KARTS; j++)
      if (racing(kart[i]) && racing(kart[j])) bump(i, j);
  if (isDuel(race.number) && !kart[1].item && !(race.time % WAR_REARM))
    kart[1].item = romU8(WAR_ITEMS[warlord(race.number)][rngNext() & 1]);
  weaponsUpdate();
  for (uint8_t i = 0; i < KARTS; i++) if (racing(kart[i])) progress(kart[i]);
  if (race.warn) race.warn--;
  if (race.noteTime) race.noteTime--;
  if (!(race.time & 7) && shotComing()) { race.warn = 9; fbWarn(); }
  if (!kart[0].hull) return RACE_WRECKED;
  race.place = placeOf(0);
  if (kart[0].lap != lap) {
    if (lap) {
      uint16_t t = race.time - race.lapStart;
      if (!race.bestLap || t < race.bestLap) race.bestLap = t;
    }
    race.lapStart = race.time;
    if (kart[0].lap > LAPS) return finish();
    if (lap) fbLap();
  }
  // Everyone else is home or wrecked, so the places are settled.
  if (!running) return finish();
  return RACE_ON;
}
