#include "run.h"
#include <string.h>

Run run;
uint32_t perkBits;

void runNew(uint16_t seed) {
  memset(&run, 0, sizeof(run));
  run.magic = RUN_LIVE;
  run.race = 1;
  run.seed = seed;
  runRefresh();
  run.hull = runMaxHull();
}

void runRefresh() {
  perkBits = 0;
  uint32_t bit = 1;
  uint16_t picks = run.picks;
  for (uint8_t t = 0; t < TREES; t++)
    for (uint8_t f = 0; f < FORKS; f++) {
      if (run.level[t] >= FORK_LEVEL(f)) perkBits |= picks & 1 ? bit << 1 : bit;
      picks >>= 1;
      bit <<= 2;
    }
}

uint8_t runMaxHull() { return PLAYER_HULL + run.level[CHASSIS] / 2; }

uint8_t runCost(uint8_t tree) {
  uint8_t l = run.level[tree];
  return l < TREE_MAX ? COST_BASE + l : 0;
}

bool runBuy(uint8_t tree) {
  uint8_t c = runCost(tree);
  if (!c || run.scrap < c) return false;
  run.scrap -= c;
  uint8_t max = runMaxHull();
  run.level[tree]++;
  run.hull += runMaxHull() - max;      // a bigger hull comes whole
  runRefresh();
  return true;
}

bool runRepair() {
  uint8_t max = runMaxHull();
  if (!run.scrap || run.hull >= max) return false;
  run.scrap--;
  run.hull += REPAIR_POINTS;
  if (run.hull > max) run.hull = max;
  return true;
}

uint8_t runFork(uint8_t tree) {
  uint8_t f = 0;
  while (f < FORKS && run.level[tree] != FORK_LEVEL(f)) f++;
  return f;
}

void runPick(uint8_t tree, uint8_t side) {
  uint16_t bit = 1 << (tree * FORKS + runFork(tree));
  if (side) run.picks |= bit; else run.picks &= ~bit;
  runRefresh();
}

uint8_t runPay(uint8_t place, uint8_t found, uint8_t hull) {
  uint8_t earned = (place == 1 ? PAY_1ST : place == 2 ? PAY_2ND : PAY_3RD) + found;
  run.scrap = run.scrap > 255 - earned ? 255 : run.scrap + earned;
  run.hull = hull;
  if (run.race < 255) run.race++;
  return earned;
}
