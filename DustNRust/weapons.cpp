#include "weapons.h"
#include "feedback.h"
#include <string.h>

Shot shot[SHOTS];
uint8_t boxTimer[BOXES];
#ifndef __AVR__
long statFired[W_COUNT], statHits[W_COUNT], statTaken;
#endif

static Shot* freeShot();
static void addBlast(uint16_t x, uint16_t y);

// What a box gives, by place, in 64ths: better the further back you are.
static const uint8_t ODDS[KARTS][W_COUNT - 1] ROM = {
  // harpoon hound spikes drum nitro plating storm
  { 14,  0, 26,  8,  2, 14, 0 },
  { 14, 10, 12, 10,  8,  8, 2 },
  { 10, 14,  6, 10, 14,  6, 4 },
  {  4, 14,  2,  8, 22,  6, 8 } };
static const uint8_t DAMAGE[W_COUNT] ROM = { 0, 2, 2, 1, 3, 0, 1, 0 };

static bool near(uint16_t ax, uint16_t ay, uint16_t bx, uint16_t by, int16_t r) {
  int16_t dx = ax - bx, dy = ay - by;
  return dx < r && dx > -r && dy < r && dy > -r;
}

// The pair of weapons the player has picked as favourites.
static bool favourite(uint8_t w) {
  return (perk(P_HUNTER) && (w == W_HARPOON || w == W_HOUND)) || (perk(P_TRAPPER) && (w == W_SPIKES || w == W_DRUM));
}

// ---------------------------------------------------------------- damage

void note(uint8_t w, uint8_t kind) {
  race.note = w;
  race.noteKind = kind;
  race.noteTime = 50;
}

void noteHit(uint8_t i, uint8_t by, uint8_t w) {
  if (!i) note(w, NOTE_HURT);
  else if (!by) note(w, NOTE_HIT);
}

bool hitKart(uint8_t i, uint8_t damage, uint8_t by) {
  Kart& k = kart[i];
  if (!racing(k) || k.spin) return false;    // spinning, or just recovered
  if (k.plate) {
    k.plate = 0;
    k.spin = SPIN_GRACE;
    if (!i) fbClang();
    return false;
  }
  if (i && !by) {                         // the player's hit on a rival
    if (run.level[ARSENAL]) damage += ((rngNext() & 15) + run.level[ARSENAL] * ARSENAL_ODDS) >> 4;
    if (perk(P_SCAVENGER)) race.scrap++;
    if (k.hull <= damage) race.scrap += PAY_WRECK;
  }
  STAT(i ? 0 : statTaken += damage);
  k.hull = k.hull > damage ? k.hull - damage : 0;
  k.spin = !i && perk(P_CAGE) ? SPIN_GRACE + 10 : SPIN_TIME;
  if (isDuel(race.number) && i) k.spin = SPIN_GRACE + 12;      // a warlord shrugs it off
  else if (i && !by) k.spin += run.level[ARSENAL] * ARSENAL_SPIN;
  k.drift = 0;
  k.boost = 0;
  k.speed >>= 1;
  if (!i) fbHurt();
  else if (!by) fbHit();
  if (!k.hull) {
    k.item = k.roll = 0;
    addBlast(k.x, k.y);
  }
  return true;
}

static void addBlast(uint16_t x, uint16_t y) {
  if (Shot* s = freeShot()) {
    s->type = W_BLAST;
    s->x = x; s->y = y;
    s->step = 1;                          // so its life counts every frame
    s->life = 9;
  }
  if (near(x, y, kart[0].x, kart[0].y, 9 * CELL)) fbBlast();
}

// ---------------------------------------------------------------- items

static Shot* freeShot() {
  Shot* old = 0;
  for (uint8_t i = 0; i < SHOTS; i++) {
    Shot& s = shot[i];
    if (!s.type) return &s;
    if (!s.step && (!old || s.life < old->life)) old = &s;
  }
  return old;                             // full: the oldest thing lying about
}

