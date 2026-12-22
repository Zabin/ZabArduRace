// Monte Carlo playtest: bots play seeded runs through the real game code
// (raceUpdate, with the same button bytes a player sends).
//
//   make -C test mc
//   test/mc --runs 500 --bot average        a table of places by race
//   test/mc ... --csv                       one line a race
//
// The bots steer like the rivals, but late and clumsily, as people do:
//   novice   reacts after 5 frames, never drifts, often fumbles
//   average  3 frames, drifts half the bends, fumbles now and then
//   expert   1 frame, drifts every bend, no fumbles
// (The delays are shorter than a person's 0.2-0.3 s because people see a
// bend coming and the bots don't: at 6 frames and up they only weave.)
// They use items as the rivals do (botFire). A run ends when wrecked or on coming last, as in the game, or after --max races.
#include "../DustNRust/weapons.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <random>

struct Bot { const char* name; int delay, driftPct, fumblePermille; };
static const Bot BOTS[] = { { "novice", 5, 0, 14 }, { "average", 3, 50, 6 }, { "expert", 1, 100, 0 } };

int main(int argc, char** argv) {
  int runs = 300, maxRaces = 30;
  bool csv = false;
  const Bot* bot = &BOTS[1];
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--runs") && i + 1 < argc) runs = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--max") && i + 1 < argc) maxRaces = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--csv")) csv = true;
    else if (!strcmp(argv[i], "--bot") && i + 1 < argc) {
      bot = nullptr;
      for (auto& b : BOTS) if (!strcmp(b.name, argv[i + 1])) bot = &b;
      if (!bot) { fprintf(stderr, "no bot %s\n", argv[i + 1]); return 2; }
      i++;
    } else { fprintf(stderr, "usage: mc [--runs N] [--bot novice|average|expert] [--max RACES] [--csv]\n"); return 2; }
  }
  std::mt19937 rnd(1);
  static int places[256][KARTS], wrecked[256];
  long rivalWrecks = 0, reached = 0, frames = 0, races = 0, sand = 0, close = 0;
  if (csv) printf("seed,race,place,frames,best_lap\n");
  for (int r = 0; r < runs; r++) {
    uint16_t seed = rnd() | 1;
    for (int n = 1; n <= maxRaces; n++) {
      raceStart(seed, n);
      uint8_t queue[16] = {0};
      int at = 0, fumble = 0;
      uint8_t wrong = 0;
      bool tap = false, drifts = true, inBend = false;
      while (true) {
        uint8_t b = driveBot(0);
        bool bend = b & BTN_A;
        if (bend && !inBend) drifts = (int)(rnd() % 100) < bot->driftPct;
        inBend = bend;
        if (!drifts) b &= ~BTN_A;
        if (!fumble && (int)(rnd() % 1000) < bot->fumblePermille) {
          fumble = 8 + rnd() % 14;                    // up to 0.7 s of the wrong thing
          wrong = rnd() % 2 ? BTN_LEFT : BTN_RIGHT;
        }
        if (fumble) { fumble--; b = wrong; }
        queue[(at + bot->delay) & 15] = b;
        uint8_t use = tap ? 0 : botFire(0);
        tap = use;
        uint8_t res = raceUpdate((queue[at & 15] & ~BTN_B) | use);
        at++;
        sand += offRoad(kart[0]);
        if (res != RACE_ON) break;
        if (race.time > 30 * 300) { race.place = KARTS; break; }
      }
      frames += race.time; races++;
      int gap = 9999;                                  // how close the nearest rival is
      for (int i = 1; i < KARTS; i++)
        gap = std::min(gap, abs((kart[0].lap - kart[i].lap) * WAYPOINTS + kart[0].wp - kart[i].wp));
      close += gap <= 6;
      for (int i = 1; i < KARTS; i++) rivalWrecks += !kart[i].hull;
      bool wreck = !kart[0].hull;
      if (wreck) wrecked[n]++; else places[n][race.place - 1]++;
      if (csv) printf("%u,%d,%d,%u,%u\n", seed, n, race.place, race.time, race.bestLap);
      if (wreck || race.place == KARTS || n == maxRaces) { reached += n; break; }
    }
  }
  if (csv) return 0;
  printf("%-8s %d runs: last race %.1f on average, %.0f s a race, %.1f%% of it in the sand, %.0f%% close finishes\n",
         bot->name, runs, (double)reached / runs, frames / 30.0 / races, 100.0 * sand / frames, 100.0 * close / races);
  printf("           %.1f damage taken a race, %.2f rivals wrecked a race\n", (double)statTaken / races, (double)rivalWrecks / races);
  const char* NAMES[] = { "", "harpoon", "hound", "spikes", "drum", "nitro", "plating", "storm" };
  printf("  hits per use:");
  for (int w = 1; w < W_COUNT; w++) if (w != W_NITRO) printf(" %s %.2f", NAMES[w], (double)statHits[w] / (statFired[w] ? statFired[w] : 1));
  printf("\n  race  runs   1st   2nd   3rd   4th  wreck\n");
  for (int n = 1; n <= maxRaces; n++) {
    int t = wrecked[n];
    for (int p = 0; p < KARTS; p++) t += places[n][p];
    if (t < runs / 20 || !(n <= 6 || n % 4 == 0)) continue;
    printf("  %4d %5d", n, t);
    for (int p = 0; p < KARTS; p++) printf("  %3.0f%%", 100.0 * places[n][p] / t);
    printf("  %3.0f%%\n", 100.0 * wrecked[n] / t);
  }
}
