// Desktop unit tests of the game logic:  make -C test
#include "../DustNRust/weapons.h"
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
  memset(boxTimer, 255, sizeof(boxTimer));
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
  CHECK(slip > 1500 && slip < 3000, "the slide in a drift is %d", slip);   // 8 to 16 degrees
  a = kart[0].ang;                       // steering against it holds it nearly straight
  for (int i = 0; i < 30; i++) raceUpdate(BTN_LEFT | BTN_A);
  int against = (int16_t)(kart[0].ang - a);
  CHECK(kart[0].drift == 1 && against > -turn / 6 && against < turn / 3, "a drift steered against turns %d", against);
  for (int i = 0; i < 10; i++) raceUpdate(BTN_RIGHT | BTN_A);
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
  int worst = 0, places[KARTS] = {0}, wrecks = 0, shortRaces = 0;
  for (int s = 1; s <= 400; s++) {
    raceStart(s, 1);
    CHECK(race.place == KARTS, "the player starts in place %d", race.place);
    int f = 0, before = fbLaps;
    uint8_t r;
    do {
      static bool tap;                        // use items as the rivals do
      uint8_t use = tap ? 0 : botFire(0);
      tap = use;
      r = raceUpdate(driveBot(0) | use);
      if (!race.countdown) for (auto& k : kart) { off += offRoad(k); frames++; }
      CHECK(++f < 30 * 240, "seed %d: the race never ends (lap %d, waypoint %d)", s, kart[0].lap, kart[0].wp);
    } while (r == RACE_ON);
    if (r == RACE_WRECKED) wrecks++;
    if (r == RACE_WRECKED || kart[0].lap <= LAPS) { shortRaces++; continue; }   // wrecked, or the last one running
    CHECK(fbLaps == before + LAPS - 1, "lap count");
    CHECK(race.bestLap, "no best lap");
    for (auto& k : kart) CHECK(!k.hull || k.lap >= LAPS - 1, "seed %d: a rival is left behind on lap %d", s, k.lap);
    if (race.time > 110 * 30) printf("  slow race: seed %d, %d s\n", s, race.time / 30);
    laps.push_back(race.time / LAPS); worst = std::max<int>(worst, race.time);
    places[race.place - 1]++;
  }
  std::sort(laps.begin(), laps.end());
  CHECK(fbGos == 400, "flags %d", fbGos);
  printf("races: 400 circuits, median lap %.1f s, longest race %.0f s, %.1f%% of frames off the road; places %d/%d/%d/%d; %d ended early, %d of them wrecked\n",
         laps[laps.size() / 2] / 30.0, worst / 30.0, 100.0 * off / frames, places[0], places[1], places[2], places[3], shortRaces, wrecks);
}

// The same seed and buttons give the same race. Cutting across the infield
// does not count as a lap.
static void testReplay() {
  Kart end[KARTS]; Race r1; Shot sh[SHOTS];
  for (int pass = 0; pass < 2; pass++) {
    srand(7);
    raceStart(0xBEEF, 3);
    uint8_t b = 0;
    for (int i = 0; i < 3000; i++) { if (i % 9 == 0) b = rand() & 0xFC; raceUpdate(b); }
    if (!pass) { memcpy(end, kart, sizeof(end)); r1 = race; memcpy(sh, shot, sizeof(sh)); }
  }
  CHECK(!memcmp(end, kart, sizeof(end)) && !memcmp(&r1, &race, sizeof(r1)) && !memcmp(sh, shot, sizeof(sh)), "a replay differs");
  raceStart(5, 1);
  race.countdown = 0;
  while (kart[0].lap < 1) raceUpdate(driveBot(0));
  kart[0].x = wayX(40); kart[0].y = wayY(40);     // as if through the infield
  for (int i = 0; i < 200; i++) raceUpdate(0);
  CHECK(kart[0].lap <= 1 && kart[0].wp < 36, "a shortcut counted: lap %d waypoint %d", kart[0].lap, kart[0].wp);
  printf("replay and shortcut checks passed\n");
}