void useItem(uint8_t i, bool back) {
  Kart& k = kart[i];
  uint8_t w = k.item;
  if (!w || k.roll || !racing(k) || k.spin > SPIN_GRACE) return;
  if (!i && perk(P_TWIN) && favourite(w) && !race.twin) {
    race.twin = true;                     // it stays for a second shot
  } else {
    k.item = W_NONE;
    if (!i) { k.item = race.spare; race.spare = W_NONE; race.twin = false; if (k.item) note(k.item, NOTE_GOT); }
  }
  k.held = 0;
  STAT(statFired[w]++);
  if (w == W_NITRO) { boostKart(i, NITRO_TIME); return; }
  if (w == W_PLATING) { k.plate = PLATE_TIME; if (!i) fbPlate(); return; }
  if (w == W_STORM) {
    uint8_t me = placeOf(i);
    for (uint8_t j = 0; j < KARTS; j++)
      if (j != i && racing(kart[j]) && placeOf(j) < me) {
        if (kart[j].plate) kart[j].plate = 0; else { kart[j].slow = STORM_TIME; noteHit(j, i, W_STORM); STAT(statHits[W_STORM]++); }
      }
    fbStorm();
    return;
  }
  Shot* s = freeShot();
  if (!s) return;
  if (w == W_SPIKES) back = true;
  if (w == W_HOUND) back = false;         // it runs the road one way only
  uint8_t dir = k.ang >> 8;
  if (back) dir += 128;
  s->type = w;
  s->owner = i;
  s->dir = dir;
  // Clear of the rig that fired it.
  s->x = k.x + (cos8(dir) * 5);
  s->y = k.y + (sin8(dir) * 5);
  s->step = 215;                          // harpoon: twice a rig's top speed
  s->life = 36;
  if (w == W_HOUND) { s->step = 145; s->life = 150; }
  if (w == W_DRUM) { s->step = 170; s->life = 15; }
  if (!i && race.twin && w == W_HARPOON) s->dir -= 3;   // a pair, side by side
  if (back && w != W_HARPOON) { s->step = 0; s->life = 200; }
  if (near(k.x, k.y, kart[0].x, kart[0].y, 8 * CELL)) fbFire(!s->step);
}

void dropSpikes(uint8_t i) {
  Shot* s = freeShot();
  if (!s) return;
  uint8_t dir = (kart[i].ang >> 8) + 128;
  s->type = W_SPIKES;
  s->owner = i;
  s->x = kart[i].x + cos8(dir) * 5;
  s->y = kart[i].y + sin8(dir) * 5;
  s->step = 0;
  s->life = 60;
}

// The place of a box on its row: 0 to 2 across the road.
void boxAt(uint8_t i, uint16_t& x, uint16_t& y) {
  wayBeside(i / 3 * (WAYPOINTS / BOX_ROWS) + 10, (int8_t)(i % 3) * 15 - 15, x, y);
}

static uint8_t roll(uint8_t i) {
  if (!i && (perk(P_HUNTER) || perk(P_TRAPPER)) && (rngNext() & 63) < 6 + run.level[ARSENAL] * 3) {
    bool second = rngNext() & 1;
    return perk(P_HUNTER) ? (second ? W_HOUND : W_HARPOON) : (second ? W_DRUM : W_SPIKES);
  }
  uint8_t r = rngNext() & 63, p = placeOf(i) - 1, w = 0;
  while (r >= romU8(ODDS[p][w])) r -= romU8(ODDS[p][w++]);
  return w + 1;
}

static void takeBox(uint8_t i) {
  if (kart[i].item) {                     // hands full
    if (i) return;
    if (perk(P_HOARDER) && !race.spare) race.spare = roll(0);
    else race.scrap++;                    // a box is worth a bit of scrap
    fbScrap();
    return;
  }
  kart[i].item = roll(i);
  kart[i].roll = 24;                      // the reel spins before it can be used
  kart[i].held = 0;
  if (!i) fbItem();
}

// ---------------------------------------------------------------- shots

// The nearest live rig in front of a point, no further than r and not more
// than about 30 degrees off dir; NOBODY if there is none.
#define NOBODY 0xFF
static uint8_t ahead(uint8_t me, uint16_t x, uint16_t y, uint8_t dir, int16_t r) {
  uint8_t best = NOBODY;
  int8_t c = cos8(dir), s = sin8(dir);
  for (uint8_t j = 0; j < KARTS; j++) {
    if (j == me || !racing(kart[j])) continue;
    int16_t dx = (int16_t)(kart[j].x - x) >> 3, dy = (int16_t)(kart[j].y - y) >> 3;
    int16_t f = ((int32_t)dx * c + (int32_t)dy * s) >> 4;
    int16_t side = ((int32_t)dy * c - (int32_t)dx * s) >> 4;
    if (side < 0) side = -side;
    if (f > 0 && f < r && side < (f >> 1) + 300) { r = f; best = j; }
  }
  return best;
}

// The damage of a shot; Heavy makes the player's favourites hit harder.
static uint8_t power(uint8_t w, uint8_t owner) {
  return romU8(DAMAGE[w]) + (!owner && perk(P_HEAVY) && favourite(w));
}

bool rigAhead(uint8_t i, int16_t r) { return ahead(i, kart[i].x, kart[i].y, kart[i].ang >> 8, r) != NOBODY; }

static void explode(Shot& s) {
  uint8_t owner = s.owner, hurt = power(W_DRUM, owner);
  int16_t r = hurt > romU8(DAMAGE[W_DRUM]) ? 1700 : 1200;
  uint16_t x = s.x, y = s.y;
  s.type = W_NONE;
  addBlast(x, y);
  for (uint8_t j = 0; j < KARTS; j++)
    if (racing(kart[j]) && near(x, y, kart[j].x, kart[j].y, r)) {
      STAT(j != owner && !kart[j].spin ? statHits[W_DRUM]++ : 0);
      if (hitKart(j, hurt, owner)) noteHit(j, owner, W_DRUM);
    }
}

