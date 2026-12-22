// Desktop unit tests of the game logic:  make -C test
#include "../DustNRust/race.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>

extern int fbBoosts, fbLaps, fbGos, fbCounts;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)

static int roadCells() {
  int n = 0;
  for (int i = 0; i < MAP_BYTES; i++) n += __builtin_popcount(roadMap[i]);
  return n;
}

static void testTracks() {
  int worst = 0, total = 0, lo = 9999, hi = 0;
  std::vector<uint32_t> shapes;
  for (int s = 1; s <= 3000; s++) {
    int tries = trackGenerate(s);
    CHECK(tries < 250, "seed %d: no circuit found", s);
    worst = std::max(worst, tries); total += tries;
    uint8_t map[MAP_BYTES]; Waypoint w[WAYPOINTS];
    memcpy(map, roadMap, sizeof(map)); memcpy(w, way, sizeof(w));
    trackGenerate(s);
    CHECK(!memcmp(map, roadMap, sizeof(map)) && !memcmp(w, way, sizeof(w)), "seed %d differs the second time", s);
    int len = 0;
    for (int i = 0; i < WAYPOINTS; i++) {
      CHECK(roadAt(wayX(i), wayY(i)), "seed %d: waypoint %d off the road", s, i);
      int dx = way[(i + 1) % WAYPOINTS].x - way[i].x, dy = way[(i + 1) % WAYPOINTS].y - way[i].y;
      int d2 = dx * dx + dy * dy;
      CHECK(d2 < 40 * 40, "seed %d: a gap at waypoint %d", s, i);
      len += (int)__builtin_sqrt(d2);
    }
    // One ring: flooding the sand from a corner must leave an infield.
    std::vector<char> seen(4096); std::vector<int> q{0}; seen[0] = 1;
    for (size_t h = 0; h < q.size(); h++) {
      int x = q[h] & 63, y = q[h] >> 6;
      const int DXY[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
      for (auto& d : DXY) {
        int X = x + d[0], Y = y + d[1];
        if (X < 0 || Y < 0 || X > 63 || Y > 63 || seen[Y * 64 + X] || roadAt(X * 1024, Y * 1024)) continue;
        seen[Y * 64 + X] = 1; q.push_back(Y * 64 + X);
      }
    }
    CHECK((int)q.size() + roadCells() < 4096 - 20, "seed %d: the circuit is not a ring", s);
    lo = std::min(lo, len / 4); hi = std::max(hi, len / 4);
    uint32_t h = 0; for (auto& p : w) h = h * 31 + p.x * 7 + p.y; shapes.push_back(h);
  }
  std::sort(shapes.begin(), shapes.end());
  int distinct = std::unique(shapes.begin(), shapes.end()) - shapes.begin();
  CHECK(distinct > 2990, "only %d different circuits", distinct);
  printf("circuits: 3000 seeds, %.1f tries on average, %d at most, %d-%d cells round, %d different\n", total / 3000.0, worst, lo, hi, distinct);
}

// One rig alone on a long straight: speed, braking, sand, boost.
static void emptyRoad() {
  raceStart(1, 1);
  memset(roadMap, 0xFF, sizeof(roadMap));
  for (int i = 1; i < KARTS; i++) { kart[i].x = kart[0].x + 20 * 1024 + i * 2000; kart[i].y = kart[0].y + 20 * 1024; }
  race.countdown = 0;
}
static void testDriving() {
  emptyRoad();
  int t = 0;
  while (kart[0].speed < TOP_SPEED * 9 / 10 && ++t < 300) raceUpdate(0);
  CHECK(t > 20 && t < 150, "0 to 90%% took %d frames", t);
  for (int i = 0; i < 100; i++) raceUpdate(0);
  CHECK(kart[0].speed == TOP_SPEED, "top speed %d", kart[0].speed);

  uint16_t a = kart[0].ang;
  for (int i = 0; i < 30; i++) raceUpdate(BTN_RIGHT);
  int turn = (uint16_t)(kart[0].ang - a);
  a = kart[0].ang;
  for (int i = 0; i < 30; i++) raceUpdate(0);
  for (int i = 0; i < 30; i++) raceUpdate(BTN_RIGHT | BTN_A);
  int slip = (int16_t)(kart[0].ang - kart[0].mov);
  a = kart[0].ang;
  for (int i = 0; i < 30; i++) raceUpdate(BTN_RIGHT | BTN_A);
  int drift = (uint16_t)(kart[0].ang - a);
  CHECK(drift > turn * 5 / 4, "a drift turns %d, steering %d", drift, turn);
  CHECK(slip > 2000, "no slide in a drift (%d)", slip);
  int boosts = fbBoosts;
  raceUpdate(0);
  CHECK(fbBoosts == boosts + 1 && kart[0].boost, "no boost after a long drift");
  for (int i = 0; i < 10; i++) raceUpdate(0);
  CHECK(kart[0].speed > TOP_SPEED + 300, "the boost gives %d", kart[0].speed);
  for (int i = 0; i < 60; i++) raceUpdate(0);
  for (int i = 0; i < 8; i++) raceUpdate(BTN_RIGHT | BTN_A);
  raceUpdate(0);
  CHECK(fbBoosts == boosts + 1, "a short drift gave a boost");

  memset(roadMap, 0, sizeof(roadMap));
  for (int i = 0; i < 90; i++) raceUpdate(0);
  CHECK(kart[0].speed <= TOP_SPEED / 2, "speed %d in the sand", kart[0].speed);
  for (int i = 0; i < 90; i++) raceUpdate(BTN_DOWN);
  CHECK(kart[0].speed <= TOP_SPEED / 4, "speed %d braking", kart[0].speed);
  printf("driving: 30 frames turn %d deg, drifting %d deg, 0-90%% in %d frames\n", turn * 360 / 65536, drift * 360 / 65536, t);
}

// Rigs driven by the rivals' code finish every circuit, on the road.
static void testRaces() {
  std::vector<int> laps;
  long off = 0, frames = 0;
  int worst = 0, places[KARTS] = {0};
  for (int s = 1; s <= 400; s++) {
    raceStart(s, 1);
    CHECK(race.place == KARTS, "the player starts in place %d", race.place);
    int f = 0, before = fbLaps;
    uint8_t r;
    do {
      r = raceUpdate(driveBot(0));
      if (!race.countdown) for (auto& k : kart) { off += offRoad(k); frames++; }
      CHECK(++f < 30 * 240, "seed %d: the race never ends (lap %d, waypoint %d)", s, kart[0].lap, kart[0].wp);
    } while (r == RACE_ON);
    CHECK(fbLaps == before + LAPS - 1, "lap count");
    CHECK(race.bestLap, "no best lap");
    for (auto& k : kart) CHECK(k.lap >= LAPS - 1, "seed %d: a rival is left behind on lap %d", s, k.lap);
    if (race.time > 110 * 30) printf("  slow race: seed %d, %d s\n", s, race.time / 30);
    laps.push_back(race.time / LAPS); worst = std::max<int>(worst, race.time);
    places[race.place - 1]++;
  }
  std::sort(laps.begin(), laps.end());
  CHECK(fbGos == 400, "flags %d", fbGos);
  printf("races: 400 circuits, median lap %.1f s, longest race %.0f s, %.1f%% of frames off the road; places %d/%d/%d/%d\n",
         laps[200] / 30.0, worst / 30.0, 100.0 * off / frames, places[0], places[1], places[2], places[3]);
}

// The same seed and buttons give the same race. Cutting across the infield
// does not count as a lap.
static void testReplay() {
  Kart end[KARTS]; Race r1;
  for (int pass = 0; pass < 2; pass++) {
    srand(7);
    raceStart(0xBEEF, 3);
    uint8_t b = 0;
    for (int i = 0; i < 3000; i++) { if (i % 9 == 0) b = rand() & 0xFC; raceUpdate(b); }
    if (!pass) { memcpy(end, kart, sizeof(end)); r1 = race; }
  }
  CHECK(!memcmp(end, kart, sizeof(end)) && !memcmp(&r1, &race, sizeof(r1)), "a replay differs");
  raceStart(5, 1);
  race.countdown = 0;
  while (kart[0].lap < 1) raceUpdate(driveBot(0));
  kart[0].x = wayX(40); kart[0].y = wayY(40);     // as if through the infield
  for (int i = 0; i < 200; i++) raceUpdate(0);
  CHECK(kart[0].lap <= 1 && kart[0].wp < 36, "a shortcut counted: lap %d waypoint %d", kart[0].lap, kart[0].wp);
  printf("replay and shortcut checks passed\n");
}

// Deep in a run the rivals are faster than the player, and a boost on top
// must still fit the 8-bit step.
static void testDeepRace() {
  raceStart(9, 200);
  int top = 0;
  for (int i = 0; i < 2500; i++) {
    raceUpdate(driveBot(0));
    for (auto& k : kart) { CHECK(k.speed >= 0 && k.speed <= SPEED_CAP, "speed %d", k.speed); top = std::max<int>(top, k.speed); }
  }
  CHECK(race.place == KARTS, "race 200 is too easy: place %d", race.place);
  printf("race 200: rivals reach speed %d\n", top);
}

int main() {
  testTracks();
  testRaces();
  testDriving();
  testReplay();
  testDeepRace();
  printf("All tests passed\n");
}