// Rig 1 dead ahead of (or, with a negative gap, behind) the player.
static void line(int gap) {
  emptyRoad();
  kart[0].ang = kart[0].mov = 0;
  kart[1].x = kart[0].x + gap; kart[1].y = kart[0].y;
  kart[1].ang = kart[1].mov = 0;
}
static void fire(uint8_t w, uint8_t dirs) {
  kart[0].item = w; kart[0].roll = 0;
  raceUpdate(BTN_B | dirs); raceUpdate(dirs);
}
static void testWeapons() {
  line(4000); fire(W_HARPOON, 0);
  CHECK(!kart[0].item, "the harpoon was not used");
  for (int i = 0; i < 20; i++) raceUpdate(0);
  CHECK(kart[1].hull == RIVAL_HULL - 2 && kart[1].spin, "harpoon: rival hull %d", kart[1].hull);
  line(-3000); fire(W_HARPOON, BTN_DOWN);
  for (int i = 0; i < 20; i++) raceUpdate(0);
  CHECK(kart[1].hull == RIVAL_HULL - 2, "harpoon fired back: rival hull %d", kart[1].hull);

  line(-2500); kart[1].speed = 2500; fire(W_SPIKES, 0);
  for (int i = 0; i < 40; i++) raceUpdate(0);
  CHECK(kart[1].hull == RIVAL_HULL - 1, "spikes: rival hull %d", kart[1].hull);
  CHECK(kart[0].hull == PLAYER_HULL, "the player hit their own spikes");

  line(4600); fire(W_DRUM, 0);
  for (int i = 0; i < 20; i++) raceUpdate(0);
  CHECK(kart[1].hull == RIVAL_HULL - 3, "drum: rival hull %d", kart[1].hull);

  // The hound follows the road round a real circuit to a rig far ahead.
  int hits = 0;
  for (int s = 1; s <= 60; s++) {
    raceStart(s, 1);
    race.countdown = 0;
    for (int i = 0; i < 90; i++) raceUpdate(driveBot(0));
    weaponsReset();
    for (auto& k : kart) { k.hull = 0; k.item = 0; }
    kart[0].hull = PLAYER_HULL; kart[1].hull = RIVAL_HULL; kart[0].lap = kart[1].lap = 1; kart[0].spin = kart[1].spin = 0;
    uint8_t w = kart[0].wp + 7;
    kart[1].x = wayX(w); kart[1].y = wayY(w); kart[1].wp = w & 63; kart[1].speed = 0;
    kart[1].ang = kart[1].mov = wayAngle(w) << 8;
    kart[0].item = W_HOUND; kart[0].roll = 0;
    useItem(0, false);
    for (int i = 0; i < 150; i++) { boxTimer[0] = 9; raceUpdate(BTN_DOWN); }
    hits += kart[1].hull < RIVAL_HULL;
  }
  CHECK(hits >= 50, "the hound reached only %d of 60", hits);

  // The line that says what a weapon does and what hit whom.
  line(4000); kart[0].item = W_HOUND; kart[0].roll = 2; race.noteTime = 0;
  raceUpdate(0); CHECK(!race.noteTime, "a note before the reel stopped");
  raceUpdate(0); CHECK(race.noteTime && race.note == W_HOUND && race.noteKind == NOTE_GOT, "no note for a new item");
  line(4000); fire(W_HARPOON, 0);
  for (int i = 0; i < 20; i++) raceUpdate(0);
  CHECK(race.note == W_HARPOON && race.noteKind == NOTE_HIT && race.noteTime, "no note for a hit");
  noteHit(0, 1, W_DRUM); CHECK(race.note == W_DRUM && race.noteKind == NOTE_HURT, "no note for being hit");
  noteHit(2, 1, W_HOUND); CHECK(race.note == W_DRUM, "a note about two rivals");

  // Plating stops one hit and rams hurt.
  line(4000); kart[1].plate = 100; fire(W_HARPOON, 0);
  for (int i = 0; i < 20; i++) raceUpdate(0);
  CHECK(kart[1].hull == RIVAL_HULL && !kart[1].plate, "plating did not hold: hull %d", kart[1].hull);
  line(300); fire(W_PLATING, 0);
  CHECK(kart[1].hull == RIVAL_HULL - 1, "a plated ram: hull %d", kart[1].hull);

  // The storm slows only the rigs ahead; nitro is a boost.
  line(4000); kart[1].wp = (kart[0].wp + 1) & 63; kart[1].lap = 1;
  kart[2].wp = kart[3].wp = kart[0].wp - 4; kart[2].lap = kart[3].lap = 0;
  fire(W_STORM, 0);
  CHECK(kart[1].slow && !kart[2].slow && !kart[0].slow, "storm: %d %d %d", kart[0].slow, kart[1].slow, kart[2].slow);
  line(20000); fire(W_NITRO, 0);
  CHECK(kart[0].boost > 30, "nitro");

  // Down counts even when it is let go together with B.
  line(-3000); kart[0].item = W_HARPOON; kart[0].roll = 0;
  raceUpdate(BTN_B | BTN_DOWN); raceUpdate(0);
  for (int i = 0; i < 20; i++) raceUpdate(0);
  CHECK(kart[1].hull == RIVAL_HULL - 2, "B + down did not fire back: rival hull %d", kart[1].hull);

  // Holding B (a pause) keeps the item; a wreck ends the race.
  line(20000); kart[0].item = W_NITRO;
  for (int i = 0; i < HOLD_PAUSE + 3; i++) raceUpdate(BTN_B);
  raceUpdate(0);
  CHECK(kart[0].item == W_NITRO, "holding B used the item");
  kart[0].hull = 2; kart[0].spin = 0; hitKart(0, 2, 1);
  CHECK(raceUpdate(0) == RACE_WRECKED, "a wreck did not end the race");

  // Boxes give items, better ones at the back.
  long got[KARTS][W_COUNT] = {{0}};
  for (int s = 1; s <= 300; s++) {
    raceStart(s, 1);
    uint8_t before[KARTS] = {0};
    for (int i = 0; i < 1500; i++) {
      if (raceUpdate(driveBot(0)) != RACE_ON) break;
      for (int j = 0; j < KARTS; j++) {
        if (kart[j].item && !before[j]) got[placeOf(j) - 1][kart[j].item]++;
        before[j] = kart[j].item;
      }
      kart[0].item = 0;
    }
  }
  printf("items by place (harpoon hound spikes drum nitro plating storm):\n");
  for (int p = 0; p < KARTS; p++) {
    printf("  %d:", p + 1);
    for (int w = 1; w < W_COUNT; w++) { printf(" %4ld", got[p][w]); CHECK(p == 0 || got[p][w], "place %d never gets weapon %d", p + 1, w); }
    printf("\n");
  }
}