// Turns a hound toward a rig close ahead, else along the road. A harpoon only
// bends a little toward a rig in front of it.
static void guide(Shot& s) {
  bool hound = s.type == W_HOUND;
  uint8_t t = ahead(s.owner, s.x, s.y, s.dir, hound ? 5 * CELL : 7 * CELL);
  uint16_t tx, ty;
  if (t != NOBODY) {
    tx = kart[t].x; ty = kart[t].y;
  } else if (!hound) {
    return;
  } else {                                // the road two waypoints on
    uint8_t best = 0;
    uint16_t bd = 65535;
    for (uint8_t i = 0; i < WAYPOINTS; i++) {
      uint16_t d = wayDist(s.x, s.y, i);
      if (d < bd) { bd = d; best = i; }
    }
    tx = wayX(best + 2); ty = wayY(best + 2);
  }
  int16_t dx = (int16_t)(tx - s.x) >> 3, dy = (int16_t)(ty - s.y) >> 3;
  int8_t turn = hound ? 6 : HARPOON_BEND;
  s.dir += (int32_t)dy * cos8(s.dir) - (int32_t)dx * sin8(s.dir) > 0 ? turn : -turn;
}

static void moveShot(Shot& s) {
  if (s.step || !(race.time & 3)) {
    if (!--s.life) {
      if (s.type == W_DRUM) explode(s); else s.type = W_NONE;
      return;
    }
  }
  if (s.type == W_BLAST) return;
  if (s.type == W_HOUND || s.type == W_HARPOON) guide(s);
  s.x += (cos8(s.dir) * s.step) >> 6;
  s.y += (sin8(s.dir) * s.step) >> 6;
  for (uint8_t j = 0; j < KARTS; j++) {
    if (!racing(kart[j]) || (s.step && j == s.owner)) continue;
    if (!near(s.x, s.y, kart[j].x, kart[j].y, 420)) continue;
    if (kart[j].spin && !s.step) continue;   // don't waste a trap
    if (!j && s.type == W_SPIKES && perk(P_SKID)) continue;
    if (s.type == W_DRUM) { explode(s); return; }
    STAT(j != s.owner && !kart[j].spin ? statHits[s.type]++ : 0);
    if (hitKart(j, power(s.type, s.owner), s.owner)) noteHit(j, s.owner, s.type);
    s.type = W_NONE;
    return;
  }
}

bool shotComing() {
  for (uint8_t i = 0; i < SHOTS; i++) {
    const Shot& s = shot[i];
    if (s.owner && (s.type == W_HARPOON || s.type == W_HOUND) && ahead(s.owner, s.x, s.y, s.dir, 6 * CELL) == 0) return true;
  }
  return false;
}

// ---------------------------------------------------------------- rivals

// Rivals wait for a target, look only now and then (so they aren't perfect),
// and after 8 seconds use the item anyway.
uint8_t botFire(uint8_t i) {
  Kart& k = kart[i];
  if (!k.item || k.roll || k.spin) return 0;
  if (k.held < 255) k.held++;
  if ((uint8_t)(race.time + i * 5) % 20) return 0;
  uint8_t dir = k.ang >> 8;
  bool late = k.held > 240;
  bool front = ahead(i, k.x, k.y, dir, k.item == W_DRUM ? 5 * CELL : 8 * CELL) != NOBODY;
  bool behind = ahead(i, k.x, k.y, dir + 128, 4 * CELL) != NOBODY;
  switch (k.item) {
    case W_HARPOON: return front || late ? BTN_B : 0;
    case W_HOUND: return placeOf(i) > 1 || late ? BTN_B : 0;
    case W_SPIKES: return behind || late ? BTN_B | BTN_DOWN : 0;
    case W_DRUM: return front ? BTN_B : behind || late ? BTN_B | BTN_DOWN : 0;
    case W_NITRO: return k.drift || k.steer ? 0 : BTN_B;
    default: return BTN_B;
  }
}

// ---------------------------------------------------------------- frame

void weaponsReset() {
  memset(shot, 0, sizeof(shot));
  memset(boxTimer, 0, sizeof(boxTimer));
}

void weaponsUpdate() {
  for (uint8_t i = 0; i < BOXES; i++) {
    if (boxTimer[i]) { boxTimer[i]--; continue; }
    uint8_t w = i / 3 * (WAYPOINTS / BOX_ROWS) + 10;
    uint16_t x, y;
    bool placed = false;
    for (uint8_t j = 0; j < KARTS; j++) {
      Kart& k = kart[j];
      if (!racing(k) || (uint8_t)(k.wp + 2 - w) > 4) continue;   // not near this row
      if (!placed) { boxAt(i, x, y); placed = true; }
      if (!near(x, y, k.x, k.y, 480)) continue;
      boxTimer[i] = 150;
      takeBox(j);
      break;
    }
  }
  for (uint8_t i = 0; i < SHOTS; i++) if (shot[i].type) moveShot(shot[i]);
}