// Gives the player exactly one perk: the tree at the fork's level, no more.
static void only(uint8_t p) {
  runNew(1);
  if (p >= PERKS) return;
  uint8_t t = p / 6, f = p % 6 / 2;
  run.level[t] = FORK_LEVEL(f);
  if (p & 1) run.picks |= 1 << (t * FORKS + f);
  runRefresh();
  run.hull = runMaxHull();
}
// The same level with the other side of the fork, to compare with.
static void other(uint8_t p) { only(p ^ 1); }

static int coast(int frames, uint8_t b) { for (int i = 0; i < frames; i++) raceUpdate(b); return kart[0].speed; }

static void testRun() {
  // Costs, levels, hull, repairs, forks.
  runNew(0xBEEF);
  CHECK(run.race == 1 && run.hull == PLAYER_HULL && !run.scrap && !perkBits, "a new run");
  CHECK(!runBuy(ENGINE) && !runRepair(), "bought with no scrap");
  int spent = 0, forks = 0;
  run.scrap = 255;
  for (int t = 0; t < TREES; t++)
    while (runCost(t)) {
      int c = runCost(t);
      run.scrap = c;
      CHECK(runBuy(t) && !run.scrap, "tree %d level %d", t, run.level[t]);
      spent += c;
      if (runFork(t) < FORKS) { runPick(t, forks & 1); forks++; }
    }
  CHECK(forks == 9 && __builtin_popcount(perkBits) == 9, "%d forks, perks %X", forks, perkBits);
  for (int i = 0; i < PERKS; i += 2) CHECK(((perkBits >> i) & 3) == 1 || ((perkBits >> i) & 3) == 2, "fork %d has not one perk", i / 2);
  CHECK(run.hull == runMaxHull() && run.hull == PLAYER_HULL + 4, "hull %d", run.hull);
  run.hull = 3; run.scrap = 2;
  CHECK(runRepair() && run.hull == 3 + REPAIR_POINTS && run.scrap == 1, "repair");
  run.scrap = 250; runPay(1, 20, 5);
  CHECK(run.scrap == 255 && run.hull == 5 && run.race == 2, "pay: %d", run.scrap);
  for (int p = 0; p < PERKS; p++) { only(p); CHECK(perkBits >> p & 1 && !(perkBits >> (p ^ 1) & 1), "perk %d alone: %X", p, perkBits); }

  int with[PERKS] = {0}, without[PERKS] = {0};
#define COMPARE(p, ...) for (int k = 0; k < 2; k++) { if (k) other(p); else only(p); int got = 0; __VA_ARGS__; (k ? without : with)[p] = got; } \
  CHECK(with[p] != without[p], "perk %d does nothing: %d", p, with[p]);
  COMPARE(P_HOTSTART, { raceStart(1, 1); for (int i = 0; i < COUNTDOWN + 25; i++) raceUpdate(0); got = kart[0].speed; })
  COMPARE(P_SLIPSTREAM, { line(1500); int m = 0; for (int i = 0; i < 90; i++) { kart[1].x = kart[0].x + 1500; kart[1].y = kart[0].y; m = coast(1, 0); } got = m; })
  COMPARE(P_LONGBURN, { emptyRoad(); boostKart(0, 40); got = kart[0].boost; })
  COMPARE(P_RAM, { line(380); boostKart(0, 40); coast(1, 0); got = kart[1].hull; })
  COMPARE(P_REDLINE, { emptyRoad(); kart[0].hull = 3; got = coast(200, 0); })
  COMPARE(P_TRAIL, { emptyRoad(); boostKart(0, 40); coast(30, 0); for (auto& s : shot) got += s.type == W_SPIKES; })
  COMPARE(P_DUNE, { emptyRoad(); memset(roadMap, 0, sizeof(roadMap)); got = coast(200, 0); })
  COMPARE(P_SPARKS, { got = driftNeed(); })
  COMPARE(P_CAGE, { emptyRoad(); hitKart(0, 1, 1); got = kart[0].spin; })
  COMPARE(P_RIMS, { line(0); kart[1].y += 300; coast(1, 0); got = kart[1].hull; })
  COMPARE(P_DOUBLE, { emptyRoad(); coast(60, 0); coast(DRIFT_CHARGE * 2 + 6, BTN_RIGHT | BTN_A); coast(1, 0); got = kart[0].boost; })
  COMPARE(P_SKID, { emptyRoad(); shot[0].type = W_SPIKES; shot[0].owner = 1; shot[0].life = 99; shot[0].x = kart[0].x; shot[0].y = kart[0].y; coast(1, 0); got = kart[0].hull; })
  COMPARE(P_HUNTER, {
    for (int s = 1; s <= 60; s++) { raceStart(s, 1); for (int i = 0; i < 900; i++) { raceUpdate(driveBot(0)); if (kart[0].item) { got += kart[0].item == W_HARPOON || kart[0].item == W_HOUND; kart[0].item = 0; } } } })
  COMPARE(P_TRAPPER, {
    for (int s = 1; s <= 60; s++) { raceStart(s, 1); for (int i = 0; i < 900; i++) { raceUpdate(driveBot(0)); if (kart[0].item) { got += kart[0].item == W_SPIKES || kart[0].item == W_DRUM; kart[0].item = 0; } } } })
  CHECK(with[P_HUNTER] > without[P_HUNTER] && with[P_TRAPPER] > without[P_TRAPPER], "favourites come up less often");
  // Hunter is on in both of these (the pick at the first fork is side 0).
  COMPARE(P_TWIN, { line(4000); fire(W_HARPOON, 0); got = kart[0].item; })
  COMPARE(P_HEAVY, { run.level[ARSENAL] = 5; line(4000); srand(1); kart[1].hull = 9; hitKart(1, 0, 1); kart[1].spin = 0; kart[1].hull = 9;
    fire(W_HARPOON, 0); if (kart[0].item) kart[0].item = 0; run.level[ARSENAL] = 0; coast(20, 0); got = kart[1].hull; })
  COMPARE(P_HOARDER, { emptyRoad(); memset(boxTimer, 0, sizeof(boxTimer)); kart[0].item = W_NITRO; kart[0].wp = 10; boxAt(1, kart[0].x, kart[0].y);
    weaponsUpdate(); got = race.spare ? 1 : 0; if (!got) CHECK(race.scrap == 1, "a box with full hands gave %d scrap", race.scrap); })
  COMPARE(P_SCAVENGER, { line(4000); hitKart(1, 1, 0); got = race.scrap; })
  // Duels: one warlord with its hull; second place loses, a wreck wins.
  for (int n = 4; n <= 16; n += 4) {
    runNew(3); run.race = n;
    raceStart(3, n);
    CHECK(kart[1].hull == warHull(n) && !kart[2].hull && !kart[3].hull, "duel %d: hulls %d %d %d", n, kart[1].hull, kart[2].hull, kart[3].hull);
    int used = 0, f = 0;
    while (raceUpdate(driveBot(0)) == RACE_ON && ++f < 9000) { kart[0].hull = 10; used += kart[1].item != 0; CHECK(race.place <= 2, "duel place %d", race.place); }
    CHECK(used > 100, "warlord %d is unarmed", n);
    CHECK(f < 9000 && raceLost() == (race.place > 1), "duel %d: place %d lost %d", n, race.place, raceLost());
  }
  raceStart(3, 3); race.place = 3; CHECK(!raceLost(), "third place lost");
  race.place = 4; CHECK(raceLost(), "last place won");
  runNew(1);
  printf("run, garage and all %d perks passed; %d scrap buys everything\n", PERKS, spent);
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
  CHECK(race.place > 1, "race 200 is too easy: place %d", race.place);
  printf("race 200: rivals reach speed %d\n", top);
}

int main() {
  testTracks();
  testRaces();
  testDriving();
  testReplay();
  testDeepRace();
  testWeapons();
  testRun();
  printf("All tests passed\n");
}
